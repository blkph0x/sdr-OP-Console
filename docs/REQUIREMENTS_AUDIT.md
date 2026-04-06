# SDR Platform Requirements Audit

This audit compares the current repository shape against the platform requirements described in the pasted product vision.

## Largely present in code now

### Intelligent signal pipeline
- candidate signal modeling
- signal classification
- decoder registry and arbitration
- lock/hold policy
- detector-to-intelligence integration path
- external decoder bridge scaffolding

### Smart scheduling
- timed targets
- scan windows
- predicted pass boosts
- historical activity scoring
- transmission window persistence logic
- geo/daylight biasing

### Weather and satellite foundations
- receiver location model
- daylight estimation
- approximate satellite pass prediction
- weather image line assembly
- contrast normalization and product annotation

### Audio routing foundations
- sink inventory
- per-source route planning
- recording sink support
- control-channel muting and gain normalization

### Unknown-signal analysis foundations
- entropy estimation
- transition density
- sync-word candidate search
- framing-width hypotheses

### Persistence foundations
- SQLite-backed transmission history
- profile reconstruction from stored observations

## Present but still skeletal

### Decoder expansion framework
The architecture is there, but the actual family coverage is still thin. Current default coverage is mostly:
- analog voice
- weather APT
- generic FSK
- generic PSK
- control-channel FSK

Still needed:
- CW assist / tone estimation
- SSTV and weather-fax-specific handling
- APRS / AX.25 / packet families
- ADS-B / AIS / ACARS
- pager families where lawful
- better trunking and digital voice/control modeling
- engineering analyzers for unknown FSK/PSK/OFDM

### Weather subsystem
The current weather pipeline is useful scaffolding, but still lacks:
- rigorous TLE/ephemeris-based prediction
- map overlays
- georeferencing
- pass archive browser
- false-color and enhancement presets
- live pass UI workflow

### Audio subsystem
The audio router exists, but still needs:
- simultaneous independent channel monitoring policies
- per-decoder AGC/de-emphasis chains beyond metadata planning
- alert-vs-decoded-audio separation in the Windows shell
- actual runtime audio bus objects instead of route planning alone

### Unknown-signal workbench
Good first scientific pass, still missing:
- constellation views
- eye-diagram support
- spectral occupancy classification
- symbol-clock estimation tools
- framing/sync hypothesis visualization in UI

## Major gaps still open

### Windows/VS2022 verification
This remains the biggest practical gap.

Still needed:
- full Visual Studio 2022 compile pass
- WPF/XAML validation
- native-DLL deployment into app output
- Windows dependency documentation and locking

### First-class UI integration
The Windows shell still needs deeper integration for:
- operations orchestrator outputs
- weather pass timeline and image gallery
- audio routing matrix
- unknown-signal lab views
- scheduler timeline and watchlist editing
- decoder confidence and arbitration history

### Runtime integration depth
The platform now has strong native service layers, but still needs tighter runtime connections:
- live detector outputs feeding `OperationsOrchestrator`
- live observations continuously written to transmission history
- scheduler consuming persisted profiles automatically in session runtime
- decoders launched from arbitration decisions instead of only planning them

### Trunking and public-safety architecture
There are traces of this direction in the repo, but it is not yet first-class against the stated vision.

Still needed:
- control-channel manager
- voice channel follower
- talkgroup/radio logging
- aliasing and call timeline
- recording by talkgroup
- site/system views
- avoid/hold/priorities in UI

### Scientific fidelity improvements
The current code is reasonable engineering scaffolding, but the “best scientific methods” standard will require:
- stronger measured feature extraction for classifiers
- better confidence calibration
- richer uncertainty propagation between classifier and arbitrator
- more realistic pass modeling with orbital data
- measured decoder scoring from observed lock success/failure
- benchmark datasets and regression corpora

## Recommended next implementation order

1. **Windows build and shell integration pass**
   - verify VS2022 build
   - surface orchestrator outputs in WPF
   - wire native DLL deployment

2. **Runtime-to-operations wiring**
   - feed live detector/session data into orchestrator
   - persist detections continuously
   - let runtime scheduling consume history automatically

3. **Decoder family expansion**
   - packet / APRS / AX.25
   - ADS-B / AIS / ACARS
   - SSTV / weather fax
   - better trunking and control-channel handling

4. **Weather and geo accuracy upgrade**
   - TLE-backed pass prediction
   - image overlays and archive browser
   - UI workflow for pass capture and review

5. **Unknown-signal lab expansion**
   - constellation / eye views
   - sync/framing visualization
   - notebook-style protocol triage

## Bottom line

The repository is no longer just a collection of SDR parts. It now has real foundations for an intelligent SDR platform.

The biggest unfinished work is not the existence of the service layer anymore. It is:
- making the Windows app consume it cleanly,
- deepening decoder/runtime integration,
- and expanding real decoder coverage to match the full product vision.
