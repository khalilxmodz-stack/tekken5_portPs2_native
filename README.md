# Tekken 5 Native Port Research (Android ARMv7)

Experimental PS2 hardware/runtime research project. The repository contains no proprietary game code, firmware, disc images, encryption keys, or game assets.

## Current engineering milestone

Implemented components include:

- Android ARMv7 application shell and Storage Access Framework folder selection.
- Native JNI bridge and top-level file inventory.
- EE/R5900 interpreter subset with integer arithmetic/logical operations, comparisons, shifts, branches/jumps, delay slots, HI/LO multiply/divide, and selected memory operations.
- PS2 memory windows for EE RAM, IOP RAM and scratchpad, with EE cached/uncached KSEG aliases.
- ELF32 little-endian MIPS executable loading with segment validation and BSS zero-fill.
- IRX/ET_REL section loading, NOBITS zero-fill, symbol/string table parsing, startup symbol discovery, optional import resolver, and supported MIPS REL relocations (R_MIPS_16, R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, R_MIPS_GPREL32 and R_MIPS_PC16).
- IOP/R3000 interpreter subset with integer ALU, shifts, branches/jumps and delay slots, byte/halfword/word loads and stores, HI/LO multiply/divide, basic COP0 access, RFE, syscall/break/reserved-instruction exception entry, and KSEG translation.
- DMA normal transfers and chain-tag execution for REFE, CNT, NEXT, REF, REFS, CALL, RET and END, including bounded chain traversal and CALL/RET stack validation. Scratchpad DMA and cycle-accurate arbitration are not yet implemented.
- SIF bounded packet queue, checked memory transfers, and one-packet processing integrated into the system.
- GS GIF PACKED/REGLIST/IMAGE parsing, A+D register addressing, register state, basic vertex capture, and 4 MiB VRAM storage.
- A system-level path to submit GIF streams from emulated memory to the GS parser.
- Host-side regression tests executed by CI before the Android ARMv7 debug APK build.

## Important limitations

This is **not a working Tekken 5 port**, a complete PS2 emulator, or a static recompilation pipeline. The Android app currently inventories selected folder entries; it does not yet parse an ISO and boot a game.

The EE remains a partial R5900 model: full 128-bit GPR/MMI semantics, complete instruction coverage, COP0/COP1/COP2, TLB and precise exception/interrupt behavior, VU0/VU1 execution, timers, and EE kernel/device services remain outstanding.

The IOP remains a partial R3000A model: full instruction and exception behavior, interrupts/timers, DMA arbitration, SIF RPC, module import/export ABI, and IOP kernel services remain outstanding.

The ELF/IRX path is not a complete PS2 runtime loader. Dynamic linking, complete relocation/ABI coverage, overlays, ISO9660 extraction, and full module lifecycle services remain outstanding.

DMA/SIF/GS are functional foundations with deterministic tests, not cycle-accurate hardware implementations. The GS currently does not rasterize a complete frame, implement the full register set, or emulate the full GIF/DMA timing model.

A successful APK build validates compilation and packaging only; it does not prove that a PS2 game boots or runs.

## Next engineering gates

1. Extend EE/IOP instruction coverage, architectural state, exceptions and interrupts.
2. Add EE/IOP DMA register semantics, channel-specific transfer modes, arbitration and interrupt signaling.
3. Expand SIF into SIF0/SIF1 DMA channels, RPC queues and module service integration.
4. Expand GS register/state coverage, GIF transfer modes, local-memory addressing and primitive rasterization.
5. Add PS2 boot/runtime services and authorized game-content integration.
6. Run deterministic host regression tests and Android APK verification after each milestone.

The 50% target is an engineering milestone, not a playability claim.

## Build and tests

GitHub Actions is intended to run host regression tests before building and verifying the Android ARMv7 debug APK.
