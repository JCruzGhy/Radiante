# Traer una versión nueva de Radiante

Esta copia cambia Radiante lo justo, y casi siempre de la misma forma, para que sus versiones nuevas entren sin rehacer nada. Aquí está cómo se hace, qué
archivos tocamos y qué hacer si uno choca. El porqué de cada cosa, en [VIEWS.md](VIEWS.md).

## Los pasos

```bash
git fetch upstream
git merge-tree --write-tree HEAD upstream/mc/26.4     # un ensayo: dice qué archivos chocarían, sin tocar nada
git switch -c feat/<su versión>-couch.1               # nunca una rama mc/...: GitHub publicaría una versión
git merge upstream/mc/26.4
```

Después, `mod_version` a `<su versión>-couch.1`, [compilar](COMPILAR.md) con las pruebas (`cmd //c 'native\build-portable.bat test'` y `./gradlew.bat build`),
y jugar las partidas `radiante` y `endurance` de Couchcraft con uno, dos y cuatro jugadores.

Unido hasta `2025766e`, del 30 de diciembre de 2026. Chocaron `ChunkManager`, `retire.*` y `tools/CMakeLists.txt`, por los dos lados tocando lo mismo.

**Mirar también la imagen, no solo los FPS.** Aquella vez los cambios traían manchas al girar que ninguna prueba veía. Las partes `room` y `trees` de la partida `radiante` lo miden.

## Las dos reglas que hay que mantener

**1. En Java, lo que recuerda una cámara es de cada jugador.** La clase pierde el `static` en sus campos y métodos, conserva los nombres, y gana esto:

```java
private static final PerView<Clase> VIEWS = new PerView<>(Clase::new);   // con un segundo argumento, lo que haya que liberar al irse
static Clase here() { return VIEWS.get(); }
```

Quien la llamaba con `Clase.metodo()` ahora usa `Clase.here().metodo()`. **Si choca:** se acepta lo suyo y se vuelve a quitar el `static`.

**2. En C++ no hay que hacer nada especial.** `Renderer::instance().framework()`, `buffers()` y `world()` ya responden con los del jugador que toca. Solo hay que
vigilar que lo nuevo no guarde nada de la cámara en una variable global o `static`.

Para encontrar estado nuevo que se nos escape, después de cada `merge`:

```bash
git diff main..upstream/mc/26.4 -- common/src/main/java native/src/prism | grep -E '^\+ +(private |public )?static [^(]*(;|=)' | grep -v ' final '
git diff main..upstream/mc/26.4 -- native/src/prism | grep -E '^\+(static|std::atomic|thread_local|    static) '
```

De lo que salga: si depende de dónde está la cámara o de lo que se dibujó antes, es de cada jugador. Si es un ajuste o una textura, se queda como está.

## Archivos nuevos, que no pueden chocar

| Archivo | Qué es |
| --- | --- |
| `api/RadianteViews.java` | Lo que usa Couchcraft: `create`, `select`, `close`, `isSplit` |
| `client/view/PerView.java`, `NativeViews.java` | Algo por cada jugador, y el aviso al motor |
| `render/view.hpp` | Para qué jugador trabaja cada hilo |
| `client/render/CloudFaces.java` | Las caras de las nubes, juntando las iguales. Con su prueba |
| `ray_tracing/submodules/section_list.hpp` | La lista de secciones que se dibujan, y cómo rehacer solo las que cambian. Con su prueba, `section_list_test.cpp` |
| `shader_pack/compiled_expressions.*` | Las fórmulas de los shaders, compiladas una vez. Con su prueba en `native/src/tools/` |
| `native/build-portable.bat`, `docs/couch/`, `.claude/rules/` | Compilar aquí, y nuestros documentos |

## Archivos de Radiante que cambiamos

### Java, solo por la regla 1

`BiomeAmbiance`, `BiomeClimate`, `BiomeWater`, `BlockEntityCache`, `Footsteps`, `LightningFlash`, `PackPlayer`, `PackWeather`, `RainExposure`, `RigidPartCache`,
`SnowPrints`, `WaterBody`, `WaterRipples`; y quien las llama: `EntityBlockEntities`, `EntityCollector`, `EntityManager`, `EntityUpload`, `EntityWeather`,
`RadianteRenderer`, `RadianteDebugEntries` y los mixins `ClientLevelBlockChange`, `GameRenderer`, `LevelExtractor`, `LevelRenderer` y `SectionDirtyState`.

### Java, con algo más

