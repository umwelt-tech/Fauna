# Windows release check from Linux

Use this with an extracted x64 Windows Release directory, including an MSVC build. The two expected products are `Standalone/Fauna.exe` and `VST3/Fauna.vst3`. Run from the Fauna checkout with the matching bank in `presets/`.

Install Wine, LLVM-MinGW x64, Xvfb and the dependencies for [the isolated audio wrapper](../silent-test.sh). Configure the Linux checkout first so CMake downloads the pinned JUCE sources. You can set `JUCE_PATH` to a different checkout of the same version. Set `MINGW_CXX` to the full path to `x86_64-w64-mingw32-clang++` if it is outside PATH.

```sh
bash tools/windows/check.sh build-win/Fauna_artefacts/Release 80
```

The script compiles a small Windows VST3 host from [Host.cpp](Host.cpp) and the Steinberg headers and stream implementation supplied by JUCE. It runs the standalone's offline check and the host inside a temporary Wine prefix using a virtual display and isolated audio. Allow about 2 GiB of temporary disk space. The script removes its own test directory on exit.

The host loads the DLL and instantiates a fresh component per patch. It checks program recall through the state API, renders a MIDI note at 48 kHz with a 37-sample offset in a 137-sample block, and checks silence before the note, signal level and finite samples. Native Windows tests remain important for drivers, hardware rendering, scaling and real DAWs.
