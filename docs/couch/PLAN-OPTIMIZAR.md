# Próximas versiones: más rendimiento sin perder nada

30 de diciembre de 2026. **Hechas las versiones 2 y 3.** Los tiempos de la primera tabla son de antes de ellas. Lo medido se dice que está medido; las ganancias de cada paso son estimaciones hasta que se prueben.

**Meta:** dos jugadores a 4K con Flux por encima de 120 FPS (8,3 ms por fotograma) también en lo más cargado, con la imagen de ahora.

## Dónde se va el tiempo hoy

RTX 5080, 4K, dos jugadores en la arena, Flux sin reescalar: 93 FPS, **10,8 ms** por fotograma. La gráfica va al 99 %, así que manda ella.

| Parte | ms de cada fotograma |
| --- | --- |
| Dibujar las dos vistas | 9,4 |
| Copiar la profundidad para lo que Minecraft dibuja encima (`mc_depth`) | 0,6. **Ahora 0,05** |
| Lo demás: menús, juntar las vistas, enseñar la imagen | 0,8 |

Cada vista cuesta 4,7 ms, repartidos en unos cuarenta pasos pequeños. Ninguno destaca, así que no hay un arreglo único: hay que quitar trabajo de muchos.

| Grupo, en una vista | ms | Qué se puede hacer |
| --- | --- | --- |
| Lo que se ve de frente (`camera`) | 0,5 | Poco: es el rayo principal |
| Lo que se ve a través de agua y cristal, y los reflejos | 0,9 | Hacerlo solo donde hay agua, cristal o brillo. **Versión 5** |
| Lámparas y luz rebotada | 0,8 | Poco sin cambiar la imagen |
| Material, movimiento, montaje final y color | 1,1 | Leer menos memoria por píxel. **Versión 5** |
| Lluvia, nieve, agua y relieve, sin nada que hacer | 0,2 | No hacerlos. **Versión 2** |

La última fila sale de una medida con un jugador a 4K: cinco pasos que en seco no pintan nada suman 0,38 ms.

## Sin programar: DLSS en Quality

Con Flux nunca se había medido. Dos jugadores a 4K, el mismo día y en el mismo sitio (la fila sin reescalar es de la noche anterior):

| Flux a 4K | Arena | Separados | Ruido |
| --- | --- | --- | --- |
| Sin reescalar | 93 FPS | 107 | 0,01 |
| **DLSS, Quality** | **116** | **128** | 0,02 a 0,06 |
| DLSS, Performance | 130 | 148 | 0,20. En un sitio oscuro, 1,5 |
| DLSS, Quality, con *Ray Reconstruction* | 70 | 82 | 0,10 |

**Quality da un 25 % más y quita el parpadeo de las hojas**, que con *Native* no tienen quien les suavice los bordes. Es lo recomendado. Falta mirarlo en la tele. *Ray Reconstruction* hay que dejarlo **apagado** con Flux: a
4K cuesta más que todo lo que ahorra.

## Versión 2 · `couch.2` · Hecha

- [x] **Lo nuevo de Radiante,** 32 cambios hasta `2025766e`. Chocaron cuatro archivos. Flux es ahora su modo principal, PT está retirado, y los pasos se llaman `flux_...`.
- [x] **Las manchas que venían con ello** en habitaciones oscuras, al girar.
- [x] **Saltarse la lluvia, la nieve y el relieve que no hay.** 0,28 ms menos con un jugador a 4K. En los FPS no se distingue de la diferencia entre dos partidas iguales.
- [x] **Medir lo de fuera del trazado.** 0,57 ms son copiar la profundidad, `mc_depth`.
- [x] **DLSS en Quality** como recomendado.

Lo nuevo de Radiante cuesta un 5 % de FPS con *Native* (88 en vez de 93): hace más con la luz.

## Versión 3 · `couch.3` · Hecha

- [x] **La profundidad para Minecraft** (`mc_depth`), de 0,57 a 0,05 ms a 4K: se dibuja directamente en su textura.
- [x] **Medir entre 120 criaturas con DLSS.** 94 FPS con la gráfica al 82 %. **Ahí manda el procesador,** así que la versión 4 pasa delante.

## Versión 4 · `couch.4` · El procesador

**Es la siguiente.** Entre 120 criaturas, con DLSS, la gráfica se queda al 82 %: tardaría unos 8,7 ms y el fotograma tarda 10,7. Quitando de 1,2 a 2 ms al procesador, de 94 a
unos 106 a 115 FPS. A partir de ahí vuelve a mandar la gráfica.

- [ ] **Criaturas.** Recogerlas cuesta 1,6 ms por jugador entre 120. Estando juntos, los dos recogen las mismas: preparar una vez lo que no depende de la cámara.
- [ ] **Terreno mientras carga.** La lista de secciones, unas 5.000, se rehace entera cada vez que cambia una: 0,5 ms por jugador. Cambiar solo la que toca.
- [ ] **El parón al entrar o salir alguien,** de 0,1 a 0,3 segundos. Ver qué parte se puede preparar antes de cambiar el tamaño.

Son archivos de Java y de C++ que el autor también toca: cambios pequeños.

## Versión 5 · `couch.5` · Cada zona, solo lo suyo

- [ ] **Partir la pantalla en cuadros de 8×8** y apuntar cuáles tienen agua, cristal, brillo o cielo. Los pasos de cada cosa se lanzan solo en esos cuadros, y la
  gráfica decide cuántos (`vkCmdDispatchIndirect`).
- [ ] **Leer menos memoria por píxel.** Flux guarda 96 bytes de estado por píxel (`flux_state`), y casi todos los pasos lo leen. Probar primero a juntar
  `flux_surface` y `flux_motion`, que leen lo mismo.

Ganancia esperada: 0,6 a 0,9 ms con lo primero, de un 6 a un 8 %; menos si la vista está llena de agua. Lo segundo no se puede estimar sin probarlo.

**Es el paso con más riesgo al actualizar:** el autor cambia estos shaders a menudo. Lo nuevo irá en archivos propios, y conviene ofrecérselo a él antes que
mantenerlo aquí. Los pasos son pequeños a propósito, por los móviles: lo que se junte tiene que seguir pasando `check_shaders.py --ray-query`.

## Versión 6 · `couch.6` · PT, solo si lo queréis usar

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

4 y luego 5; la 6, solo si hace falta. La 4 sube los FPS donde más bajan, que es entre criaturas.
