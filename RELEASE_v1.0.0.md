# Vita2MIC v1.0.0

First public release.

## Highlights

- PS Vita homebrew: microphone capture via `SceAudioIn`, WiFi UDP streaming (V2M1 protocol)
- PC receiver (`vita2mic-pc`): jitter buffer, resampling, virtual mic backends
  - Linux: PipeWire native source
  - Windows: WASAPI → VB-Cable
  - macOS: CoreAudio → BlackHole
- Vita UI with ON/OFF toggles, VU meter, gain/mute controls
- JSON + HTTP remote configuration
- Browser config editor (`webapp/index.html`)

## Install

1. Install `Vita2MIC.vpk` on a PS Vita with custom firmware
2. Build and run `vita2mic-pc` on your PC (see README_BUILD.md)
3. Set PC IP in Vita config, press Cross to stream

## Downloads

- **Vita2MIC.vpk** — Vita homebrew (attach from `vita/build/` when building locally)

## Requirements

- PS Vita: HENkaku/taiHEN, same WiFi LAN as PC
- PC Linux: PipeWire
- PC Windows: VB-Cable (or compatible virtual cable)
- PC macOS: BlackHole 2ch
