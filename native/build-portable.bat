@echo off
setlocal
rem Builds the native renderer as build-windows.bat does, with tools that are not installed in Windows: Microsoft's compiler,
rem the Vulkan SDK, CMake, Ninja and Python, each in a folder of its own under RADIANTE_TOOLS (C:\rtb unless it is set).
rem Nothing is left running and nothing is written outside; deleting that folder removes them. How to fill it:
rem docs\couch\COMPILAR.md. JAVA_HOME has to be a JDK 25, for its JNI headers. With "test" it runs the tests as well, and with
rem "release" it compiles the shaders too, so that the first start of the game does not have to.
if "%RADIANTE_TOOLS%"=="" set RADIANTE_TOOLS=C:\rtb
if "%RADIANTE_BUILD_DIR%"=="" set RADIANTE_BUILD_DIR=%RADIANTE_TOOLS%\radiante
if not exist "%RADIANTE_TOOLS%\msvc\setup_x64.bat" (
    echo There is no compiler in %RADIANTE_TOOLS%: see docs\couch\COMPILAR.md.
    exit /b 1
)
call "%RADIANTE_TOOLS%\msvc\setup_x64.bat"
set VULKAN_SDK=%RADIANTE_TOOLS%\VulkanSDK
set PATH=%RADIANTE_TOOLS%\cmake\bin;%RADIANTE_TOOLS%\ninja;%RADIANTE_TOOLS%\python;%VULKAN_SDK%\Bin;%PATH%
set SRC=%~dp0
set BUNDLE=OFF
if "%1"=="release" set BUNDLE=ON
cmake -S "%SRC%." -B "%RADIANTE_BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DPRISM_ENABLE_NRD=ON -DUSE_AMD=ON -DPRISM_SPIRV_BUNDLE=%BUNDLE% -DCMAKE_POLICY_VERSION_MINIMUM=3.5 || exit /b 1
cmake --build "%RADIANTE_BUILD_DIR%" || exit /b 1
cmake --install "%RADIANTE_BUILD_DIR%" || exit /b 1
if not "%1"=="test" exit /b 0
cmake --build "%RADIANTE_BUILD_DIR%" --target native_tests || exit /b 1
ctest --test-dir "%RADIANTE_BUILD_DIR%" --output-on-failure
