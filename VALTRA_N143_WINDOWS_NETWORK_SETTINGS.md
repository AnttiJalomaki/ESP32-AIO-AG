# Valtra N143 Windows Known-Good Network Settings

This file is the clean settings reference. It intentionally does not include
troubleshooting history.

## AIO Ethernet Adapter

- Windows adapter name: `Ethernet 2`
- Description: `Realtek Gaming USB 2.5GbE Family Controller`
- MAC: `00-E0-4C-68-00-02`
- Expected link when connected to AIO: `Up`, `100 Mbps`
- Network profile: Public / unidentified network is acceptable
- DHCP: disabled
- Interface metric: `35`
- Default gateway: none
- DNS servers: none

Required IPv4 address:

- `192.168.178.1/24`
- Dotted subnet mask if Windows asks: `255.255.255.0`

Optional historical address:

- `192.168.137.1/24`
- Not required for AgOpenGPS.
- May be owned by a Wi-Fi Direct / hotspot virtual adapter after Windows reset.

## ESP32-AIO Box

- ESP32-AIO static IP: `192.168.178.126`
- ESP32-AIO MAC: `7c-df-a1-ec-0d-3c`
- Expected ping from tablet when box is powered:
  - `ping 192.168.178.126`

## AgOpenGPS / AgIO

- AgIO local UDP port: `9999`
- Autosteer/module UDP port: `8888`
- NTRIP/correction destination port: `2233`
- Expected AgIO subnet broadcast: `192.168.178.255`

Expected packet directions:

- ESP32-AIO GPS: `192.168.178.126:2233 -> 192.168.178.255:9999`
- ESP32-AIO module: `192.168.178.126:8888 -> 192.168.178.255:9999`
- Tablet scan/autosteer: `192.168.178.1:9999 -> 192.168.178.255:8888`
- Tablet corrections: `192.168.178.1:9999 -> 192.168.178.255:2233`

## Internet Interfaces

Internal cellular, when working:

- Adapter name: `Cellular`
- Device: `DW5821e Snapdragon X20 LTE`
- Purpose: internet and NTRIP
- Do not put a default gateway on `Ethernet 2`; internet should route through
  `Cellular` or temporary `Wi-Fi`.

Temporary fallback:

- Android hotspot over `Wi-Fi`
- Safe for RustDesk/Tailscale remote access while cellular is down

## Power Policy

- Sleep after AC/DC: `0`
- Hibernate after AC/DC: `0`
- Hibernation: disabled
- Critical battery level AC/DC: `20%`
- Critical battery action AC/DC: `Shut down`
- Low and critical battery notifications: off

