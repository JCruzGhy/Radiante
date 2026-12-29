# Estado de Radiante para Couchcraft

**1.4.0-couch.1** · Minecraft 26.4.1 · Rama `feat/1.4.0-couch.1` · 29 de diciembre de 2026

**Los FPS con dos jugadores, arreglados con Flux.** Falta el ruido y separar los mundos. Parte de [Radiante](https://github.com/Gabrieli2806/Radiante) 1.4.0 y un arreglo suyo
posterior para Linux.

Este repositorio es una copia de Radiante para que funcione con [Couchcraft](https://github.com/JCruzGhy/Couchcraft): varios jugadores en la misma
pantalla, con trazado de rayos. Cómo está pensado, en [VIEWS.md](VIEWS.md) (en inglés).

## Qué falla con dos jugadores

Radiante cree que la segunda vista es el fotograma siguiente de la primera. De ahí sale todo:

| Fallo | Por qué | Seguridad |
| --- | --- | --- |
| De 180 a 17 FPS | En cada vista se tiraban y se rehacían las nubes, los cofres y carteles, y las piezas de las criaturas. Casi todo eran las nubes | Medido, y **arreglado** |
| Ruido | El historial que limpia la imagen, la cámara anterior y los contadores son del otro jugador | Leído en el código, y el ruido está medido |
| Se mezclan los mundos | Una sola rejilla de terreno para todos | Leído en el código, y visto en partida |
| Flux también se estropea al separarse | Guarda la luz de unos 64 bloques alrededor de una sola cámara, y la olvida si cambia el cielo | Leído en el código. **Sin probar** |
| Con 3 o 4 jugadores no funciona | Con 4 se queda esperando para siempre. Con 3 rehace el motor en cada vista | Leído en el código. **Sin probar** |

## Pasos

- [x] **0. Repositorio, ramas, normas y diagnóstico.**
- [x] **1. Cachés de cada jugador, en Java.** Dos jugadores juntos, con Flux a 4K, van a 65 FPS. El objetivo eran 60.
  - [ ] Falta lo mismo con la niebla y el color del agua de cada bioma, que son uno para todos (`BiomeAmbiance`, `BiomeClimate`, `WaterBody`,
    `PackWeather`, `PackPlayer` y `LightningFlash`). No afecta a los FPS.
- [ ] **2. Una vista para cada jugador, en el motor.** Historial, cámara, contadores y brillo propios.
  Terminado cuando el ruido con dos jugadores sea el de uno solo, con PT y con Flux.
- [ ] **3. Un terreno para cada jugador.**
  Terminado cuando cada uno vea lo suyo juntos, a 3000 bloques, y con uno en el Nether o en el End.
- [ ] **4. Entrar, salir y cambiar el reparto de la pantalla** sin parones largos ni memoria que crezca.
- [ ] **5. Cuatro jugadores.** Que funcione, aunque vaya más lento.

En todos: con un solo jugador, la misma imagen y los mismos FPS que Radiante 1.4.0.

## Qué se ha medido

Con la partida `radiante` de Couchcraft, en una RTX 5080: una arena con criaturas, cofres, agua y lava. Flux va sin reescalar, y PT como viene
de fábrica: DLSS con Ray Reconstruction en su modo más rápido.

| | Original | Con el paso 1 |
| --- | --- | --- |
| Flux, dos jugadores, 1440p | 15 a 17 FPS | 101 a 103 FPS |
| **Flux, dos jugadores, 4K** | Sin medir | **65 FPS** |
| Flux, un jugador, 1440p | 194 a 201 FPS | 195 a 198 FPS |
| Flux, un jugador, 4K | Sin medir | 93 FPS |
| PT con DLSS, dos jugadores, 1440p | 17 FPS | 41 FPS |
| PT con DLSS, un jugador, 1440p | 92 FPS | 96 FPS |

Con un jugador no se pierde nada. Esa comparación es la de la parte `alone`, con el PC libre: con otra partida abierta los números bajan a la mitad.

El ruido sigue igual, como se esperaba. Es cuánto cambia la imagen quieta de un fotograma a otro, de 0 a 255, mirando un suelo:

| | Un jugador | Dos jugadores |
| --- | --- | --- |
| Flux | 0,01 a 0,02 | 0,01 a 0,05 |
| PT, con DLSS | 0,03 a 0,04 | 2,1 a 2,6 |

Con PT y dos jugadores la imagen hierve y se ve como una acuarela. Es lo que arregla el paso 2. Con FSR en lugar de DLSS es aún peor.

**Sin probar:** PT a 4K, las huellas y las ondas, y entrar y salir muchas veces.

## Compilar el motor

Hace falta a partir del paso 2, y **falta decidir cómo**.

- **GitHub**, descartado por lento: al autor de Radiante, la parte de Windows le tarda allí entre 10 y 15 minutos.
- **Un Mac** no sirve: el motor es para Windows y se compila con las herramientas de Microsoft. Haría falta un Windows dentro del Mac.
- **Propuesta:** en el PC, con todo en una sola carpeta y sin instaladores: el compilador de Microsoft, el SDK de Vulkan, CMake y Python en sus versiones
  portátiles. No deja nada en marcha, y para quitarlo se borra la carpeta. **Sin probar:** las instrucciones de Radiante piden Visual Studio 2026 instalado.

La parte de Java se compila en el PC, con el JDK 25 que ya está en `~/.jdks`. `JAVA_HOME` apunta al 17.

## Qué cambia respecto a Radiante

Archivos nuevos: `RadianteViews` (las órdenes públicas), `PerView` (guarda algo por cada vista), `docs/couch/` y `.claude/rules/`.

Cambiados, casi solo en sus declaraciones: `CloudGeometry`, `BlockEntityCache`, `RigidPartCache`, `RainExposure`, `WaterRipples`, `SnowPrints` y `Footsteps`,
y quien los llama. También `CLAUDE.md`, la versión y la guía de la API.

## Decisiones

- **`main` es la base**, no `mc/26.4`. Al subir una rama `mc/...`, GitHub publica una versión, y aquí no se quiere.
- **La versión lleva `-couch.N`** detrás de la de Radiante. Con ese guion, su flujo de GitHub nunca la subiría a Modrinth ni a CurseForge.
- **Cambios pequeños y en pocos archivos.** Radiante se mueve mucho: 128 cambios entre el 1 y el 28 de diciembre. Cuanto menos se toque, más fácil es
  traer sus versiones nuevas.
- **Lo que pasa a ser de cada vista solo pierde el `static`**, y conserva su nombre. Así cambian pocas líneas.
- **Flux primero, PT después.** Flux es el único que llega a 4K sin reescalar. El arreglo del paso 2 vale para los dos.
