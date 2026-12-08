# BLANTO Clip

Simple, clean soft clipper. Three knobs:
- Drive (0 to 24 dB): pushes the signal into the clipper
- Ceiling (-12 to 0 dB): the level nothing can pass
- Mix (0 to 100 %): parallel blend with the dry signal

Clean below the knee, smooth round-off above it, 4x oversampled.

## Get the .vst3 (no coding)
1. Make a free GitHub account, create a new repository, upload this whole folder (keep the .github folder).
2. Open the "Actions" tab and wait for "Build VST3" to go green (about 10 min).
3. Open the run, download the artifact for your system (Windows or macOS).
4. Unzip it: you get "BLANTO Clip.vst3".

## Install
- Windows: copy "BLANTO Clip.vst3" to C:\Program Files\Common Files\VST3\
- macOS: copy it to /Library/Audio/Plug-Ins/VST3/
- FL Studio: Options > Manage plugins > Find installed plugins (turn on Verify plugins), then find it under Installed > Effects.

## Build locally instead (Windows)
Install Visual Studio (Desktop C++), CMake and Git, then double-click build_windows.bat.

## Rename
Change PRODUCT_NAME / COMPANY_NAME in CMakeLists.txt.
