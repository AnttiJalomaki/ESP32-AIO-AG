# Valtra N143 Windows Tablet Handover - 2026-05-08

Tablet: Dell Latitude 7220 Rugged Extreme Tablet, Windows 11 Pro.

## Current Working State

- Remote access is currently through the farmer's Android hotspot over Wi-Fi.
- Tailscale/SSH is reachable while the Android hotspot is connected.
- Internal DW5821e cellular modem is not usable right now.
- Cellular failure state: Windows and the modem report `SIM not inserted`.
- Do not spend active farming time trying more modem recovery unless remote access
  through the Android hotspot is stable.

## AgOpenGPS Network State

- The ESP32-AIO Ethernet adapter has been restored after Windows Network Reset.
- Adapter name: `Ethernet 2`
- Required IP on `Ethernet 2`: `192.168.178.1/24`
- DHCP on `Ethernet 2`: disabled
- Default gateway on `Ethernet 2`: none
- Interface metric on `Ethernet 2`: `35`

The optional old `192.168.137.1/24` address was not restored to `Ethernet 2`
because Windows placed it on a Wi-Fi Direct virtual adapter after hotspot/reset
use. The required AIO subnet is `192.168.178.1/24`.

## Power Policy

- Sleep disabled on AC and battery.
- Hibernate disabled.
- Critical battery level is `20%`.
- Critical battery action is `Shut down`.
- Low and critical battery notifications are off.

## What Was Tried

- Targeted modem AT reset.
- Windows reboot.
- DW5821e PnP remove/rescan and reboot.
- Manual Windows Network Reset through RustDesk.
- Restored `Ethernet 2` static AgOpenGPS IP afterward.
- Downloaded Dell official DW5821e package `RX8NT`, version `1.0.1.73 A23`.
- Verified SHA-256:
  `8f4c87688ed0c3bfdb1b9ba14522ea9928ff52a3b259ead577739978e68cadc0`
- Installed the package successfully and rebooted.
- Removed stale unknown DW5821e/QUSB device instances.

## Stopping Point

- Keep farming using the Android hotspot.
- Internal cellular remains down.
- Next session should start by reading:
  - `VALTRA_N143_WINDOWS_NETWORK_SETTINGS.md`
  - `VALTRA_N143_WINDOWS_RECOVERY_PLAYBOOK.md`
  - `VALTRA_N143_WINDOWS_TROUBLESHOOTING_DIARY_2026-05-08.md`

