# Próximas versiones: más rendimiento sin perder nada

30 de diciembre de 2026. **Plan, sin empezar.** Lo medido se dice que está medido; las ganancias de cada paso son estimaciones hasta que se prueben.

**Meta:** dos jugadores a 4K con Flux por encima de 120 FPS (8,3 ms por fotograma) también en lo más cargado, con la imagen de ahora.

## Dónde se va el tiempo hoy

RTX 5080, 4K, dos jugadores en la arena, Flux sin reescalar: 93 FPS, **10,8 ms** por fotograma. La gráfica va al 99 %, así que manda ella.

| Parte | ms de cada fotograma |
| --- | --- |
| Dibujar las dos vistas | 9,4 |
| Todo lo demás: menús, juntar las vistas, enseñar la imagen | 1,4. **Nadie lo ha medido por dentro** |

Cada vista cuesta 4,7 ms, repartidos en unos cuarenta pasos pequeños. Ninguno destaca, así que no hay un arreglo único: hay que quitar trabajo de muchos.

| Grupo, en una vista | ms | Qué se puede hacer |
| --- | --- | --- |
| Lo que se ve de frente (`camera`) | 0,5 | Poco: es el rayo principal |
| Lo que se ve a través de agua y cristal, y los reflejos | 0,9 | Hacerlo solo donde hay agua, cristal o brillo. **Versión 3** |
| Lámparas y luz rebotada | 0,8 | Poco sin cambiar la imagen |
| Material, movimiento, montaje final y color | 1,1 | Leer menos memoria por píxel. **Versión 3** |
| Lluvia, nieve, agua y relieve, sin nada que hacer | 0,2 | No hacerlos. **Versión 2** |

La última fila sale de una medida con un jugador a 4K: cinco pasos que en seco no pintan nada suman 0,38 ms.

## Ya mismo, sin programar: DLSS en Quality

Con Flux nunca se había medido. Dos jugadores a 4K, el mismo día y en el mismo sitio (la fila sin reescalar es de la noche anterior):

| Flux a 4K | Arena | Separados | Ruido |
| --- | --- | --- | --- |
| Sin reescalar | 93 FPS | 107 | 0,01 |
| **DLSS, Quality** | **116** | **128** | 0,02 a 0,06 |
| DLSS, Performance | 130 | 148 | 0,20. En un sitio oscuro, 1,5 |
| DLSS, Quality, con *Ray Reconstruction* | 70 | 82 | 0,10 |

**Quality da un 25 % más.** En las capturas no se ve peor, pero falta mirarlo en la tele y en movimiento. *Ray Reconstruction* hay que dejarlo **apagado** con Flux: a
4K cuesta más que todo lo que ahorra.

## Versión 2 · `couch.2` · Traer lo nuevo de Radiante, y no hacer lo que no se ve

**Primero, lo nuevo.** El 29 y el 30 de diciembre el autor ha publicado 32 cambios (hasta `2025766e`), y tres afectan a este plan:

- **Flux es ahora su modo principal, y PT queda retirado:** se puede elegir, pero lo nuevo se hará para Flux. Es el que usamos.
- **Los pasos de Flux se llaman `flux_...`** en vez de `phone_...`. Este plan ya usa los nombres nuevos. Tocar los shaders antes de traerlos sería hacerlo dos veces.
- **Una instalación nueva trae *Ray Reconstruction* encendido.** Con dos a 4K hay que apagarlo.

También arregla la luz de habitaciones y cuevas, el HDR, y la memoria de los hilos del terreno, que aquí ya estaba arreglada.

- [ ] **Unirlo y repetir las pruebas y las medidas.** En un ensayo chocan cuatro archivos: `ChunkManager.java`, `retire.cpp`, `retire.hpp` y `native/src/tools/CMakeLists.txt`.
  Las medidas de esta página son de antes, así que hay que volver a tomarlas.

**Después, lo más seguro:** la imagen tiene que salir idéntica. En la versión nueva del autor estos pasos siguen haciéndose siempre.

- [ ] **Medir los 1,4 ms de fuera del trazado.** Es lo primero, porque puede ser lo más fácil de recortar, o no poderse tocar.
- [ ] **Saltarse la lluvia y la nieve en seco** (`flux_fall`, `flux_snow`, `flux_rain`). Hoy recorren toda la pantalla para no hacer nada. `flux_fall` tiene que
  pasar una vez más al dejar de llover, para borrar su capa.
- [ ] **Hacer solo uno de los dos pasos de relieve** (`flux_carve`, `flux_carve_smooth`). Según los ajustes, uno de ellos nunca hace nada.
- [ ] **Elegir Flux con DLSS en Quality** como recomendado, si en la tele convence.

Ganancia esperada: 0,3 a 0,4 ms, un 3 %, más lo que salga de los 1,4. Toca `configs.json` y `ray_tracing_frames.cpp`: fácil de unir con versiones nuevas de Radiante.

