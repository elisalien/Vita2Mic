# Vita2MIC

> PS Vita homebrew that turns the console's built-in microphone into a virtual microphone on Windows, macOS and Linux.

![Platform](https://img.shields.io/badge/platform-PS%20Vita%20%7C%20Windows%20%7C%20macOS%20%7C%20Linux-informational) ![Stack](https://img.shields.io/badge/stack-C%20%C2%B7%20C%2B%2B%20%C2%B7%20VitaSDK-blue)

**[Download the latest VPK](https://github.com/elisalien/vita2mic/releases/latest)**

<p align="center"><img src="vita/sce_sys/pic0.png" width="480" alt="Vita2MIC LiveArea art"></p>

## About

Vita2MIC streams the **PS Vita built-in microphone** (16 kHz mono PCM) over WiFi UDP to a cross-platform PC receiver, `vita2mic-pc`, which resamples the audio and exposes it as a system input device — usable as a microphone in Discord, OBS, Zoom, Audacity, etc.

```
PS Vita (homebrew)          PC (vita2mic-pc)
  SceAudioIn capture    -->   UDP receiver
  WiFi UDP (V2M1)       -->   Jitter buffer + resampler
                              Virtual mic output (OS-specific)
```

## Features

- Vita microphone capture via `SceAudioIn`, streamed over WiFi UDP (V2M1 protocol)
- Vita UI with ON/OFF toggles, VU meter, gain and mute controls
- PC receiver with jitter buffer, resampling and per-OS virtual mic backends
- JSON config stored on the Vita, editable over HTTP or from a browser config editor ([`webapp/index.html`](webapp/index.html))
- Linux: native PipeWire `Audio/Source` node, with `--set-default` to make it the default input

| OS | Backend | Virtual mic |
|----|---------|---------------|
| **Linux** | PipeWire | Native **vita2mic** source (no extra driver) |
| **Windows** | WASAPI | Requires [VB-Cable](https://vb-audio.com/Cable/) or similar |
| **macOS** | CoreAudio | Requires [BlackHole 2ch](https://existential.audio/blackhole/) |

## Getting started

Requirements: a PS Vita with custom firmware (HENkaku/taiHEN), and a PC on the **same WiFi network**.

1. Install **Vita2MIC.vpk** on the Vita with VitaShell ([releases](https://github.com/elisalien/vita2mic/releases), or build it yourself).
2. Build and run **vita2mic-pc** on your PC — see [README_BUILD.md](README_BUILD.md). On Linux:
   ```bash
   cd pc
   mkdir -p build && cd build
   cmake ..
   make
   ./vita2mic-pc --port 9011
   ```
3. Set the PC IP in the Vita config (`ux0:data/vita2mic/config.json` or HTTP API).
4. Press **Cross** on the Vita to start streaming.
5. Select **vita2mic** (Linux) or your loopback device (**CABLE Output** on Windows, **BlackHole 2ch** on macOS) as the microphone in your app.

Platform setup guides: [Linux](docs/linux.md) · [Windows](docs/windows.md) · [macOS](docs/macos.md)

## Usage

### Controls (Vita)

| Button | Action |
|--------|--------|
| Cross | Start / stop streaming |
| Square | Mute / unmute |
| Left / Right | Decrease / increase gain |
| Start | Quit |

### PC receiver options

```
vita2mic-pc --port 9011 --rate 48000 --channels 2 --jitter 3 --device "CABLE Input"
```

| Option | Meaning |
|--------|---------|
| `--port PORT` | UDP listen port (default 9011) |
| `--rate RATE` | Output sample rate (default 48000) |
| `--channels N` | Output channels (default 2) |
| `--jitter N` | Jitter buffer packets (default 3) |
| `--device NAME` | Output device name substring |
| `--set-default` | Set Vita2MIC as default input (Linux/Pulse) |
| `--list-devices` | List available output devices and exit |

On Linux, Audacity should use `pipewire` or `default` as the recording device rather than expecting a literal `Vita2MIC` device name.

### Remote configuration

The Vita runs an HTTP server (default port **8080**):

- `GET /config` — current JSON config
- `POST /config` — update config
- `GET /status` — IP and target info

```bash
curl http://192.168.1.50:8080/config
```

Example config ([`vita/config.example.json`](vita/config.example.json)):

```json
{
  "version": 1,
  "target": { "ip": "192.168.1.20", "port": 9011 },
  "audio": { "grain": 256, "sampleRate": 16000, "gain": 1.0, "muted": false },
  "jitterMs": 96,
  "httpPort": 8080
}
```

### Protocol

Shared header: [`protocol/v2m_protocol.h`](protocol/v2m_protocol.h)

- Magic: `V2M1`
- Default UDP port: **9011**
- Format: 16-bit PCM mono @ 16 kHz

Troubleshooting (firewall, PipeWire, VB-Cable, BlackHole, latency): see [README_BUILD.md](README_BUILD.md#troubleshooting).

## Project structure

```
protocol/v2m_protocol.h   Shared wire protocol
vita/                     PS Vita homebrew (C) + LiveArea assets
pc/                       PC receiver (C++): PipeWire / WASAPI / CoreAudio outputs
webapp/                   Browser config editor
docs/                     Per-OS setup guides
RELEASE_v1.0.*.md         Release notes
```

## Tech stack

C (VitaSDK) · C++ / CMake · PipeWire · WASAPI · CoreAudio · UDP · HTTP/JSON · HTML/JS · Python (asset generation) · GitLab CI (Linux receiver build)

## Credits & license

By Elisalien. Release notes: [v1.0.0](RELEASE_v1.0.0.md) · [v1.0.1](RELEASE_v1.0.1.md).

No license specified — all rights reserved. Third-party drivers (VB-Cable, BlackHole) have their own terms.

---

<p align="center">
  Made by <a href="https://github.com/elisalien">Élisalien</a> ·
  <a href="https://gitlab.com/elisalien/catalog">Shaders, sources & software catalog</a>
</p>
