# Windows Audio Bring-Up

## Included
- Real `IMMDeviceEnumerator` enumeration path
- Real `IAudioClient` / `IAudioRenderClient` playback session path
- Playback thread with event-driven buffering
- Native bridge for device list + playback lifecycle
- UI interop/repository/viewmodel skeleton

## Validate on Windows
1. Build native audio targets in Visual Studio 2022
2. List output devices through `sdr_audio_list_output_devices`
3. Create playback on default endpoint
4. Start playback and push PCM from replay/demod path
5. Verify underrun/overrun counters
6. Switch to VB-Cable output and verify routing
7. Validate device removal / restart behavior

## Remaining follow-ups
- deeper capture validation
- exclusive-mode option
- persisted workspace audio preferences
- UI live meters and error toast surfaces
