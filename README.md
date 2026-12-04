# Resonanz Steel

VST3/Standalone instrument for steel-string acoustic guitar, built with JUCE 8 and C++17.

## Sound engine
- Karplus–Strong plucked-string synthesis with velocity response.
- Per-voice delay-line feedback and damping for natural string decay.
- Pick-position/brightness control changes the excitation spectrum.
- Broad low/mid soundboard resonances add a wooden body character.
- 32-voice polyphony, MIDI input and an on-screen keyboard.

This is a procedural physical-modeling starting point, not a multisampled guitar. The body model is intentionally lightweight and can be refined with measured impulse responses, coupled-string modeling, fret noise, pick transients and more detailed bridge/body modes.

## Build locally
Install Visual Studio 2022 with the Desktop development with C++ workload and CMake 3.22+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target ResonanzSteel_VST3
```

JUCE 8.0.6 is fetched automatically by CMake. The GitHub Actions workflow performs the Windows VST3 build and publishes the plugin folder as an artifact.

## GitHub
Create an empty repository, extract this project into it, then:

```bash
git add .
git commit -m "Initial Resonanz Steel VST3"
git branch -M main
git remote add origin https://github.com/SEU-USUARIO/SEU-REPOSITORIO.git
git push -u origin main
```

Open **Actions** on GitHub. When the workflow succeeds, open the run and download `Resonanz-Steel-VST3-Windows`.
