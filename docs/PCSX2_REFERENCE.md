# PCSX2 reference notes

The user supplied a PCSX2 source archive (GPL-3.0+) for architecture and behavior study. This project uses it as a reference, not as a source-copy target. Any code reuse from PCSX2 would require careful GPL compatibility review and attribution/license handling.

## Files reviewed in the archive

- `pcsx2/MMI.cpp`: interpreter implementations of EE packed operations and MMI extension behavior.
- `pcsx2/R5900OpcodeTables.cpp`: MMI opcode dispatch structure and sub-group tables.
- `pcsx2/R5900.cpp` / `R5900OpcodeImpl.cpp`: EE interpreter architecture.
- `pcsx2/Dmac.cpp`: DMA controller reference.
- `pcsx2/Sif.cpp`, `Sif0.cpp`, `Sif1.cpp`: SIF implementation reference.
- `pcsx2/GS/`: GS rendering and transfer reference.

## MMI dispatch observation

MMI instructions are not identified solely by the six-bit funct field. The opcode 0x1c dispatches MMI groups using funct values including MMI0 (0x08), MMI2 (0x09), MMI1 (0x28), and MMI3 (0x29); operation selection within a group uses the sa field (bits 10:6). This informed a decoder correction and test encoding update for the currently supported operations.

This note records reference-derived observations only. It does not claim PCSX2 trace-level conformance or successful game boot.
