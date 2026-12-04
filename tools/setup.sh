#!/usr/bin/env bash
# Instala la toolchain del proyecto.
#  - entorno de Python en .venv (uv, Python 3.12) con tools/requirements.txt
#  - submódulos git (maspsx)
#  - herramientas de config/toolchain.json en tools/bin/, verificando sha256 (gcc-source: compila
#    la fuente parcheada con el zig de .venv)
#  - hooks de git versionados (core.hooksPath=.githooks), salvo con --no-hooks
# Salidas: 0 ok, 2 checksum distinto, 3 falta una dependencia del sistema.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
CACHE="$ROOT/tools/cache"
INSTALL_HOOKS=1
for arg in "$@"; do
    case "$arg" in
        --no-hooks) INSTALL_HOOKS=0 ;;
        -h|--help) echo "Uso: tools/setup.sh [--no-hooks]"; exit 0 ;;
        *) echo "Opción desconocida: $arg" >&2; exit 1 ;;
    esac
done

need() {
    if ! command -v "$1" >/dev/null 2>&1; then
        echo "ERROR: falta '$1'. Instálalo con: sudo apt install -y $2" >&2
        exit 3
    fi
}
need gcc build-essential
need make build-essential
need cpp build-essential
need curl curl
need git git
need python3 python3

UV="$(command -v uv || true)"
if [[ -z "$UV" && -x "$HOME/.local/bin/uv" ]]; then UV="$HOME/.local/bin/uv"; fi
if [[ -z "$UV" ]]; then
    echo "ERROR: falta 'uv'. Instálalo con: curl -LsSf https://astral.sh/uv/install.sh | sh" >&2
    exit 3
fi

echo "==> Entorno de Python (.venv)"
if [[ ! -x .venv/bin/python ]]; then
    "$UV" venv -q --python 3.12 .venv
fi
"$UV" pip install -q --python .venv/bin/python -r tools/requirements.txt

echo "==> Submódulos"
git submodule update --init --recursive

mkdir -p "$CACHE" tools/bin

# fetch <url> <sha256> -> ruta en caché verificada
fetch() {
    local url="$1" sha="$2" dest
    dest="$CACHE/$(basename "$url")"
    if [[ ! -f "$dest" ]] || ! echo "$sha  $dest" | sha256sum -c --status; then
        curl -sSLf -o "$dest.part" "$url"
        mv "$dest.part" "$dest"
    fi
    if ! echo "$sha  $dest" | sha256sum -c --status; then
        echo "ERROR: checksum distinto para $url" >&2
        echo "  esperado: $sha" >&2
        echo "  obtenido: $(sha256sum "$dest" | cut -d' ' -f1)" >&2
        rm -f "$dest"
        exit 2
    fi
    echo "$dest"
}

echo "==> Herramientas (config/toolchain.json)"
.venv/bin/python - <<'EOF' > "$CACHE/toolchain.tsv"
import json
tools = json.load(open("config/toolchain.json"))["tools"]
for name, t in tools.items():
    # separador \x1f (no es espacio en blanco): `read` no colapsa los campos vacíos
    print("\x1f".join([name, t["kind"], t["url"], t["sha256"], t["install_to"], t.get("target", ""), t.get("version", ""),
                     t.get("patch", "")]))
EOF

while IFS=$'\x1f' read -r name kind url sha install_to target version patch; do
    stamp="$install_to/.installed-$sha"
    # gcc-source: el sello incluye el parche (cambiarlo obliga a recompilar).
    [[ -n "$patch" ]] && stamp="$stamp-$(sha256sum "$patch" | cut -c1-16)"
    if [[ -f "$stamp" ]]; then
        echo "    $name: ya instalado"
        continue
    fi
    echo "    $name: instalando"
    file="$(fetch "$url" "$sha")"
    rm -rf "$install_to"
    case "$kind" in
        tarball)
            mkdir -p "$install_to"
            tar xzf "$file" -C "$install_to"
            ;;
        tarball-strip)   # archivo de GitHub de un commit: sin el directorio raíz
            mkdir -p "$install_to"
            tar xzf "$file" -C "$install_to" --strip-components=1
            ;;
        binary)
            mkdir -p "$install_to"
            cp "$file" "$install_to/$(basename "$install_to")"
            chmod +x "$install_to/$(basename "$install_to")"
            ;;
        binutils-source)
            work="$CACHE/binutils-build"
            rm -rf "$work"
            mkdir -p "$work/src" "$work/obj"
            tar xf "$file" -C "$work/src" --strip-components=1
            (
                cd "$work/obj"
                # gcc >= 15 usa C23 por defecto y rompe binutils antiguas: forzar gnu11.
                ../src/configure --target="$target" --prefix="$ROOT/$install_to" \
                    --disable-nls --disable-werror --disable-gdb --disable-gprof \
                    --disable-sim --disable-plugins --without-zstd \
                    CFLAGS="-O2 -std=gnu11" CXXFLAGS="-O2" MAKEINFO=true >"$work/configure.log" 2>&1
                make -j2 MAKEINFO=true >"$work/make.log" 2>&1
                make install MAKEINFO=true >"$work/install.log" 2>&1
            ) || { echo "ERROR: falló la compilación de binutils; ver $work/*.log" >&2; exit 1; }
            rm -rf "$work"
            ;;
        gcc-source)   # fuente de GNU + parche del repo; host i386 compilado con el zig de .venv
            work="$CACHE/gcc-build-$name"
            rm -rf "$work"
            mkdir -p "$work/src"
            tar xzf "$file" -C "$work/src" --strip-components=1
            chmod -R u+w "$work/src"
            patch -s -p1 -d "$work/src" < "$patch"
            # gcc 2.x es K&R de 32 bits: -std=gnu89, sin sanitizers (zig los activa por defecto)
            cat > "$work/zcc" <<ZCC
#!/bin/sh
exec "$ROOT/.venv/bin/python" -m ziglang cc -target x86-linux-musl -std=gnu89 -fno-sanitize=all -w \\
    -Wno-error=implicit-function-declaration -Wno-error=int-conversion \\
    -Wno-error=incompatible-pointer-types -Wno-error=implicit-int -Wno-error=return-type \\
    -fno-strict-aliasing -fwrapv -fcommon "\$@"
ZCC
            chmod +x "$work/zcc"
            (
                cd "$work/src"
                CC="$work/zcc" ./configure --target="$target" --prefix=/opt/cross --with-endian-little \
                    --with-gnu-as --disable-gprof --disable-gdb --disable-werror \
                    --host=i386-pc-linux --build=i386-pc-linux >"$work/configure.log" 2>&1
                make -j2 cpp cc1 CC="$work/zcc" CFLAGS="-std=gnu89" >"$work/make.log" 2>&1
            ) || { echo "ERROR: falló la compilación de $name; ver $work/*.log" >&2; exit 1; }
            mkdir -p "$install_to"
            cp "$work/src/cc1" "$work/src/cpp" "$install_to/"
            rm -rf "$work"
            ;;
        *)
            echo "ERROR: tipo de herramienta desconocido: $kind" >&2
            exit 1
            ;;
    esac
    touch "$stamp"
done < "$CACHE/toolchain.tsv"

if [[ "$INSTALL_HOOKS" == 1 ]]; then
    if [[ -x .githooks/pre-commit ]]; then
        echo "==> Hooks de git (.githooks)"
        git config core.hooksPath .githooks
    else
        echo "==> Hooks de git: .githooks/pre-commit no existe todavía, no se activan"
    fi
fi

echo "OK: toolchain instalada"
