# Tekken 5 Native Port Research (Android ARMv7)
Experimental, general PS2 system research project. No proprietary game code, firmware, disc images, or assets are included.

## Milestone 0.2
- Android ARMv7 app shell and file inventory
- R5900/Emotion Engine instruction decode scaffold
- Generic EE CPU state and single-step interpreter for an instruction subset (integer arithmetic, branches, jumps, basic memory loads/stores)
- Bounds and alignment checks for simulated memory
- Android APK build via GitHub Actions

This is **not a working Tekken 5 port** and does not execute commercial game binaries. It is groundwork for studying system interfaces and lawful homebrew/test programs. Use only files you are authorized to access.

## Build
GitHub Actions builds a debug APK. Select a file folder within Android app to inventory its contents.