# Project progress

**Current estimate: 31% — engineering coverage, not game compatibility.**

This is a transparent weighted scorecard. Each area contributes 10 percentage points to the total. A score reflects implemented and regression-tested behavior, not the number of files or lines of code.

| Area | Score | Evidence / remaining gap |
|---|---:|---|
| EE / R5900 | 4/10 | Useful integer/interpreter subset and delay slots; full 128-bit GPR/MMI, COP units, VU, precise exceptions and interrupts absent |
| IOP / R3000A | 3/10 | Integer subset, loads/stores, selected COP0 and exceptions; timers, interrupt controller, kernel and broader instruction coverage absent |
| Memory map | 5/10 | EE/IOP RAM, aliases and scratchpad window; hardware register map and timing incomplete |
| ELF / IRX loading | 4/10 | ELF segments, BSS, selected relocations and IRX sections/symbols; full boot/module ABI and ISO loader absent |
| DMA | 4/10 | Normal mode, bounded tag walker, GIF channel 2 chain endpoint; other device chain endpoints, SPR, arbitration and timing absent |
| SIF | 2/10 | Bounded packet FIFO and basic memory transfer; bidirectional SIF0/SIF1, RPC, IOP endpoint and chain mode absent |
| GS / GIF | 3/10 | GIF parsing, PSMCT32 triangles and basic PSMZ32 depth compare/write; texture/CLUT sampling and full VRAM transfer engine absent |
| Game boot/runtime | 0/10 | No ISO9660 boot flow or PS2 kernel/runtime; Tekken 5 does not boot |
| Android integration | 2/10 | ARMv7 APK shell and folder selection; no end-to-end game execution |
| Regression / CI | 4/10 | Host tests and APK build/verification workflow; hardware conformance and broad instruction/device suites absent |

**Total: 30 / 100.**

## Recently added

- EE DMA channel 2 CHCR chain mode now walks the existing REFE/CNT/NEXT/REF/REFS/CALL/RET/END tag flow, gathers payload segments with a 64 MiB safety ceiling, and submits the complete stream to the GS GIF parser.
- Added a regression case for a REFE GIF chain ending at the GS rasterizer.
- Added optional PSMZ32 depth compare/write in the triangle rasterizer and a VRAM regression assertion.
- Normal-mode GIF DMA and the existing SIF packet trigger remain available.

## Next completion gates

1. Add SIF chain endpoint semantics and bidirectional EE/IOP SIF0/SIF1 protocol/RPC handling.
2. Add GS depth test/Z-buffer, texture and CLUT sampling, then correct BITBLTBUF/TRXPOS/TRXREG/TRXDIR transfers and PSM layouts.
3. Expand EE/IOP instruction coverage, architectural state, precise exceptions, interrupts and timers with isolated tests.
4. Add ISO9660 loading, boot ROM/kernel services and a repeatable title boot test.
5. Validate on hardware/emulator reference traces; only then revise compatibility claims.

A successful host test or APK build proves only that the tested code compiles and passes those tests. It does not prove PS2 hardware accuracy or game playability.
