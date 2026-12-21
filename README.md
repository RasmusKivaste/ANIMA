# ANIMA — Vocal Character Engine

ANIMA is a C++20 / JUCE 8 vocal character audio plugin (VST3 & Standalone) developed by **Aether DSP**. It combines an 18-character 4-corner XY Morph Engine, real-time Vocal DNA adaptation, and 7 modular vocal processing stages into a single zero-latency-capable vocal production tool.

## Core Features

* **4-Corner Character Morph Engine:** Blend any 4 of 18 vocal characters (*Warm, Dark, Bright, Airy, Aggressive, Smooth, Vintage, Analog, Metallic, Radio, Dreamy, Intimate, Powerful, Gritty, Lo-Fi, Cinematic, Futuristic, Hypnotic*) on an interactive XY pad with dual-axis Lissajous orbit modulation.
* **Vocal DNA Analyzer:** Tracks RMS, crest factor, 5-band vocal spectral balance, harshness, muddiness, and sibilance in real time to protect vocal clarity as character intensity increases.
* **Happy Accidents Generator:** Constrained musical randomization (*Subtle*, *Happy Accident*, *Wild*) with one-click *Revert* and A/B slot comparison.
* **7 DSP Modules:**
  * **Saturation:** 7 modes (*Tube, Tape, Analog, Transformer, Soft Clip, Hard Clip, Asymmetric*) with multiband mode and parallel mix.
  * **Vocal Tone:** Tilt, warmth, low-mid cleanup, dynamic resonance control, presence, air, and harmonic balance.
  * **Formant:** Vocal tract shift (-6 to +6 semitones), body, nasal, throat, synthetic sheen, and formant LFO modulation.
  * **Dynamics:** *Transparent* and *Character* modes, density, transient shaping, soft clipping, and parallel mix.
  * **Width & Space:** Mono-compatible M/S stereo width, micro-width, vocal room, L/R doubler, and chorus motion.
  * **Texture:** Wow/flutter instability, envelope-gated lo-fi dust, organic drift, tempo-synced rhythmic pulse, and filter tilt.
  * **Creative FX:** *Distortion, Bit Crush, Radio, Telephone, Pitch Layer, Resonator,* and beat-synced *Glitch*.
* **Quality Modes:** Zero-latency ADAA, 2x HQ IIR, and 4x HQ IIR oversampling.
* **Presets:** 28 categorized factory presets plus XML user preset saving/loading.

## Quick Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
