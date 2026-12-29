# Estado de Radiante para Couchcraft

**Radiante 1.4.0** · Minecraft 26.4.1 · Rama `feat/1.4.0-couch.1` · 29 de diciembre de 2026

**Solo hay documentos.** El código es el de [Radiante](https://github.com/Gabrieli2806/Radiante), sin cambios: su 1.4.0 y un arreglo posterior para Linux.

Este repositorio es una copia de Radiante para que funcione con [Couchcraft](https://github.com/JCruzGhy/Couchcraft): varios jugadores en la misma
pantalla, con trazado de rayos. Cómo está pensado, en [VIEWS.md](VIEWS.md) (en inglés).

## Qué falla con dos jugadores

Radiante cree que la segunda vista es el fotograma siguiente de la primera. De ahí sale todo:

| Fallo | Por qué | Seguridad |
| --- | --- | --- |
| Unos 25 FPS | En cada vista se tira y se rehace lo que se guardaba: nubes, cofres y carteles, piezas de las criaturas y mapa de lluvia | Leído en el código. Falta medir cuánto pesa cada cosa |
| Ruido | El historial que limpia la imagen, la cámara anterior y los contadores son del otro jugador | Leído en el código, y el ruido está medido |
| Se mezclan los mundos | Una sola rejilla de terreno para todos | Leído en el código, y visto en partida |
| Flux también se estropea al separarse | Guarda la luz de unos 64 bloques alrededor de una sola cámara, y la olvida si cambia el cielo | Leído en el código. **Sin probar** |
| Con 3 o 4 jugadores no funciona | Con 4 se queda esperando para siempre. Con 3 rehace el motor en cada vista | Leído en el código. **Sin probar** |

## Pasos

- [x] **0. Repositorio, ramas, normas y diagnóstico.**
- [ ] **1. Cachés de cada jugador, en Java.** No hace falta compilar el motor.
  Terminado cuando dos jugadores juntos, con Flux a 4K, pasen de 60 FPS.
- [ ] **2. Una vista para cada jugador, en el motor.** Historial, cámara, contadores y brillo propios.
  Terminado cuando el ruido con dos jugadores sea el de uno solo, con PT y con Flux.
- [ ] **3. Un terreno para cada jugador.**
  Terminado cuando cada uno vea lo suyo juntos, a 3000 bloques, y con uno en el Nether o en el End.
- [ ] **4. Entrar, salir y cambiar el reparto de la pantalla** sin parones largos ni memoria que crezca.
- [ ] **5. Cuatro jugadores.** Que funcione, aunque vaya más lento.

En todos: con un solo jugador, la misma imagen y los mismos FPS que Radiante 1.4.0.

## Qué hace falta para compilar el motor

A partir del paso 2. En este PC, el 29 de diciembre de 2026:

| Programa | Está |
| --- | --- |
| JDK 25 | Sí, en `~/.jdks`. `JAVA_HOME` apunta al 17 |
| Visual Studio 2026 Build Tools, con C++ | No |
| SDK de Vulkan 1.4.341 | No |
| Python 3, para comprobar los shaders | No |
| Librerías de DLSS v310.9.16 | No |

`native/setup-windows.ps1` dice qué falta, y con `-Install` lo instala.

GitHub también puede compilarlo sin instalar nada, al abrir un PR hacia `main`.

## Qué cambia respecto a Radiante

Nada en el código. Archivos nuevos: `docs/couch/` y `.claude/rules/`. Cambiado: `CLAUDE.md`.

## Decisiones

- **`main` es la base**, no `mc/26.4`. Al subir una rama `mc/...`, GitHub publica una versión, y aquí no se quiere.
- **La versión llevará `-couch.N`** detrás de la de Radiante, desde el primer cambio de código. Con ese guion, su flujo de GitHub nunca la subiría a Modrinth ni a CurseForge.
- **Cambios pequeños y en pocos archivos.** Radiante se mueve mucho: 128 cambios entre el 1 y el 28 de diciembre. Cuanto menos se toque, más fácil es
  traer sus versiones nuevas.
- **Flux primero, PT después.** Flux es el único que llega a 4K sin reescalar. El arreglo del paso 2 vale para los dos.
