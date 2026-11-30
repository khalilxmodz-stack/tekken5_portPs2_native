# Tekken 5 Native Port Research (Android ARMv7)

An experimental, from-scratch toolchain/runtime research project targeting a native Android 32-bit (ARMv7) porting workflow for PlayStation 2 software. It is **not a PS2 emulator** and does not include game code, disc images, BIOS, keys, or copyrighted assets.

## Initial milestone
- Android app shell (armeabi-v7a)
- Storage Access Framework folder picker for the user's own game files
- File inventory / format-neutral inspection
- Native C++ core and initial R5900 instruction decoder scaffolding (not a game translator yet)

## Build
The APK is built by GitHub Actions using Android Gradle Plugin and the NDK. Download it from the workflow artifact after a successful run.

## User-provided files
Select a folder using the app's folder picker. Keep original game files on the user's device; never commit them to this repository.

## Reality check
A complete native port of Tekken 5 requires extensive game-specific reverse engineering, translating/reconstructing executable behavior, graphics/audio/input systems and testing. This repository is an early scaffold, not yet capable of running Tekken 5.
