# macOS — Vita2MIC setup

Vita2MIC writes audio to a loopback device via CoreAudio. Install BlackHole first.

## Install BlackHole

```bash
brew install blackhole-2ch
```

Or download from [existential.audio/blackhole](https://existential.audio/blackhole/).

After install, restart CoreAudio if needed:

```bash
sudo killall -9 coreaudiod
```

## Run receiver

```bash
./vita2mic-pc --port 9011 --device BlackHole
```

## Select as microphone

1. **System Settings → Sound → Input** → **BlackHole 2ch**
2. Or select BlackHole as input in your app (Discord, OBS, Zoom).

## Permissions

Grant **Microphone** access to apps that need to capture from BlackHole:

**System Settings → Privacy & Security → Microphone**

## Monitoring (optional)

To hear the Vita mic on speakers, create a **Multi-Output Device** in Audio MIDI Setup that includes BlackHole and your speakers.
