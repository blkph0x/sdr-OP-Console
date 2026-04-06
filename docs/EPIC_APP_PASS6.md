# Epic App Pass 6

This pass hardens the platform toward a more scientific workflow for unknown-signal triage and time-aware scheduling.

## Added subsystems

- `UnknownSignalWorkbench`
  - Shannon entropy estimation
  - transition-density analysis
  - simple framing-width hypotheses
  - repeated sync-word search via sliding windows
- `HistoricalActivityModel`
  - exponentially decayed activity weighting by time-of-day
  - occupancy and revisit scoring suitable for scheduler boosts
- `TransmissionHistoryStore`
  - SQLite-backed persistence for observed activity
  - rebuildable historical profiles from recorded observations

## Why this matters

These services move the app away from purely static heuristics and toward measurable, repeatable signal-analysis methods:

- information-theoretic triage for unknown traffic
- repeatable time-of-day activity modeling
- persistent evidence for revisit scoring and expected windows

## Near-term follow-up

- feed observed runtime detections into `TransmissionHistoryStore`
- show unknown-signal notes and sync candidates in the Windows analysis workspace
- use persisted historical profiles to bias scan plans automatically
