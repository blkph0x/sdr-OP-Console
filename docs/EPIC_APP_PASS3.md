# Epic App Pass 3

This pass adds real native-code building blocks for the platform intelligence layer described in the product vision:

- signal candidate modeling
- heuristic signal classification
- decoder registry and ranking
- arbitration and lock/hold policy
- time-aware and pass-aware scan scheduling

## New native libraries

- `sdr_platform_intelligence`
- `sdr_platform_timing`

## New tests

- `sdr_signal_classifier_test`
- `sdr_decoder_arbitration_test`
- `sdr_smart_scan_scheduler_test`

## Scope of this pass

This is an architecture and tested-native-logic pass. It does **not** claim that the WPF/Visual Studio 2022 shell has been fully verified from this environment.

## Design intent

The system is moving toward this runtime flow:

`RF input -> detection -> candidate signal -> classification -> decoder arbitration -> decode output -> render/audio/storage`

The scheduler work also begins the path toward:

- transmission windows
- revisit logic
- predicted satellite/event passes
- historical activity boosts
- wait-for-carrier workflows
