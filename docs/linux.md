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

### Audacity (important)

Audacity uses **ALSA**, not PipeWire device names. You will **not** see "Vita2MIC" in its device list.

1. Start the companion and set it as default input:

```bash
pkill vita2mic-pc
./vita2mic-pc --port 9011 --set-default
```

2. In **Audacity → Preferences → Audio settings**:
   - Host: **ALSA**
   - Recording device: **pipewire** or **default** (not the built-in mic)

3. **Restart Audacity** after starting `vita2mic-pc`.

4. Start streaming on the Vita (Cross), then record in Audacity.

If `pipewire` is missing from Audacity, install compatibility packages:

```bash
sudo dnf install pipewire-pulse pipewire-alsa
```

Then reboot or restart PipeWire and try again.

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
