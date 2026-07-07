# Vita2MIC

Use the **PS Vita built-in microphone** as a **virtual microphone** on Windows, macOS, and Linux.

Vita2MIC streams 16 kHz mono PCM over WiFi UDP to a cross-platform PC receiver that resamples and exposes the audio as a system input device.

## Architecture

```
PS Vita (homebrew)          PC (vita2mic-pc)
  SceAudioIn capture    -->   UDP receiver
  WiFi UDP (V2M1)       -->   Jitter buffer + resampler
                              Virtual mic output (OS-specific)
```

## Quick start

1. Install **Vita2MIC.vpk** on a PS Vita with custom firmware (HENkaku/taiHEN).
2. Build and run **vita2mic-pc** on your PC (see [README_BUILD.md](README_BUILD.md)).
3. Connect Vita and PC to the **same WiFi network**.
4. Set the PC IP in Vita config (`ux0:data/vita2mic/config.json` or HTTP API).
5. Press **Cross** on the Vita to start streaming.
6. Select **Vita2MIC** (Linux) or your loopback device (Windows/macOS) as the microphone in Discord, OBS, Zoom, etc.

## Controls (Vita)

| Button | Action |
|--------|--------|
| Cross | Start / stop streaming |
| Square | Mute / unmute |
| Left / Right | Decrease / increase gain |
| Start | Quit |

## PC backends

| OS | Backend | Virtual mic |
|----|---------|---------------|
| **Linux** | PipeWire | Native **Vita2MIC** source (no extra driver) |
| **Windows** | WASAPI | Requires [VB-Cable](https://vb-audio.com/Cable/) or similar |
| **macOS** | CoreAudio | Requires [BlackHole 2ch](https://existential.audio/blackhole/) |

## Remote configuration

The Vita runs an HTTP server (default port **8080**):

- `GET /config` — current JSON config
- `POST /config` — update config
- `GET /status` — IP and target info

Example:

```bash
curl http://192.168.1.50:8080/config
```

A browser config editor is in [`webapp/index.html`](webapp/index.html).

Platform setup guides: [Linux](docs/linux.md) · [Windows](docs/windows.md) · [macOS](docs/macos.md)

## Protocol

Shared header: [`protocol/v2m_protocol.h`](protocol/v2m_protocol.h)

- Magic: `V2M1`
- Default UDP port: **9011**
- Format: 16-bit PCM mono @ 16 kHz

## License

See repository license. Third-party drivers (VB-Cable, BlackHole) have their own terms.
