# Epic App Pass 5

This pass joins multiple planned phases into one larger platform step:

- detector-to-candidate signal integration scaffolding
- geo-aware scheduling support
- satellite pass prediction primitives
- transmission window database
- weather image assembly pipeline
- universal voice routing plan service

## Scientific/engineering approach

The new timing services use conservative, explainable models rather than opaque heuristics:

- daylight estimation is based on solar declination and latitude geometry
- pass prediction is modeled as a repeatable orbital-operations approximation
- audio routing is deterministic and policy-driven
- weather products are assembled line-by-line with reproducible contrast normalization

These models are intentionally lightweight so the platform remains testable and portable while
Windows and WPF integration is still being stabilized.

## Architectural direction

The new `IntelligentSignalPipeline` is the bridge from detector output to:

1. signal classification
2. decoder arbitration
3. lock/hold policy
4. voice routing

This is the start of the layered workflow the product spec calls for.
