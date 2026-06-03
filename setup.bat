@echo off
setlocal

echo ============================================
echo  physiks - 3D Physics Engine Setup
echo ============================================

:: Check for vcpkg
if not defined VCPKG_ROOT (
    echo ERROR: VCPKG_ROOT environment variable not set.
    echo Please install vcpkg and set VCPKG_ROOT:
    echo   git clone https://github.com/microsoft/vcpkg
    echo   cd vcpkg && bootstrap-vcpkg.bat
    echo   setx VCPKG_ROOT %%CD%%
    pause
    exit /b 1
)

echo [1/3] Installing dependencies via vcpkg...
"%VCPKG_ROOT%\vcpkg.exe" install --triplet x64-windows
if errorlevel 1 (
    echo ERROR: vcpkg install failed
    pause
    exit /b 1
)

echo [2/3] Configuring CMake...
if not exist build mkdir build
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_TOOLCHAIN_FILE="%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake" ^
    -DVCPKG_TARGET_TRIPLET=x64-windows
if errorlevel 1 (
    echo ERROR: CMake configure failed
    pause
    exit /b 1
)

echo [3/3] Building...
cmake --build build --config Release --parallel
if errorlevel 1 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo.
echo ============================================
echo  Build successful!
echo  Run: build\Release\physiks.exe
echo ============================================
pause