| Archivo | Qué más |
| --- | --- |
| `ChunkManager` | Los hilos que construyen eligen su jugador al empezar. Las construcciones pendientes se cuentan por rejilla. `markAllDirty` y `shutdownAll` son para todos |
| `CloudGeometry` | **Rehecho entero**: las nubes van en baldosas que se construyen una vez. `EntityWeather` y `EntityUpload` cambian por esto. **Si choca:** mirar qué ha cambiado él y pasarlo a mano |
| `LodTerrain`, `DistantHorizonsCompat` | El terreno lejano, uno por jugador. |
| `RendererProxy` | Tres órdenes nuevas al motor: `openView`, `selectView` y `closeView` |
| `PipelineCompile` | El hilo que construye el motor lo hace para el jugador que lo pidió. El aviso de que está listo solo sale si ha tardado |
| `FrameGeneration`, `PhotoMode` | Apagados con la pantalla dividida |
| `EntityManager`, `EntityUpload`, `BlockEntityCache`, `RigidPartCache`, `CloudGeometry` | `PendingLayer` lleva la dirección de sus dos nombres (`nameAddress`, `contentNameAddress`) en vez de buscarlos por texto en cada fotograma. **Si choca:** una capa nueva que se guarde entre fotogramas pasa la suya al crearse |
| `BlockEmissionControls` | Una línea: sin colores de luz puestos por nadie, no se busca el de cada cara. Se puede quitar sin romper nada |

### C++

| Archivo | Qué cambia | Si choca |
| --- | --- | --- |
| `renderer.*` | Guarda una `RenderView` por jugador en vez de un objeto de cada | Lo suyo nuevo va dentro de `RenderView` si es de la cámara, o al lado de `textures_` si es de todos |
| `render_framework.*` | Un `Framework` por jugador: `init(main, view)`, `closeView`, `slotBase`. Cada función que dibuja o construye empieza con `prism::view::Scope` | Toda función nueva que dibuje o construya necesita esa línea |
| `pipeline.*` | `buildAs` (copiar la descripción) y `closeView` | |
| `retire.*` | Los turnos de todos los jugadores en una lista, y `drain` respeta los que aún no se han enviado | Lo más delicado: leer «Rules» en VIEWS |
| `chunks.*` | `contentVersion`, `geometryVersion` y los cambios de luz eran globales. `bumpContentVersion` es ahora `slotChanged(id)` o `everySlotChanged()` | Todo sitio nuevo que cambie lo que dibuja una sección tiene que llamar a una de las dos: si no, la gráfica sigue viendo la vieja |
| `entities.*` | Las piezas de criatura van en `EntityBatch::rigid`, no copiadas como `Entity` | Lo que recorra `entities` tiene que recorrer también `rigid` |
| `world_prepare.*` | `refreshChunkCache` usa `section_list.hpp`. Las criaturas del fotograma anterior se buscan en una tabla | |
| `textures.*` | Cada textura se enlaza en el motor de todos | |
| `buffers.cpp`, `photo_mode.cpp`, `gpu_profiler.cpp` | Una o dos líneas, por lo anterior | |
| `jni_support.*`, `Options.cpp`, `Pipeline.cpp`, `RendererProxy.cpp` | `guardEveryView` en lugar de `guard` para lo que es de todos | Un ajuste nuevo que toque el motor necesita `guardEveryView` |
| `execution_script.cpp`, `runtime_resources.cpp`, `shader_pack.*` | Preguntan primero a las fórmulas ya compiladas | Se puede quitar entero sin romper nada: solo es velocidad |
| `render_framework.cpp`, `idle()` | Mira las vistas de todos antes de borrar | Que recorra `Renderer::frameworks()` |
| `tools/flux_frame.py`, `ray_tracing_frames.cpp`, `ray_tracing_internal.hpp` | Los pasos de Flux que no tienen nada que hacer se saltan | `configs.json` no se une a mano: se acepta lo suyo y se ejecuta `flux_frame.py` |
| `mc_depth.*`, `overlay/mc_depth.frag` | **Rehecho**: una pasada en vez de tres. El shader era `.comp` | Quedarse con lo nuestro, y pasar a mano lo que él cambie en la fórmula |
| `flux/smooth.comp` | Lo recién visto mezcla más lejos | Se puede quitar sin romper nada: vuelven las manchas |
| `settings.gradle` | Aquí solo se compila Fabric. GitHub compila los tres | Se acepta lo suyo y se vuelve a poner el `if` |
| `native/CMakeLists.txt`, `tools/CMakeLists.txt` | Compilar con Ninja, y la prueba nueva | |

`native/include` lo genera Gradle: si choca, se compila Java y se guarda lo que salga.

## Lo que se podría ofrecer al autor

Estos arreglos sirven también con un solo jugador. Si los aceptara, serían cosas que no habría que mantener:

- las fórmulas compiladas una sola vez (`d6e81b44`),
- las nubes en baldosas (`f40f37c4`): quita un tirón de 30 ms cada 12 bloques,
- las manchas al girar en habitaciones oscuras (`flux/smooth.comp`),
- los pasos de Flux sin nada que hacer (`flux_frame.py`),
- la profundidad en una pasada (`mc_depth.*`): un 7 % más de FPS a 4K con DLSS,
- la lista de terreno y las piezas de criatura (`section_list.hpp`, `entities.*`),
- compilar con Ninja (`0014a923`).

Y un fallo suyo que ha salido al pasar el verificador de Vulkan: `gpu/sbt.cpp` usa `VK_ACCESS_2_SHADER_BINDING_TABLE_READ_BIT_KHR` sin pedir
`VK_KHR_ray_tracing_maintenance1`. No lo hemos tocado.
