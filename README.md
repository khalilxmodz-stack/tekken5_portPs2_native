# Tekken 5 Native Port Research (Android ARMv7)

Experimental PS2 hardware/runtime research project. This repository does not include proprietary game code, firmware, disc images, encryption keys, or game assets.

## Implemented engineering foundations

### CPU execution

- EE/R5900 interpreter subset: 64-bit integer arithmetic, logical operations, comparisons, shifts, branches/jumps and delay slots, HI/LO multiply/divide, selected loads/stores, KSEG0/KSEG1 aliases, and LWL/LWR/SWL/SWR.
- EE 64-bit shift variants DSLL32, DSRL32 and DSRA32.
- IOP/R3000 interpreter subset: integer ALU, shifts, branches/jumps and delay slots, byte/halfword/word loads/stores, unaligned word merge operations, HI/LO arithmetic, basic COP0 access and exception entry.
- IOP REGIMM BLTZ/BGEZ/BLTZAL/BGEZAL and JALR with the encoded destination register.

These are instruction subsets, not complete R5900 or R3000A implementations. The EE still lacks the full 128-bit GPR/MMI architecture, complete instruction coverage, COP0/COP1/COP2, TLB and precise interrupt/exception model, VU0/VU1 execution, timers and kernel services. The IOP still lacks full instruction/exception coverage, interrupt controller/timers, complete kernel services and hardware scheduling.

### Memory and loaders

- EE RAM, IOP RAM and scratchpad memory windows with EE cached/uncached KSEG aliases.
- ELF32 little-endian MIPS executable loading with segment validation and BSS zero-fill.
- IRX/ET_REL section loading, NOBITS zero-fill, symbol/string table parsing, startup symbol discovery, optional import resolver, and selected MIPS REL relocations.

The loader is not a complete PS2 boot/runtime loader. ISO9660 parsing, complete dynamic linking and relocation coverage, full IRX import/export ABI, overlays, module lifecycle and kernel services remain outstanding.

### DMA and SIF

- Ten EE DMA channel state slots with readable/writable CHCR, MADR, QWC and TADR register fields.
- Normal memory-to-memory DMA and chain-tag traversal for REFE, CNT, NEXT, REF, REFS, CALL, RET and END, with bounds checks and a bounded CALL/RET stack.
- Device-triggered GIF DMA on EE channel 2 in normal mode: QWC data is read from EE memory and submitted to the GS GIF parser; channel STR/completion/IRQ state is updated.
- SIF packet FIFO with bounded capacity and checked memory-to-memory packet transfers.
- Device-triggered SIF packet processing through EE DMA channels 5 and 6; each accepted trigger processes one queued packet and reports transfer completion.

Important DMA/SIF limits:
- The chain-tag executor is currently a memory-to-memory path; CHCR chain mode is not yet routed into GIF or SIF device endpoints.
- Scratchpad DMA (SPR), channel-specific hardware timing, arbitration, stalls, transfer direction handshakes, interrupt-controller delivery and cycle-accurate DMAC behavior are not implemented.
- SIF0/SIF1 are not yet full bidirectional hardware engines: RPC, command protocol, IOP-side DMA registers, interrupt signaling and real EE/IOP synchronization remain outstanding.

### GS / GIF

- GIF PACKED, REGLIST and IMAGE stream parsing with bounds checks and A+D register addressing.
- GS register storage, basic RGBAQ and XYZ vertex capture, and 4 MiB local-memory backing.
- Basic triangle-list rasterization for PSMCT32 into a configured FRAME_1 buffer, clipped by SCISSOR_1 and using XYOFFSET_1.
- GIF stream submission from EE memory and GIF DMA channel 2 are connected to the GS parser/rasterizer.

GS is still a deliberately small functional slice. It does not implement the complete GS register set, all primitive topologies, texture sampling, CLUTs, blending/alpha tests, depth buffering, frame formats, swizzling, display timing, SIGNAL/FINISH/LABEL behavior, or cycle-accurate GIF/GS synchronization. IMAGE mode currently copies payload to the beginning of local memory rather than implementing all GS BITBLTBUF/TRXPOS/TRXREG/TRXDIR transfer semantics.

### Android application and tests

- Android ARMv7 application shell, Storage Access Framework folder selection, and native JNI bridge.
- Host-side regression tests for EE, IOP, loaders, DMA, SIF, GIF parsing, GS triangle rasterization and device-channel integration.
- GitHub Actions runs host tests before building, verifying and uploading the Android ARMv7 debug APK.

## What this project is not yet

This is **not** a working Tekken 5 port, complete PS2 emulator, or static recompilation pipeline. The Android application currently inventories selected folder entries; it does not yet parse a game ISO and boot the game. A successful APK build validates compilation and packaging only; it does not prove that a PS2 title boots or runs.

## Next engineering gates

1. Complete EE/IOP architectural state, instruction coverage, exceptions, interrupts, timers and kernel-facing device behavior.
2. Route DMA chain mode to actual device endpoints; implement SPR transfers, DMAC arbitration, channel timing and interrupt delivery.
3. Implement bidirectional SIF0/SIF1 engines, RPC protocol, IOP-side endpoints and module service integration.
4. Expand GS transfer semantics, local-memory formats/swizzling, texture and depth operations, primitive coverage and display output.
5. Add ISO9660/game boot flow and the PS2 runtime services needed by an authorized game image.
6. Keep host regression tests and Android APK verification green after each increment.

A percentage milestone is an engineering estimate, not a playability claim. Do not infer that the game is runnable from an APK build alone.
