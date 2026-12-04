# Cómo funciona el motor

Un documento por subsistema, para quien llega nuevo al código y quiere hacer un mod o empezar un puerto: qué hace, con
qué estructuras, en qué orden, qué lee del disco, dónde tocar y en qué se diferencian LEVEL y LEVEL2P, con enlaces a las
funciones. Se escribieron al cerrar la auditoría del proyecto (research CI) desde el código y sus comentarios, que son
la fuente de verdad. El código y estos documentos citan el diario de trabajo por su código (Z15, BX5…); lo vigente de
ese diario, por tema y con esos códigos como anclas (por qué el código es así: compiladores, trucos, nombres, fallos del
original, verificación), está en [`docs/research.md`](../research.md). Cómo compilar y cómo probar un cambio en el
juego: «Cómo modificar» del [README](../../README.md).

La auditoría revisó el código en cinco **ejes**, que algunos documentos citan por su letra: A, idéntico (el build da
los cuatro SHA-1); B, verdadero (nombres, tipos y comentarios dicen lo que hace el código); C, limpio (los trucos de
matching, detrás de macros que `-DPORTABLE` quita: `ninja portable`); D, desplazable (ninguna dirección fija entre
ejecutables: `ninja shifted`); E, portable (qué depende de la PS1: [`plataforma.md`](plataforma.md)).

## Por dónde empezar

1. [`arranque.md`](arranque.md): el SLUS, los overlays, el paso de SHELL a un nivel y vuelta, y el bucle de cada fotograma.
2. [`objetos.md`](objetos.md): `Obj` y sus clases (`ctl`), la lista de objetos y cómo se añade un tipo.
3. [`escena.md`](escena.md): qué se lee al cargar un nivel y cómo nacen los objetos de las entidades.
4. Después, el subsistema que se quiera tocar.

## Juego (LEVEL y LEVEL2P)

| documento | subsistema | archivos principales |
|---|---|---|
| [`arranque.md`](arranque.md) | arranque, overlays, heap, bucle del nivel, pausa y fin | `src/main/main_text2.c`, `src/level/main_loop.c`, `src/level/idle.c` |
| [`escena.md`](escena.md) | carga de escena, archivos del nivel, compartimentos (TSP), entidades | `load_scene.c`, `scene.c`, `spawn.c`, `tsp.c`, `cd.c`, `builtin.c` |
| [`objetos.md`](objetos.md) | objetos genéricos, clases, lista, manejadores | `objects.c` |
| [`ia.md`](ia.md) | IA: visión, puntos de la escena, rutas, comportamientos | `ai_sight.c`, `anim.c` |
| [`animacion.md`](animacion.md) | programas de animación (`AnimCmd_*`), variables, poses y esqueletos | `anim.c`, `anim_cmd.c`, `pose.c` |
| [`guiones.md`](guiones.md) | mensajes, guiones (`Script_Run`), disparadores | `script.c`, `event.c`, `trigger.c` |
| [`camara.md`](camara.md) | cámara y volumen de visión | `camera.c`, `view.c` |
| [`jugador.md`](jugador.md) | jugador, mando, controles y armas | `player.c`, `control.c`, `pad.c` |
| [`proyectiles.md`](proyectiles.md) | balas, granadas, cohetes y marcas de impacto | `projectile.c`, `decal.c` |
| [`colision.md`](colision.md) | suelo, paredes, rayos y choques entre objetos | `collide.c`, `floor.c`, `walls.c`, `obj_collide.c` |
| [`enemigos.md`](enemigos.md) | enemigos, perros, decorados, armas fijas, recogibles, V2 | `enemy*.c`, `dog.c`, `blood.c`, `prop.c`, `pickup.c`, `v2.c` |
| [`efectos.md`](efectos.md) | explosiones, humo, chispas, trozos, fundidos de pantalla | `debris.c`, `explosion.c`, `fade.c`, `particles.c` |
| [`dibujo.md`](dibujo.md) | fotograma, `DrawCtx`, modelos, cielo, dibujo en asm del SLUS | `display.c`, `render.c`, `matrix.c`, `sky.c`, `src/main/comp_draw.h` |
| [`hud.md`](hud.md) | textos, paneles, anillo de salud, munición, menú de pausa | `text.c`, `panel.c`, `hit_indicator.c` |
| [`sonido.md`](sonido.md) | bancos y voces de la SPU, música por CD, flujos; sonido de la shell | `sound.c`, `music.c`, `cd.c`, `src/shell/sound.c` |
| [`dos_jugadores.md`](dos_jugadores.md) | LEVEL2P: cómo está construido, potenciadores, radar, fin de partida | `src/level2p/` |

## Shell (SHELL.BIN)

| documento | subsistema | archivos principales |
|---|---|---|
| [`shell.md`](shell.md) | base de la shell (memoria, archivos, recursos, gráficos, mando, fundidos) y modelos 3D | `shell_main.c`, `file.c`, `gfx.c`, `resource.c`, `model.c` |
| [`menus.md`](menus.md) | sistema de menús y las 28 pantallas | `menu.c`, `menu_draw.c`, `screen.c`, `*_menu.c` |
| [`memory_card.md`](memory_card.md) | tarjeta de memoria, guardar y cargar | `card.c`, libmcrd (`game_800768D0.c`…) |
| [`video.md`](video.md) | vídeos (MDEC) | `movie.c`, libpress (`game_800786F8.c`) |

## Transversales

| documento | qué |
|---|---|
| [`memoria.md`](memoria.md) | mapa de memoria, overlays, heap y qué mover para crecer (eje D) |
| [`plataforma.md`](plataforma.md) | qué depende de la PS1, función a función; compilador moderno; formatos del disco (eje E) |
