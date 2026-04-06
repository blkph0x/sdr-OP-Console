# Epic App Pass 8

This pass turns the previously separate intelligence, timing, weather, history, and analysis subsystems into a single native operations-planning flow.

## Added

- `sdr_platform_operations`
- `OperationsOrchestrator`
- persisted detection-to-history updates during orchestration
- geo-biased scan planning from scheduler output
- pass prediction injection into live scan planning
- low-confidence unknown-signal triage routing
- weather capture product assembly inside the operations pass
- `sdr_operations_orchestrator_test`

## Why this matters

The codebase now has a stronger path toward the intended layered model:

`Detection -> Classification -> Decoder Arbitration -> Scan/Geo/Pass Policy -> Audio/Weather/Analysis Outputs`

Instead of treating scheduling, weather prediction, routing, and unknown-signal analysis as unrelated services, the orchestrator now lets one cycle of platform logic produce:

- prioritized scan targets
- predicted satellite passes
- decode actions
- unknown-signal analysis when confidence is weak
- persisted activity observations
- weather image products ready for UI/archive work

## Current limitation

This is still a native-platform integration pass. It does not yet mean the Windows shell fully consumes the orchestrator, and it does not yet replace the need for a verified Visual Studio 2022 end-to-end build.
