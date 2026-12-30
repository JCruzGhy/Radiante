# Compilar el motor en este PC

El motor es la parte en C++ (`native/`). Se compila **sin instalar nada en Windows**: todas las herramientas están en `C:\rtb`. No dejan nada en marcha, no
tocan el registro ni el menú de inicio, y **para quitarlas se borra esa carpeta**.

La primera vez tarda un minuto y medio. Después, solo lo que haya cambiado: unos segundos.

## Cada vez que cambie algo de `native/`

En la carpeta de Radiante, con Git Bash:

```bash
export JAVA_HOME="$(ls -d ~/.jdks/jdk-25* | head -1)"
./gradlew.bat --no-daemon :common:compileJava       # solo si ha cambiado un método `native` de Java: rehace native/include
cmd //c 'native\build-portable.bat'                 # deja el motor en common/src/main/resources/radiante-native. Con `test` detrás, pasa sus pruebas
./gradlew.bat --no-daemon :fabric:build             # el jar, en fabric/build/libs
```

Con `--no-daemon`, Gradle no deja un proceso esperando tres horas. Sus bibliotecas van a `~/.gradle`, y Java está en `~/.jdks`: es lo único fuera de `C:\rtb` y de
esta carpeta.

Solo se compila Fabric. Para probar también NeoForge y Forge: `CI=1 ./gradlew.bat --no-daemon build`. La primera vez descarga unos 800 MB.

Lo mismo hace falta al cambiar de rama: el motor compilado no está en git.

`build-portable.bat` hace lo mismo que el `build-windows.bat` de Radiante, con Ninja en lugar de Visual Studio. Otra carpeta: `RADIANTE_TOOLS`.

## Qué hay en `C:\rtb`

| Carpeta | Qué es | Tamaño |
| --- | --- | --- |
| `msvc` | El compilador de Microsoft (14.52.37025) y el SDK de Windows (28000) | 1,3 GB |
| `VulkanSDK` | El SDK de Vulkan 1.4.341.1 | 2,2 GB |
| `cmake`, `ninja`, `python` | 4.5.2, 1.13.2 y 3.13.17, en sus versiones portátiles | 185 MB |
| `radiante` | Lo que se va compilando. Se puede borrar: se rehace | 325 MB |
| `published` | El motor de Radiante 1.4.0 tal como lo publica su autor, para comparar | 32 MB |

Aparte, en `native/extern/DLSS/lib`, las bibliotecas de DLSS de NVIDIA (v310.9.16). Git las ignora.

## Cómo se llena, si hay que repetirlo

1. Descargar y descomprimir cada uno en su carpeta: [CMake](https://github.com/Kitware/CMake/releases/download/v4.5.2/cmake-4.5.2-windows-x86_64.zip),
   [Ninja](https://github.com/ninja-build/ninja/releases) y
   [Python, versión *embeddable*](https://www.python.org/ftp/python/3.13.17/python-3.13.17-embed-amd64.zip).
2. El compilador, con [portable-msvc.py](https://gist.github.com/mmozeiko/7f3162ec2988e81e56d5c4e22cde9977). Lo baja de Microsoft y acepta su licencia:
   `python\python.exe -I portable-msvc.py --vs 2026 --accept-license`, desde `C:\rtb`.
3. El [SDK de Vulkan](https://sdk.lunarg.com/sdk/download/1.4.341.1/windows/vulkansdk-windows-X64-1.4.341.1.exe), solo copiado:
   `vulkan-sdk.exe --root C:\rtb\VulkanSDK --accept-licenses --default-answer --confirm-command install copy_only=1`.
4. Las bibliotecas de DLSS: la carpeta `lib/Windows_x86_64` de <https://github.com/NVIDIA/DLSS>, en la versión que pide `native/setup-windows.ps1`.

## Qué se cambió para que compile

Solo `native/CMakeLists.txt`: FidelityFX deja puesta una opción de Visual Studio que Ninja no admite, y ahora se quita. Con Visual Studio no cambia nada.

## Comprobado

El motor sin cambios, compilado aquí, contra el publicado: el mismo ruido, con uno y con dos jugadores, y casi los mismos FPS.

| 1440p, RTX 5080 | Publicado | Compilado aquí |
| --- | --- | --- |
| Flux, un jugador | 195 | 187 y 191 |
| Flux, dos jugadores | 101 | 105 |
| PT con DLSS, un jugador | 96 | 90 |
| PT con DLSS, dos jugadores | 41 | 40 |

Con un jugador salían entre un 2 y un 6 % menos, en una sola partida de cada uno. Repetido después, con el motor de aquí y solo las vistas añadidas, un jugador dio 203: la diferencia era del azar.

## El verificador de Vulkan

El SDK trae uno que avisa de lo que se le pide mal a la gráfica, aunque en esta no se note. El juego va lento con él. Antes de lanzar una partida:

```bash
export VK_LAYER_PATH='C:\rtb\VulkanSDK\Bin' VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation VK_LAYER_SETTINGS_PATH='C:\rtb\validation'
```

Lo que encuentre queda en `C:\rtb\validation\log.txt`. En esa carpeta está también su configuración, que calla un aviso de Minecraft al presentar dos veces el mismo
fotograma: sin eso, el juego se cierra al crear un mundo.

## Para jugar, no solo para probar

Con `release` en lugar de `test`, el motor lleva además los shaders ya compilados, como el que publica el autor. Así la primera vez que se abre el juego no hay que
esperarlos. Tarda unos 40 segundos.
