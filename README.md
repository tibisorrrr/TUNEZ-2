# Tunez 2

A stereo VST3 time and space effect for FL Studio. The interface uses an original, static cartoon record illustration and four large controls. The Randomize button has no press animation.

## Controls

| Knob | Effect |
| --- | --- |
| Pulse | Tempo-synced, smoothly shaped volume modulation |
| Time | Blends in windowed pitch and speed changes, including half speed |
| Space | Stereo echo, room reverb and optional pitched shimmer feedback |
| Motion | Stereo movement and a gently modulated delay |

Randomize selects new continuous knob values and musical modes. Each click can produce a new combination. The four knobs and the mode choices are saved with the plugin state. The knobs can be automated in FL Studio. Additional mode choices are exposed as host parameters for automation. No saturation, bit crushing or hard clipping effect is included.

The time effect uses overlapping delay windows for live halftime-style playback. It is not a full beat-loop editor. The interface resizes with the plugin window.

## Build on GitHub

1. Extract the project ZIP. Create a GitHub repository and upload the **contents** of this folder, including `.github/workflows/build.yml`. If the browser skips the hidden folder, create that file in the repository using **Add file → Create new file** and paste its contents.
2. Open **Actions → Build Tunez**. A push starts the Windows build. You can also use **Run workflow**.
3. Open the successful run and download **Tunez-Windows-VST3** under **Artifacts**.
4. Extract the downloaded ZIP. Copy the entire `Tunez 2.vst3` bundle to `C:\Program Files\Common Files\VST3\`.
5. In FL Studio, open **Options → Manage plugins → Find installed plugins**. Add Tunez 2 to a mixer insert.

The repository contains source code and a build workflow. The VST3 is produced by the GitHub build. GitHub may require you to enable Actions in the repository.

The repository root must contain `CMakeLists.txt` and the `Source` folder. Upload the extracted files, including `.github/workflows/build.yml`. If you already created `.github/workflows/main.yml` for the same build, keep just one build workflow. The included workflow checks for missing files before building.

## Local Windows build

With CMake 3.22 or newer and Visual Studio C++ desktop build tools installed, run:

```powershell
cmake -B build -A x64
cmake --build build --config Release --target Tunez_VST3
```

The bundle is under `build/Tunez_artefacts/Release/VST3/`. The first configure downloads JUCE 8.0.4.

## Project notes

Tunez 2 has a new VST3 plugin ID so it can coexist with the original Tunez. Existing Tunez instances and automation do not migrate automatically. The source uses JUCE, which is available under its applicable AGPLv3 or commercial licensing terms. Review the JUCE license for your intended distribution.
