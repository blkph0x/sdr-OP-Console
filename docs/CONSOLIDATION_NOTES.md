# Consolidation Notes

This repository was consolidated from multiple implementation passes produced during the design/build conversation.

## Base repository
- `sdr-platform-vs-ready.zip`

## Overlay passes merged
- TX / identification / decoder skeletons and runtime
- replay/live integration
- live session decoder artifacts
- trunking skeleton, runtime, interop, and shell wiring
- concrete SSTV / Weather APT / APRS decoders
- audio subsystem with WASAPI-oriented runtime and WPF selector wiring

## Important caveats
- This repo is **best-effort consolidated source**.
- It has not been fully rebuilt as one monolithic tree in this Linux environment.
- The Windows shell targets **.NET 8**.
- Audio/WASAPI code needs Windows validation in Visual Studio.
- Some modules are still partial or stubbed by design.
