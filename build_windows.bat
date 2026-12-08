@echo off
REM Needs: Visual Studio (Desktop C++), CMake, Git
cmake -B build -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
echo.
echo Done. Your plugin is in:
echo build\BlantoClip_artefacts\Release\VST3\
pause
