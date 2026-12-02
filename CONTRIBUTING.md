# Contributing

The requested handoff is to finish native packaging and compatibility checks for CHUVE DYNATONE.

## Requested work

1. Build the VST3 and Standalone targets on macOS and Linux using JUCE 9.0.6.
2. On macOS, build and check the AU target in Logic Pro or another AU host. Produce the `.pkg`; signing and notarization require the owner's Apple Developer account.
3. On Linux, check the VST3 in at least one VST3 host and produce the tarball package.
4. Report the OS version, CPU architecture, JUCE/CMake/compiler versions, DAW versions, and any issues in the pull request.

## Preserve behavior

The Windows VST3 already works in REAPER. Do not change the audio DSP, parameters, defaults, or state serialization as part of platform packaging. Ask the project owner before proposing any such changes.

## Build notes

See `PORTABLE_BUILDS.md`. Do not commit generated `build/`, `dist/`, or IDE output folders. JUCE is not included; contributors need their own JUCE 9.0.6 checkout and must follow its license terms.
