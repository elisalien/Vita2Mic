# Linux — Vita2MIC setup

Vita2MIC creates a native PipeWire source. No third-party virtual audio driver is required.

## Install

```bash
cd pc/build
./vita2mic-pc --port 9011
```

## Select as microphone

- **Settings → Sound → Input** → choose **Vita2MIC**
- Or in **OBS**: Settings → Audio → Mic/Auxiliary → Vita2MIC
- Or in **Discord**: User Settings → Voice & Video → Input Device → Vita2MIC

## Verify

```bash
pw-cli ls Node | grep -i vita2mic
parecord --device=vita2mic /tmp/vita-test.wav
```

## Firewall

Allow UDP port **9011** (or your configured port):

```bash
sudo firewall-cmd --add-port=9011/udp --permanent
sudo firewall-cmd --reload
```
