# Vita2MIC v1.0.1

Stability and usability update focused on Vita microphone capture, Linux PipeWire compatibility, and Vita presentation assets.

## Highlights

- Fixed PS Vita microphone startup and capture reliability
  - uses the recommended 256-sample default grain
  - adds audio input warm-up and paced reads
  - detects system-level microphone disable state more reliably
- Fixed Linux PipeWire companion on newer Fedora / PipeWire builds
  - resolves the startup crash in `pw_stream_add_listener`
  - creates a proper `Audio/Source` node visible as `vita2mic`
  - adds `--set-default` to help Audacity use the PipeWire source
- Added custom Vita launcher and LiveArea art
  - new `icon0.png`, `pic0.png`, and LiveArea assets
  - includes in-app and LiveArea credit text

## Notes

- Audacity on Linux should use `pipewire` or `default` as the recording device rather than expecting a literal `Vita2MIC` device name.
- This release includes an updated `Vita2MIC.vpk` built with Vita-compatible indexed PNG assets.

## Downloads

- `Vita2MIC.vpk`
