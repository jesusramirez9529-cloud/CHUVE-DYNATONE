# CHUVE DYNATONE

JUCE source project for the CHUVE DYNATONE dynamic EQ and saturation plug-in by Chuve Plugins.

## Formats and platforms

- Windows: VST3 and Standalone
- macOS: VST3, AU (for Logic Pro), and Standalone
- Linux: VST3 and Standalone

The cross-platform build uses JUCE 9.0.6 and CMake 3.22 or newer. Install JUCE separately, then pass its source folder as `JUCE_DIR` when configuring CMake. JUCE is not bundled in this repository.

## Build on Windows

From this repository folder, in a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build -DJUCE_DIR="D:/JUCE-master"
cmake --build build --config Release --target CHUVE_DYNATONE_VST3 CHUVE_DYNATONE_Standalone
```

## Build on macOS or Linux

Follow [PORTABLE_BUILDS.md](PORTABLE_BUILDS.md) for the native build and packaging steps. macOS builds need Xcode Command Line Tools; Linux builds need the JUCE development libraries for the distribution.

## Current handoff

The Windows VST3 has been opened successfully in REAPER. Native macOS and Linux builds still need to be compiled and checked on those operating systems. The macOS package also needs Apple signing and notarization before public distribution.

## Project scope

The repository contains the source, including the Chuve Plugins logo embedded for the plug-in interface. Please keep audio processing and parameter behavior unchanged while completing platform builds. Coordinate any DSP changes with the project owner first.

## Contributing changes

Contributions should be submitted as pull requests. Review and merge a pull request before its changes enter the main branch. Other contributors' changes will not alter your local copy unless you explicitly pull or merge them.

## License

This project is licensed under the MIT License; see [LICENSE](LICENSE). JUCE has separate licensing terms and must be obtained separately.