## Versión 3 · `couch.3` · Cada zona, solo lo suyo

- [ ] **Partir la pantalla en cuadros de 8×8** y apuntar cuáles tienen agua, cristal, brillo o cielo. Los pasos de cada cosa se lanzan solo en esos cuadros, y la
  gráfica decide cuántos (`vkCmdDispatchIndirect`).
- [ ] **Leer menos memoria por píxel.** Flux guarda 96 bytes de estado por píxel (`flux_state`), y casi todos los pasos lo leen. Probar primero a juntar
  `flux_surface` y `flux_motion`, que leen lo mismo.

Ganancia esperada: 0,6 a 0,9 ms con lo primero, de un 6 a un 8 %; menos si la vista está llena de agua. Lo segundo no se puede estimar sin probarlo.

**Es el paso con más riesgo al actualizar:** el autor cambia estos shaders a menudo. Lo nuevo irá en archivos propios, y conviene ofrecérselo a él antes que
mantenerlo aquí. Los pasos son pequeños a propósito, por los móviles: lo que se junte tiene que seguir pasando `check_shaders.py --ray-query`.

## Versión 4 · `couch.4` · El procesador

A 4K hoy manda la gráfica. Cuanto más se la alivie, y con DLSS sobre todo, más pesará esto.

- [ ] **Criaturas.** Recogerlas cuesta 1,6 ms por jugador entre 120. Estando juntos, los dos recogen las mismas: preparar una vez lo que no depende de la cámara.
- [ ] **Terreno mientras carga.** La lista de secciones, unas 5.000, se rehace entera cada vez que cambia una: 0,5 ms por jugador. Cambiar solo la que toca.
- [ ] **El parón al entrar o salir alguien,** de 0,1 a 0,3 segundos. Ver qué parte se puede preparar antes de cambiar el tamaño.

Se nota en los tirones y a 1440p más que en la media a 4K. Son archivos de Java y de C++ que el autor también toca: cambios pequeños.

## Versión 5 · `couch.5` · PT, solo si lo queréis usar

El autor lo ha retirado, así que lo que se haga aquí habrá que mantenerlo.

Con dos va a 45 FPS a 4K con DLSS. El autor midió su reparto en [performance-audit.md](../dev/performance-audit.md), con otra gráfica:

- [ ] **Las lámparas son la mitad del fotograma, incluso de día.** No lanzar su rayo donde no hay ninguna cerca. Donde de verdad no llega luz, la imagen no cambia.
- [ ] **Medir *One Bounce + Cache* con dos jugadores.** Ya es un ajuste, y a él le ahorraba entre un 22 y un 38 %. Cambia un poco la luz, así que se queda como opción.
- [ ] **Probar otra vez a reordenar los rayos** (*Shader Execution Reordering*), ahora con la extensión común de Vulkan. Ahorraba un 25 %, pero rompía el agua y colgaba la
  gráfica: solo si la nueva no lo hace.

## Qué se descarta

| Idea | Por qué |
| --- | --- |
| Reescribir el motor en Rust | El tiempo se va en la gráfica y en los shaders, que serían los mismos |
| Flux con *Ray Reconstruction* a 4K | Medido: 70 FPS frente a 93 |
| Atajos para hojas y hierba (*opacity micromaps*) | Ya los usa |
| ReSTIR para las lámparas | El autor lo midió: más lento y con manchas |
| Menos rayos, menos distancia o menos efectos por defecto | Es perder imagen, no optimizar. Siguen en los ajustes para quien los quiera |
| Un solo terreno para los dos cuando van juntos | Ahorra memoria, que sobra, y no FPS. El motivo, en [VIEWS.md](VIEWS.md) |

## Reglas para no perder nada

1. **Un cambio cada vez,** medido antes y después en el mismo sitio y con el PC libre. Si no gana más que la diferencia entre dos partidas iguales, no se queda.
2. **La misma imagen.** En las versiones 2 a 4, comparada con la de antes con la cámara quieta. Lo que cambie la imagen es un ajuste, apagado de serie.
3. **Con uno y con dos jugadores.** Con uno no puede ir peor que Radiante.
4. **Los sitios que rompen cosas:** lluvia y nieve empezando y acabando, bajo el agua, detrás de cristal, de noche con antorchas, en el Nether y el End, y con paquetes de shaders.
5. **Antes de empezar cada versión,** traer lo nuevo de Radiante con [ACTUALIZAR.md](ACTUALIZAR.md): puede que el autor ya lo haya hecho.

## Orden

2, 3 y 4; la 5, solo si hace falta. La parte de optimizar de la 2 es corta y dice cuánto hay fuera del trazado. Si con DLSS y la 2 ya se pasa de 120 FPS en lo más cargado, la 3 deja de correr prisa y conviene hacer antes
la 4, que quita tirones.
