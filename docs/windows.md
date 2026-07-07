# Windows — Vita2MIC setup

Vita2MIC writes audio to a virtual cable via WASAPI. You need a loopback driver installed.

## Install virtual cable

1. Download [VB-Cable](https://vb-audio.com/Cable/) (donationware).
2. Install and reboot if prompted.
3. You should see **CABLE Input** (playback) and **CABLE Output** (recording) in Sound settings.

## Run receiver

```powershell
vita2mic-pc.exe --port 9011 --device "CABLE Input"
```

The receiver auto-detects devices whose name contains `CABLE Input`, `VB-Audio`, or `Virtual`.

## Select as microphone

In Discord, OBS, Zoom, etc., set the input device to **CABLE Output**.

## Firewall

Allow **vita2mic-pc.exe** through Windows Firewall for UDP port **9011**.

## Alternative drivers

- [Virtual Audio Driver](https://github.com/VirtualDrivers/Virtual-Audio-Driver) (open source)
