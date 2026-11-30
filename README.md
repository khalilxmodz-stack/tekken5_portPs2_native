# Tekken 5 Native Port Research (Android ARMv7)

Experimental PS2/Emotion Engine research project. The repository contains no proprietary game code, firmware, disc images, encryption keys, or game assets.

## Current engineering milestone

Implemented source components include:

- Android ARMv7 application shell and Storage Access Framework folder selection.
- Native JNI bridge and top-level file inventory.
- EE/R5900 interpreter subset: integer arithmetic/logical operations, comparisons, shifts, branches/jumps, delay-slot handling, and selected byte/halfword/word/doubleword memory operations.
- Explicit little-endian RAM access with alignment and bounds checks.
- PS2 memory windows for EE RAM, IOP RAM and scratchpad, plus cached/uncached EE RAM aliases.
- ELF32 little-endian MIPS executable inspection and PT_LOAD segment loading, including BSS zero-fill.
- IRX/ET_REL loading of SHF_ALLOC sections into IOP RAM, NOBITS zero-fill, symbol/string table parsing, `_start`/`module_start` discovery, optional undefined-symbol import resolver, and MIPS REL relocations R_MIPS_16, R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, R_MIPS_GPREL32 and R_MIPS_PC16. The loader rejects unresolved imports and unsupported relocation types rather than silently continuing.
- IOP/R3000 interpreter subset with integer ALU, shifts, branches/jumps, architectural branch delay slots, byte/halfword/word loads and stores, HI/LO multiply/divide, basic COP0 register access, RFE, syscall/break/reserved-instruction exception entry, and KSEG virtual address translation.
- Initial DMA normal/chain transfer and SIF packet-copy foundations.
- Host-side regression tests executed by CI before the Android build.
- Android ARMv7 debug APK build and artifact verification in GitHub Actions.

## Important limitations

This is **not a working Tekken 5 port**, complete PS2 emulator, full static recompilation pipeline, or game launcher. The Android app currently inventories folder entries; it does not parse an ISO or launch a game.

The EE is not complete: it still lacks full 128-bit GPR semantics, the full R5900 instruction set, COP0/COP1/COP2, TLB/exceptions/interrupts, VU0/VU1 execution, and the complete EE kernel and device model. Cached/uncached KSEG aliases are translated for RAM data accesses.

The IOP is not complete: the current R3000 interpreter is a tested instruction subset, not a complete R3000A implementation. COP0, exceptions/interrupts, timers, DMA arbitration, SIF RPC services, module imports/exports, and IOP kernel services remain outstanding.

The ELF loader currently loads validated PT_LOAD segments from ELF32 MIPS executable images. It does not yet implement dynamic linking, relocations, overlays, ISO9660 extraction, or complete PS2-specific ELF conventions. IRX files can be inspected as relocatable ELF section tables, but cannot yet be relocated or started.

DMA, SIF and GS are early foundations only; they do not constitute full hardware emulation.

## Next engineering gates

1. Complete EE architectural state, exceptions/interrupts, COP0 and remaining R5900/MMI instructions.
2. Complete IOP R3000A, COP0, exception/interrupt handling, timers, kernel and module lifecycle.
3. Implement MIPS IRX relocations, import/export linking and module startup.
4. Harden ELF loading with PS2-specific fixtures, segment/entry validation, and transactional failure behavior.
5. Integrate EE/IOP DMA and SIF timing and RPC semantics.
6. Add deterministic system tests and only then connect user-supplied, authorized game content.

A successful APK build validates the Android shell and compiled native code; it does not prove that a PS2 game boots or runs. The 50% target is an engineering milestone, not a playability claim.

## Build and tests

GitHub Actions compiles and runs the host EE and PS2 subsystem regression tests, then builds the Android ARMv7 debug APK. The APK is a research shell, not a playable game.
