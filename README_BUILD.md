# Vita2MIC — Build guide

## Prerequisites

### PS Vita homebrew

- [VitaSDK](https://vitasdk.org/) with `VITASDK` environment variable set
- CMake ≥ 3.10
- PS Vita with HENkaku / taiHEN

### PC receiver — Linux (Fedora / etc.)

```bash
sudo dnf install gcc-c++ cmake pkg-config pipewire-devel
```

### PC receiver — Windows

- Visual Studio 2019+ or Build Tools with C++ workload
- Windows SDK (WASAPI)

### PC receiver — macOS

- Xcode command-line tools
- [BlackHole 2ch](https://existential.audio/blackhole/) for testing:
  ```bash
  brew install blackhole-2ch
  ```

---

## Build Vita app (VPK)

```bash
cd vita
mkdir -p build && cd build
cmake ..
make
```

Output: `Vita2MIC.vpk`

Install with VitaShell (copy to `ux0:` and install).

---

## Build PC receiver

### Linux

```bash
cd pc
mkdir -p build && cd build
cmake ..
make
./vita2mic-pc --port 9011
```

Verify the source appears:

```bash
pw-cli ls Node | grep -i vita2mic
```

Record test:

```bash
parecord --device=vita2mic /tmp/test.wav
```

### Windows

```powershell
cd pc
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
.\Release\vita2mic-pc.exe --port 9011
```

**Setup:** Install [VB-Cable](https://vb-audio.com/Cable/). The receiver writes to **CABLE Input**; select **CABLE Output** as your mic in apps.

Auto-detection looks for device names containing `CABLE Input`, `VB-Audio`, or `Virtual`.

### macOS

```bash
cd pc
mkdir -p build && cd build
cmake ..
make
./vita2mic-pc --port 9011 --device BlackHole
```

Select **BlackHole 2ch** as input in System Settings or your app.

---

## Configuration

Default config path on Vita: `ux0:data/vita2mic/config.json`

```json
{
  "version": 1,
  "target": { "ip": "192.168.1.20", "port": 9011 },
  "audio": { "grain": 512, "sampleRate": 16000, "gain": 1.0, "muted": false },
  "jitterMs": 96,
  "httpPort": 8080
}
```

### PC CLI options

```
vita2mic-pc --port 9011 --rate 48000 --channels 2 --jitter 3 --device "CABLE Input"
```

---

## Troubleshooting

| Issue | Fix |
|-------|-----|
| Vita shows network error | Ensure WiFi connected; check PC firewall allows UDP 9011 |
| No audio on Linux | Confirm PipeWire is running; check `pw-top` for vita2mic node |
| Windows: no virtual mic | Install VB-Cable; use `--device "CABLE Input"` |
| macOS: no device | Install BlackHole 2ch; grant mic permission to target app |
| High latency | Reduce `--jitter` (min 2); use wired LAN if possible |

Target end-to-end latency on LAN: **< 150 ms**.

---

## Development layout

```
protocol/v2m_protocol.h   Shared wire protocol
vita/                     PS Vita homebrew (C)
pc/                       PC receiver (C++)
webapp/                   Browser config editor
```
