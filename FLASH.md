# FLASH

## Tools

If working from another machine, open a PowerShell SSH session to the Dell Windows tablet first:

```powershell
ssh dell7220
```

PlatformIO is installed here:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" --version
```

Detected: PlatformIO Core `6.1.18`, with `tool-esptoolpy` and `tool-openocd-esp32` installed for `esp32-s3`.

`pio` is not on PATH, and default `python -m platformio` does not work.

## Current USB State

No ESP32-S3 USB/JTAG/serial device was detected.

`pio device list` only showed Dell LTE modem COM ports (`COM4`-`COM7`) and `COM1`. Do not flash those.

Connect the ESP32 USB port to the tablet before flashing.

## Check Device

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" device list
```

Look for ESP32-S3 / USB JTAG / USB CDC / VID `303A`.

## Build

Current tractor setup is single GPS antenna. Use `esp32-s3` unless we intentionally re-enable heading GPS.

```powershell
cd "$env:USERPROFILE\Documents\ESP32-AIO-AG"
git fetch origin
git checkout dual-gps
git pull --ff-only origin dual-gps
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32-s3
```

## Flash

```powershell
cd "$env:USERPROFILE\Documents\ESP32-AIO-AG"
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32-s3 -t upload
```

Project uses `upload_protocol = esp-builtin` in `platformio.ini`.

## Repo State To Match

GitHub source to match before building or flashing:

```text
branch: dual-gps
remote: https://github.com/AnttiJalomaki/ESP32-AIO-AG.git
firmware version: 0.0.2-valtra-n143-single-gps
```

The current Valtra N143 firmware build disables heading GPS with `GPS_HEADING=0` and forwards GPS UART data to AgIO in bounded chunks.
