# Estado de Radiante para Couchcraft

**1.4.0-couch.4** · Minecraft 26.4.1 · Rama `feat/1.4.0-couch.4` · 30 de diciembre de 2026

**Funciona con dos jugadores, y con cuatro.** Cada uno ve su mundo, limpio, juntos o en dimensiones distintas. Parte de
[Radiante](https://github.com/Gabrieli2806/Radiante) 1.4.0 y de lo que su autor ha publicado después, hasta el 30 de diciembre (`2025766e`).

Este repositorio es una copia de Radiante para que funcione con [Couchcraft](https://github.com/JCruzGhy/Couchcraft): varios jugadores en la misma pantalla, con
trazado de rayos.

| Documento | Para qué |
| --- | --- |
| [VIEWS.md](VIEWS.md) | Cómo está hecho y por qué (en inglés) |
| [ACTUALIZAR.md](ACTUALIZAR.md) | Qué archivos cambia, y cómo traer una versión nueva de Radiante |
| [COMPILAR.md](COMPILAR.md) | Compilar el motor en este PC, sin instalar nada |
| [PLAN-OPTIMIZAR.md](PLAN-OPTIMIZAR.md) | Las próximas versiones: dónde se va el tiempo y cómo ganar más FPS sin perder nada |

## Qué poner en los ajustes

Para la tele a 4K, **Flux con DLSS en Quality**: Ray Tracer, *Radiante Flux*; Upscaler, *DLSS*, modo *Quality*; **Ray Reconstruction, apagado**, que a 4K cuesta más de
lo que ahorra. Una instalación nueva lo trae encendido.

*Native* no suaviza los bordes, y las hojas lejanas parpadean con el viento. PT se ve algo mejor en luces y reflejos, pero va a la mitad, y su autor lo ha retirado.

## Qué trae la 1.4.0-couch.4

Alivia el procesador. La imagen es la misma.

- [x] **Mientras carga el mundo, solo se rehacen las secciones de terreno que cambian.** Antes, la lista entera, unas 5.000, en la mitad de los fotogramas.
- [x] **Cada pieza de criatura cuesta menos.** Entre 120 criaturas son unas mil, y por cada una se copiaba una ficha entera.
- [x] **Lo que se guarda de un fotograma a otro ya no se busca por su nombre** cada vez.

| Dos jugadores a 4K, Flux y DLSS en Quality | couch.3 | couch.4 | Gráfica, ahora |
| --- | --- | --- | --- |
| **Entre 120 criaturas**, con el mundo cargando | 93, 93 y 96 FPS | **107, 109 y 112** | 88 a 90 %. Antes, 72 a 80 % |
| Las mismas, al volver P2 de lejos | 118 a 121 | 120 a 126 | 95 a 97 % |
| Volando juntos | 128 y 129 | **137 y 138** | 90 y 93 % |
| Volando separados | 147 y 147 | 148 y 150 | 96 % |
| En la arena | 122 y 122 | 121 y 122 | |
| Separados, P2 a 3000 bloques | 72 y 73 | 70 y 88 | Sin medir. Depende de dónde caiga P2: no sirve para comparar |

El 1 % más lento volando juntos baja de 19 a 20 ms a 15 o 16. Con un solo jugador en la arena da lo mismo, 150 FPS de media en cuatro partidas de cada versión.

**Compartir las criaturas entre los dos jugadores no se ha hecho.** Era el plan, pero al medirlo solo coincidía la postura de 1 de cada 3, y casi ninguna de las que andan. El motivo, en
[VIEWS.md](VIEWS.md).

Comprobado con el jar final: `endurance` con cuatro, 9 de 9; lluvia; cambio de ajustes; las 12 pruebas del motor, una nueva; y el verificador de Vulkan con dos jugadores. Mirada la imagen de
criaturas con armadura, brillo, contorno, ojos y luz propia, sus sombras y su reflejo en el agua: con uno, juntos, a 3000 bloques, con P2 en el Nether y andando. **Mirarla sirvió:** a mitad
de camino habían desaparecido las nubes, y ningún número lo decía. **No se han repetido** las demás partidas de la tabla de abajo, ni PT más que al cambiar de ajustes.

## Qué trajo la 1.4.0-couch.3

- [x] **La profundidad para lo que dibujan otros mods se escribe de una vez,** no con tres pasadas a la pantalla: de 0,57 a 0,05 ms a 4K, y 66 MB menos por imagen. Coincide con la de
  antes en el 99,997 % de los bits, y el resto varía igual entre dos partidas de la misma versión.
- [x] **Un fallo de la couch.2:** al construir el motor se abría un fotograma que nadie cerraba, por preguntar entonces si llovía. En NVIDIA no se notaba. Lo encontró el verificador de Vulkan.

| Dos jugadores a 4K, Flux y DLSS en Quality | couch.2 | couch.3 | Gráfica, ahora |
| --- | --- | --- | --- |
| En la arena | 116 FPS | **123 y 124** | |
| **Entre 120 criaturas** | 89 | **93 y 94** | **81 y 82 %: manda el procesador** |
| Volando juntos | 123 | **130 y 132** | 87 y 89 % |
| Volando separados | 136 | **145 y 148** | 92 y 94 % |

Con uno solo, de 135 a 146 y 148. Una partida de la couch.2 y dos de la couch.3, el mismo día. Con «Overlays de Otros Mods» apagado, la arena sube a 129; solo si no usáis mods que dibujen en
el mundo (Litematica, marcadores de mapas).

Comprobado: `endurance` con cuatro, 9 de 9, lluvia, y el verificador de Vulkan con dos jugadores y cambiando ajustes. Quedan el aviso que ya traía Radiante y uno interno del propio verificador.

## Qué trajo la 1.4.0-couch.2

- [x] **Lo nuevo de Radiante,** 32 cambios: la luz de ventanas y cuevas, el HDR sin reiniciar, y Flux como modo principal.
- [x] **Menos manchas al girar en habitaciones oscuras.** Venían con esos cambios. Lo recién visto mezcla la luz con zonas más lejanas durante sus primeros 32 fotogramas.
- [x] **La lluvia, la nieve y el relieve no cuestan nada cuando no hay.** Quita 0,28 ms por fotograma a 4K, medido paso a paso. En los FPS no se distingue del azar.

«Separados» depende del sitio que tocara en cada mundo: es orientativo.

| Dos jugadores a 4K | Arena | Separados | Hojas que saltan |
| --- | --- | --- | --- |
| Flux, *Native* | 87 a 93 FPS | 105 a 108 | 100 a 270 de cada 10.000 |
| **Flux, DLSS en Quality** | **114 FPS** | **127** | **1 a 11** |

| Pared oscura, justo después de girar | Manchas | Luz de la ventana en el techo |
| --- | --- | --- |
| couch.1 | 2,5 a 2,6 % | 29 a 30 |
| Con lo nuevo de Radiante, sin el arreglo | 3,4 % | 38 a 39 |
| **couch.2** | **2,6 a 2,8 %** | **37** |

Comprobado con las partidas automáticas: `endurance` con cuatro, 9 de 9; lluvia, y cambio de ajustes con dos dentro. Las 41 combinaciones de shaders compilan en Flux y en PT, y los
10 paquetes de ejemplo también. **No se han repetido** las demás partidas de la tabla de abajo, que son de la couch.1.

## Qué se ha medido

Con la 1.4.0-couch.1. RTX 5080, con el PC libre. El original, donde se pudo medir.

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

- [ ] **Jugar una tarde de verdad**, con los mandos y en la tele. Todo lo anterior lo ha jugado una máquina.
- [ ] **Al entrar o salir alguien** hay un parón: se rehace la imagen de todos, porque cambia el tamaño de cada parte. A 4K con DLSS son unos 0,3 segundos por cada vista, y 0,2 de ellos son
  volver a hacer los pasos de Flux, que no cambian con el tamaño. Quitarlo es separar en el módulo de trazado lo que depende del tamaño: no sale sencillo.
- [ ] **Un aviso del verificador al entrar alguien con DLSS** (`vkDestroyImage-image-01000`): DLSS destruye una imagen suya que cree aún en uso. Ya estaba en la couch.3, que se comprobó sin DLSS. No
  se ha visto que haga nada.
- [ ] **HDR con la pantalla dividida** no da las luces más fuertes. Con uno solo, sí.
- [ ] **Entre muchas criaturas a 1440p** manda el procesador (100 FPS con 120, antes de la couch.4). A 4K, recogerlas y pasarlas al motor cuesta ahora 1,5 ms por jugador, de 1,8.
- [ ] **El terreno se guarda dos veces** aunque los jugadores estén juntos. Con 16 GB sobra: con dos a 4K son unos 6.
- [ ] **Sin probar:** AMD e Intel, NeoForge y Forge, y la realidad virtual, que comparte parte de este código.


## Decisiones

- **`main` es la base**, no `mc/26.4`. Al subir una rama `mc/...`, GitHub publica una versión, y aquí no se quiere.
- **La versión lleva `-couch.N`** detrás de la de Radiante. Con ese guion, su flujo de GitHub nunca la subiría a Modrinth ni a CurseForge.
- **Cambios pequeños y en pocos archivos.** Radiante se mueve mucho: 128 cambios entre el 1 y el 28 de diciembre. Cuanto menos se toque, más fácil es
  traer sus versiones nuevas.
- **Un motor por jugador, no uno que dibuje dos cámaras a la vez.** Así los shaders y los módulos de Radiante no cambian.
- **Forge y NeoForge no se compilan aquí, pero no se borran.** Su código son 43 KB. Compilarlos eran 9 segundos y 1,3 GB de disco. GitHub los sigue comprobando.
- **Android y Linux tampoco se borran.** En Windows no se compilan ni gastan nada al jugar. Borrarlos obligaría a resolver a mano cada cambio de su autor: en los 32 del 30 de diciembre,
  16 archivos más, y puede que otros 8. Además, Flux nació para los móviles y comparten el código.
