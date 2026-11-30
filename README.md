# Thomis GaragenBand

A lightweight, GarageBand-style audio workstation built with **Qt 6 (C++20) and QML**.
Runs on **macOS and Windows** (Linux should work too).

## Features

- Audio tracks: record from any input device and channel, with count-in, metronome and input monitoring
- Import audio files (WAV built in; MP3/M4A/AIFF/FLAC through the platform decoder) by menu or drag & drop
- Arrangement: move regions (Option/Alt-drag copies them, also to other tracks), trim edges, split at the playhead, cut/copy/paste/duplicate, snap to grid, zoom and scroll
- Multiple selection: Shift- or ⌘-click (Ctrl-click on Windows), drag a selection rectangle, or Select All. Move, copy, paste, duplicate, split and delete act on every selected region, also across tracks
- Region fades (drag the upper corners of a region) and region gain (context menu → Region Gain…), shown in the waveform
- Reorder tracks by dragging the track icon or name, or with ⌥⌘↑ / ⌥⌘↓
- Transport: play, stop, rewind/forward by bar, go to start, cycle area (drag in the ruler), LCD showing bars/beats or time, tempo, time signature and key
- Mixer per track: volume, pan, mute, solo, level meters
- Smart Controls: noise gate, compressor, 3-band EQ with low cut (with a frequency-response view), ambience and reverb sends; a master page for volume, effect returns and metronome level
- Library with patches (Voice, Guitar, Bass, Drums, Effects)
- Unlimited undo/redo for all edits
- Save and open songs (`*.gbproj` plus a `<Name> Media` folder)
- Export the mixdown (or only the cycle area) as **WAV** (16/24/32-bit float), **AIFF** (16/24),
  **FLAC** (16/24), **Apple Lossless** (.m4a), **MP3**, **AAC** (.m4a), **Ogg Vorbis** or **Opus**
  (128–320 kbit/s; Opus 64–192). The last choice is remembered.

## Build

Requirements: CMake ≥ 3.21 and Qt ≥ 6.5 with these modules: Qt Quick, Quick Controls 2, Multimedia and Svg.

Optional: **FFmpeg ≥ 5.1** for the compressed and lossless export formats (MP3, AAC, FLAC, ALAC,
Ogg Vorbis, Opus). Without FFmpeg, only WAV and AIFF are offered. Formats whose encoder is
missing from your FFmpeg build are shown as "not available".

- macOS: `brew install ffmpeg`, which is found automatically.
- Windows: `vcpkg install ffmpeg[mp3lame,opus,vorbis]:x64-windows`, then configure with
  `-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`, or point `FFMPEG_ROOT`
  at an FFmpeg "shared" development build.
- Disable it with `-DGB_ENABLE_FFMPEG=OFF`.

```bash
# macOS (Homebrew Qt)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/homebrew
cmake --build build
open "build/src/app/ThomisGaragenBand.app"

# Windows (Qt online installer, MSVC 2022, "x64 Native Tools" prompt)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.8.0/msvc2022_64
cmake --build build
build\src\app\ThomisGaragenBand.exe
```

Run the tests with `ctest --test-dir build --output-on-failure`.

The application icon (a trumpet) is generated from `src/app/icons/app/trumpet.svg`
with `python3 tools/generate_app_icons.py`, which writes the `.ico`, `.icns` and `.png` files.

**Cross-compiling for Windows** from macOS or Linux works with
[llvm-mingw](https://github.com/mstorsjo/llvm-mingw) and Qt's `win64_llvm_mingw` package:
see `cmake/toolchains/llvm-mingw-x86_64.cmake`. The GitHub workflow
`.github/workflows/build-windows.yml` builds, tests and packages the Windows version with
MSVC on every push. Run
`cmake --install build --prefix <dir>` to get a self-contained app; it runs
macdeployqt or windeployqt automatically.

## Architecture

```
src/core      gbcore static library: no Qt Quick dependency, unit-tested
  model/        Project, Track, AudioRegion (value type), AudioClip (immutable), TimeGrid,
                PatchLibrary, TrackFactory
  dsp/          Biquad EQ, compressor, noise gate, Freeverb-style reverb, ChannelProcessor
  audio/        AudioRenderer (real-time mixer), RenderGraph + builder, AudioEngine (facade),
                AudioDeviceIO (device thread), Metronome, lock-free ring buffer, resampler
  io/           WAV reader/writer, audio importer, ProjectSerializer, MixdownExporter
  io/export/    AudioEncoder strategy: WAV/AIFF built in, everything else via FFmpeg;
                ExportFormats is the registry/factory
  commands/     QUndoCommand implementations
  controllers/  AppController (composition root), Transport, Timeline, Edit, Selection,
                Library, Document, InputRouter, EngineSync, MeterPoller
src/app       Executable and QML module "ThomisGaragenBand"
  ui/           C++ painted items: ArrangementView, TimelineRuler, KnobItem, LevelMeter,
                EqCurveView, IconItem, Theme; QmlTypes.h registers core types (QML_FOREIGN)
  qml/          Layout and bindings only
tests/        QtTest suites
```

Key design decisions:

- **Real-time safety.** The GUI builds immutable `RenderGraph` snapshots (copy-on-write) and passes them to the renderer with a try-lock. Continuous parameters live in lock-free `std::atomic` blocks. The audio callback never allocates and never blocks.
- **Command pattern.** Every region edit is computed as "before → after" region lists by the pure functions in `RegionOps`, so undo is trivially correct. Overlapping regions are overwritten, as in GarageBand.
- **Facade, Observer, Factory and Builder.** `AppController` and `AudioEngine` are facades. Signals and slots act as observers (`EngineSync` keeps the renderer in sync with the model). Tracks come from `TrackFactory`; render graphs come from `RenderGraphBuilder`.
- **Logic in C++.** QML only lays out and binds. Hit-testing, dragging, snapping, painting, formatting and conversions all happen in C++.
- **Testability.** The same renderer drives playback and offline export, so the mixing behaviour is covered by tests.

## Keyboard shortcuts

On Windows, use Ctrl instead of ⌘ and Alt instead of ⌥.

| Key | Action |
|---|---|
| Space | Play / Stop |
| R | Record |
| Return / Home | Go to beginning |
| , / . | Back / forward one bar |
| C / K / G | Cycle / Metronome / Snap |
| M / S | Mute / Solo the selected track |
| Y / B | Show or hide the Library / Smart Controls |
| ⌘T | Split at playhead |
| ⌘D | Duplicate region(s) |
| ⌘A | Select all regions |
| ⌥⌘↑ / ⌥⌘↓ | Move the selected track up / down |
| ⌘C / ⌘X / ⌘V, Delete | Copy / cut / paste / delete the region |
| ⌥⌘N, ⌘⌫ | New track, delete track |
| ⌘Z / ⇧⌘Z | Undo / Redo |
| ⌘S, ⇧⌘S, ⌘O, ⌘N | Save, Save As, Open, New |
| ⇧⌘I, ⌘E | Import audio, export song |
| Wheel / ⇧ Wheel / ⌘ Wheel | Scroll / scroll horizontally / zoom |

## Known limitations

- Only one input is recorded at a time: arming a track disarms the others.
- There is no latency compensation for recorded takes.
- There are no software-instrument (MIDI) tracks yet. The track model is ready for more track types.
