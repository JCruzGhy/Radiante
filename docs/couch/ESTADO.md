# Estado de Radiante para Couchcraft

**1.4.0-couch.1** · Minecraft 26.4.1 · Rama `feat/1.4.0-couch.1` · 30 de diciembre de 2026

**Funciona con dos jugadores, y con cuatro.** Cada uno ve su mundo, limpio, juntos o en dimensiones distintas. Parte de
[Radiante](https://github.com/Gabrieli2806/Radiante) 1.4.0 y un arreglo suyo posterior para Linux.

Este repositorio es una copia de Radiante para que funcione con [Couchcraft](https://github.com/JCruzGhy/Couchcraft): varios jugadores en la misma pantalla, con
trazado de rayos.

| Documento | Para qué |
| --- | --- |
| [VIEWS.md](VIEWS.md) | Cómo está hecho y por qué (en inglés) |
| [ACTUALIZAR.md](ACTUALIZAR.md) | Qué archivos cambia, y cómo traer una versión nueva de Radiante |
| [COMPILAR.md](COMPILAR.md) | Compilar el motor en este PC, sin instalar nada |
| [PLAN-OPTIMIZAR.md](PLAN-OPTIMIZAR.md) | Las próximas versiones: dónde se va el tiempo y cómo ganar más FPS sin perder nada |

## Qué poner en los ajustes

Para la tele a 4K, **Flux sin reescalar**: Ray Tracer, *Radiante Flux*; Upscaler, *Native*. Con DLSS en *Quality* da un 25 % más (116 FPS
en vez de 93, con dos), y falta mirarlo en la tele; *Ray Reconstruction*, apagado. PT se ve algo mejor en luces y reflejos, pero va a la mitad.

## Qué se ha medido

RTX 5080, con el PC libre. El original, donde se pudo medir.

| Dos jugadores | Original | Ahora |
| --- | --- | --- |
| **Flux a 4K**, en la arena | Sin medir | **93 FPS** |
| **Flux a 4K con DLSS en Quality**, en la arena | Sin medir | **116 FPS** |
| **Flux a 4K**, entre 120 criaturas | Sin medir | **81 FPS** |
| **Flux a 4K**, volando sobre terreno nuevo | Sin medir | **111 a 121 FPS** |
| Flux a 1440p, en la arena | 15 a 17 FPS | 162 FPS |
| PT con DLSS a 1440p, en la arena | 17 FPS | 48 FPS |
| PT con DLSS a 4K, en la arena | Sin medir | 46 FPS |
| Flux a 1440p, el 1 % más lento volando | 36 ms, con solo las vistas | 15 ms |

| Un jugador | Original | Ahora |
| --- | --- | --- |
| Flux a 1440p, en la arena | 194 a 201 FPS | 204 a 210 FPS |
| Flux a 4K, en la arena | Sin medir | 101 FPS |
| PT con DLSS a 1440p, en la arena | 92 FPS | 91 FPS |

A 4K, dos jugadores cuestan casi lo mismo que uno: son los mismos píxeles, y manda la gráfica.


El ruido es cuánto cambia la imagen quieta de un fotograma a otro, de 0 a 255, mirando un suelo:

| | Un jugador | Dos, original | Dos, ahora |
| --- | --- | --- | --- |
| Flux | 0,01 | 0,01 a 0,05 | 0,01 |
| PT con DLSS | 0,03 | 2,1 a 2,6 | 0,10 |

## Qué se ha arreglado

- [x] **Cada jugador tiene su imagen anterior, su cámara, su brillo y su terreno.** Era la causa del ruido y de que el mundo se rompiera al separarse.
- [x] **También con tres y cuatro.** Con cuatro, el original se quedaba esperando para siempre.
- [x] **Las cachés de nubes, cofres, criaturas, lluvia, huellas, niebla, agua y faros,** una por jugador.
- [x] **Las fórmulas de los shaders se compilan una vez,** no en cada fotograma. Preparar una vista pasa de 1,7 a 0,6 ms de procesador.
- [x] **Las nubes se construyen una vez y luego solo se mueven.** Antes daban un tirón de 30 ms cada 12 bloques, por cada jugador. Y sin parar al anochecer, según el código: eso no se ha medido.
- [x] **La memoria de los hilos que construyen el terreno** se libera. Se perdía en cada viaje a otra dimensión.
- [x] **Fotogramas generados, HDR y modo foto** se apagan con la pantalla dividida, y vuelven al quedarse uno solo. Trabajan sobre una sola cámara.
- [x] El aviso «Shaders listos» ya no sale a todos cada vez que alguien entra.

Lo de las fórmulas, las nubes y la memoria mejora también con un solo jugador.

## Qué se ha probado

Con las partidas automáticas de Couchcraft y el trazado puesto. Con Flux, salvo donde se dice.

| Partida | Qué hace | Resultado |
| --- | --- | --- |
| `endurance` | Tres invitados entran, van a tres dimensiones y salen, ocho veces | 9 de 9. La memoria no crece |
| `session` | Partida larga con cuatro | 19 de 19 |
| `return` | Guardar, salir al menú y volver | 26 de 26 |
| `profiles` | Quién abre el mundo, y que se vaya quien lo abrió | 65 de 65 |
| `together`, `controllers` | Repartos de pantalla, mandos y chat | 19 de 19 y 33 de 33 |
| `menus` | Inventarios y menús | 24 de 27. Las tres que fallan esperan que ningún mod tenga teclas, y Radiante las tiene |
| `radiante`, parte `switching` | Con dos dentro: Flux, PT, sin trazado y otra vez con él | Bien |
| `mods`, parte `horizon` | Distant Horizons, con los jugadores a 40.000 bloques | Cada uno tiene su paisaje lejano, a 200 FPS a 1440p |

También se ha jugado con el **verificador de Vulkan** (viene con el SDK): Flux con dos jugadores, sin ningún error. Cambiando de Flux a PT sale uno que ya traía Radiante:
usa una opción de sincronización (`SHADER_BINDING_TABLE_READ`) sin pedir la extensión que la define. En NVIDIA no se nota.


## Qué falta

- [ ] **Traer los 32 cambios nuevos de Radiante** (29 y 30 de diciembre). Chocan cuatro archivos. Es lo primero de la [próxima versión](PLAN-OPTIMIZAR.md).
- [ ] **Jugar una tarde de verdad**, con los mandos y en la tele. Todo lo anterior lo ha jugado una máquina.
- [ ] **Al entrar o salir alguien** hay un parón de 0,1 a 0,3 segundos: se rehace la imagen de todos, porque cambia el tamaño de cada parte.
- [ ] **HDR con la pantalla dividida** no da las luces más fuertes. Con uno solo, sí.
- [ ] **Entre muchas criaturas a 1440p** manda el procesador (100 FPS con 120). Recoger las criaturas cuesta 1,6 ms por jugador. A 4K manda la gráfica.
- [ ] **Mientras carga el terreno**, preparar la escena cuesta 0,5 ms más por jugador: la lista de secciones se rehace entera cada vez que cambia una.
- [ ] **El terreno se guarda dos veces** aunque los jugadores estén juntos. Con 16 GB sobra: con dos a 4K son unos 6.
- [ ] **Sin probar:** AMD e Intel, NeoForge y Forge, y la realidad virtual, que comparte parte de este código.


## Decisiones

- **`main` es la base**, no `mc/26.4`. Al subir una rama `mc/...`, GitHub publica una versión, y aquí no se quiere.
- **La versión lleva `-couch.N`** detrás de la de Radiante. Con ese guion, su flujo de GitHub nunca la subiría a Modrinth ni a CurseForge.
- **Cambios pequeños y en pocos archivos.** Radiante se mueve mucho: 128 cambios entre el 1 y el 28 de diciembre. Cuanto menos se toque, más fácil es
  traer sus versiones nuevas.
- **Un motor por jugador, no uno que dibuje dos cámaras a la vez.** Así los shaders y los módulos de Radiante no cambian.
