# Build in Visual Studio 2022

## Native CMake build
1. Open the repo root folder in Visual Studio 2022.
2. Visual Studio will detect `CMakeLists.txt` and `CMakePresets.json`.
3. Select either:
   - `vs2022-x64-debug`
   - `vs2022-x64-release`
4. Make sure the following workloads are installed:
   - Desktop development with C++
   - .NET desktop development
   - Windows 10/11 SDK
5. Provide SQLite for CMake. The simplest path on Windows is vcpkg plus a toolchain file so `find_package(SQLite3 REQUIRED)` resolves cleanly.
6. Build the CMake targets:
   - `sdr_audio_devices`
   - `sdr_audio_playback`
   - `sdr_audio_capture`
   - `sdr_audio_bridge`
   - `sdr_session_bridge`
   - `sdr_detector_bridge`
   - `sdr_analytics_bridge`
   - `audio_runtime_smoke`

## WPF shell project
- Project: `ui/windows-shell/Sdr.WindowsShell.csproj`
- This is a runnable WPF shell app targeting `net8.0-windows`.
- Build it from the solution `SdrPlatform.sln` after the native bridge DLLs are built.

## Runtime note
The shell expects these native DLLs beside the WPF executable at runtime:
- `sdr_audio_bridge.dll`
- `sdr_session_bridge.dll`
- `sdr_detector_bridge.dll`
- `sdr_analytics_bridge.dll`
- `sdr_trunking_bridge.dll` when trunking views are enabled

## Notes
- The WASAPI code paths are Windows-only.
- Validate runtime behavior on Windows before treating this as production-ready.


## Windows shell native bridge build

`Sdr.WindowsShell.csproj` now invokes CMake automatically before the managed build. A normal Visual Studio build of the WPF project should:

1. configure the native tree with the `vs2022-x64-debug` or `vs2022-x64-release` preset,
2. build the `sdr_session_bridge` target, and
3. copy `sdr_session_bridge.dll` into the WPF output folder.

This requires the Visual Studio C++ workload and `cmake` on PATH.
