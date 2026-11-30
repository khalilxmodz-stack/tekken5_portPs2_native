# Project progress

**Current estimate: 31% — engineering coverage, not game compatibility.**

This is a transparent weighted scorecard. Each area contributes 10 percentage points to the total. A score reflects implemented and regression-tested behavior, not the number of files or lines of code.

| Area | Score | Evidence / remaining gap |
|---|---:|---|
| EE / R5900 | 6/10 | Integer subset and corrected MMI group/subopcode decoding for PADDW/PSUBW (MMI0), PAND/PXOR (MMI2), POR/PNOR (MMI3); broader MMI, COP/VU and precise exceptions absent |
| IOP / R3000A | 4/10 | Integer subset, loads/stores, selected COP0, arithmetic overflow exceptions; timers, interrupt controller, kernel and broad instruction coverage absent |
| Memory map | 5/10 | EE/IOP RAM, aliases and scratchpad window; hardware register map and timing incomplete |
| ELF / IRX loading | 4/10 | ELF segments, BSS, selected relocations and IRX sections/symbols; full boot/module ABI and ISO integration absent |
| DMA | 5/10 | Normal mode and bounded tag walker connected to GIF and SIF channel endpoints; SPR, arbitration and timing absent |
| SIF | 3/10 | Bidirectional SIF0/SIF1 chain endpoints using bounded 16-byte software descriptors; hardware packet framing, RPC, IOP-side DMA and interrupts absent |
| GS / GIF | 3/10 | GIF parsing, PSMCT32 triangles, nearest PSMCT32 textures, PSMZ32 depth and PSMCT32 host-to-local transfer; broader formats and readback absent |
| Game boot/runtime | 1/10 | ISO9660 SYSTEM.CNF BOOT2 lookup is wired to ELF loading; BIOS/kernel/runtime and title boot remain absent |
| Android integration | 2/10 | ARMv7 APK shell and folder selection; no end-to-end game execution |
| Regression / CI | 4/10 | Host tests and APK build/verification workflow; hardware conformance and broad instruction/device suites absent |

**Total: 31 / 100.**

## Recently added

- Connected ISO9660 SYSTEM.CNF `BOOT2` lookup to executable file loading through `Ps2System::boot_iso`; it mounts the disc image, extracts BOOT2 path, reads the executable and invokes the ELF loader. BIOS/kernel/IOP boot services remain unimplemented, so this is a loader path, not full PS2 boot.

- Corrected MMI decoding to PCSX2-style opcode groups (MMI0/MMI2/MMI3 with sa subopcode); tests now use actual group/subopcode fields rather than treating funct values as individual operations. This is a reference-informed correction, not a compatibility claim.
- Initial standalone 128-bit MMI lane primitives (`PADDW`, `PSUBW`, `PAND`, `POR`, `PXOR`, `PNOR`) with a host regression test wired into the Android workflow. These initial operations are now decoded/executed through the EE interpreter with upper 64-bit lane state and regression coverage; broader MMI coverage remains.

- Added an ISO9660 reader with PVD mounting, root/directory traversal, case-insensitive lookup, ISO version-suffix handling and bounded file extent reads; added a synthetic image regression test and CI compile/run step (CI result pending).

- EE DMA channel 2 CHCR chain mode now walks the existing REFE/CNT/NEXT/REF/REFS/CALL/RET/END tag flow, gathers payload segments with a 64 MiB safety ceiling, and submits the complete stream to the GS GIF parser.
- Added a regression case for a REFE GIF chain ending at the GS rasterizer.
- Added optional PSMZ32 depth compare/write in the triangle rasterizer and a VRAM regression assertion.
- Added nearest PSMCT32 texture sampling and a texture regression test.
- Added BITBLTBUF/TRXPOS/TRXREG/TRXDIR PSMCT32 host-to-local rectangle transfer and a VRAM regression test.
- Added SIF0/SIF1 chain endpoints with explicit bounded descriptors and tests in both transfer directions.
- Expanded EE MOVZ/MOVN/SYNC and IOP signed arithmetic overflow exception handling with regression tests.
- Normal-mode GIF DMA and the existing SIF packet trigger remain available.

## Next completion gates

1. Replace the current software SIF chain descriptor bridge with hardware-compatible packet framing, RPC, IOP-side DMA and interrupt synchronization.
2. Extend GS texture formats/CLUTs, perspective interpolation, blending, depth formats and local-to-host VRAM readback.
3. Expand EE/IOP architectural state and instruction coverage, precise exception/interrupt handling, timers and kernel-facing devices.
4. Add BIOS/kernel services, IOP initialization/module boot sequence and a repeatable title boot test.
5. Validate on hardware/emulator reference traces; only then revise compatibility claims.

A successful host test or APK build proves only that the tested code compiles and passes those tests. It does not prove PS2 hardware accuracy or game playability.
