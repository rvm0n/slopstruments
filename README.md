# Shitway & Sons

A free, deliberately terrible concert grand. Each of its 24 voices has two detuned string loops, an unstable attack and a pair of resonators for the sound of furniture falling apart. No piano samples are used.

Shitway & Sons is an independent parody of piano plug-ins. It has no affiliation with Steinway & Sons.

Play with a MIDI keyboard, an on-screen key, or the row `A W S E D F T G Y H U J K`. Use CC64 or Space for sustain. Esc or **PANIC!** cuts the sound and clears the room effect. Some hosts intercept computer keys. Double-click a knob to restore its preset value.

The six presets leave your master volume alone. Tuning, Hammer and Sag affect the next strike. Fidelity, Room and Volume also affect notes that are already ringing. **Play Für Elise** demonstrates what happened to the piano.

## Build from source

Use CMake 3.22 or later. A checkout fetches [JUCE 8](https://github.com/juce-framework/JUCE/tree/e929d107f59a7d14d826236bbe66fcc4ee46fdc8) using Git. The downloadable source archive includes the required JUCE modules and build tools in `juce/` and can build offline. To use a separate JUCE checkout, pass `-DJUCE_SOURCE:PATH=/path/to/JUCE` during configuration.

### macOS

Install Xcode or the Command Line Tools. For a universal build targeting macOS 12 or later run the following in the project directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64'
cmake --build build --parallel 4 --target Shitway_All ScreenTest
ctest --test-dir build -C Release --output-on-failure
```

For VST3 alone, replace `Shitway_All` with `Shitway_VST3`. Builds appear in `build/Shitway_artefacts/Release/` under `VST3`, `AU` and `Standalone`. These are local builds. CMake does not install them or send anything to Apple.

### Windows x64

Use Visual Studio 2022 with Desktop development with C++, a Windows SDK and PowerShell.

```powershell
cmake -S . -B build -A x64 -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build build --config Release --target Shitway_VST3 ScreenTest --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

The VST3 bundle goes in `build/Shitway_artefacts/Release/VST3/`. The optional GitHub Actions workflow runs manually and produces a test artifact. Windows DAW testing is pending.

## Installation and testing

See [INSTALL.txt](INSTALL.txt) for the plug-in folders. Keep each bundle intact. The bundle filename uses “and” while the instrument appears as “Shitway & Sons” in the host.

`ScreenTest` loads the VST3, plays notes, tests sustain and parameter recall, and opens an editor. The Mac VST3 has also rendered MIDI notes and chords in FL Studio 2026 on Apple Silicon. Apple's `auval -strict -v aumu Shit Brwn` passed for the Audio Unit. FL Studio reported the AU as missing when loading a generated project, so use VST3 in FL Studio. Logic and GarageBand remain untested.

## License

Copyright © 2026 Slopstruments contributors. The plug-in source, original artwork and build files are available under the [GNU Affero General Public License version 3](LICENSE) (AGPL-3.0-only), without warranty. JUCE is used under its AGPLv3 option. See [Notices](Notices/README.txt) for the third-party terms.
