# Tekken 5 Native Port Research (Android ARMv7)

Experimental PS2/Emotion Engine research project. The repository contains no proprietary game code, firmware, disc images, encryption keys, or game assets.

## Current engineering milestone: EE execution core (0.3)

Implemented in the public source tree:

- Android ARMv7 application shell and Storage Access Framework folder selection.
- Native JNI bridge and top-level file inventory.
- R5900/Emotion Engine instruction mnemonic identification (partial).
- A testable EE interpreter subset with 64-bit GPR low-lane state, HI/LO storage, integer arithmetic/logical operations, signed and unsigned comparisons, shifts, branches/jumps, and a subset of byte/halfword/word/doubleword memory operations.
- One-instruction branch/jump delay-slot handling.
- Explicit little-endian RAM access with alignment and bounds checks.
- Host-side regression tests, executed by CI before the Android build.
- Android ARMv7 debug APK build and artifact verification in GitHub Actions.

## What this does NOT do yet

This is **not a working Tekken 5 port**, emulator, recompilation pipeline, or game launcher. It does not load or execute commercial PS2 binaries. The current CPU core is only a small interpreter subset: it does not implement the EE's full 128-bit GPR/vector behavior, COP0/COP1/COP2, VU0/VU1, DMA, GIF, GS, IPU, SIF, IOP, BIOS/kernel services, ELF/IRX loading, or the full exception/interrupt model. The mnemonic decoder is also incomplete.

The Android app currently inventories folder entries; it does not parse an ISO or launch a game.

## Roadmap toward the 50% engineering milestone

1. Complete and validate a broader R5900 instruction set, including exception behavior and architectural edge cases.
2. Add a memory map and checked bus/device interfaces rather than treating all addresses as one flat test buffer.
3. Add PS2 ELF/IRX metadata parsing and a homebrew-only test loader.
4. Implement the minimum EE system-control, interrupt, DMA, and SIF foundations.
5. Add an IOP subsystem and a minimal Graphics Synthesizer command path.
6. Add deterministic system-level tests and a native test harness before connecting any authorized game content.

The 50% target means these core platform subsystems and their tests are integrated; it does not mean Tekken 5 is already playable. Progress must be measured against that roadmap, not inferred from APK build success.

## Build and tests

GitHub Actions compiles and runs the host EE interpreter regression tests, then builds the Android ARMv7 debug APK. The APK is a research shell, not a playable game.
