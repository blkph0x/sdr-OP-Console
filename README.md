# SDR Platform Consolidated Repository

This is the consolidated working repository merged from the staged build passes in the project conversation.

## Open in Visual Studio
- Native/C++: open the repository root as a CMake project in **Visual Studio 2022**
- Windows shell: open `SdrPlatform.sln`

## Target runtime
- Windows shell targets **.NET 8**

## Important notes
- This is the unified working tree to continue development from.
- It includes core RF engine modules, bridges, decoding/trunking scaffolding, and the audio subsystem.
- Some later modules are present as partial implementations or stubs pending Windows/hardware validation.

See:
- `docs/CONSOLIDATION_NOTES.md`
- `docs/REQUIREMENT_COVERAGE.md`
- `docs/BUILD_VISUAL_STUDIO.md`
- `docs/WINDOWS_AUDIO_BRINGUP.md`
