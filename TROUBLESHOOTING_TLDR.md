# Troubleshooting TLDR

Context: Dell tablet running AgOpenGPS/AgIO over RJ45 to ESP32-AIO box.

Current tractor setup: single GPS antenna only. Build should not require the heading GPS module.

## Current Evidence

- ESP32-AIO Ethernet identity seen by packet capture:
  - IP: `192.168.178.126`
  - MAC: `7C-DF-A1-EC-0D-3C`
- Tablet Ethernet:
  - Adapter: `Ethernet 2`, Realtek USB 2.5GbE
  - IPs: `192.168.178.1/24` and `192.168.137.1/24`
  - Link: `100 Mbps`
  - Windows adapter errors/discards: `0`
- AgIO listens on UDP `9999`.
- ESP sends GPS/steer traffic to `192.168.178.255:9999`.
- Tablet sends RTCM/corrections to ESP on UDP `2233`.
- At `2026-04-29 11:52:38`, AgOpenGPS logged `No GPS Warning - Lost GPS`.
- Packet capture showed ESP stopped sending UDP from about `11:52:33.978` to `11:52:51.283`, gap about `17.3 s`.
- During that gap, tablet continued transmitting UDP to the ESP.

## Root-Cause Direction

Most likely fault is ESP32-AIO side, not caster, AgOpenGPS, firewall, or Dell Ethernet receive path.

Need to separate:

- ESP reboot/brownout/watchdog/crash: uptime resets across gap.
- Firmware/network task stall: uptime continues but UDP output stops.
- W6100/Ethernet stack stall: ESP alive but Ethernet TX/RX pauses.

## Firmware Notes

Local repo: `C:\Users\dell7\Documents\ESP32-AIO-AG`

- Branch: `dual-gps`
- HEAD: `3d38434f6d25873bafc517b95a367758e03b456c`
- Local branch matches `AnttiJalomaki/ESP32-AIO-AG` `dual-gps`.
- Friend upstream `Xyntexx/ESP32-AIO-AG` `dual-gps` is older: `86b1724`.
- Worktree was clean when checked.
- Existing build output: `.pio/build/esp32-s3/firmware.bin`, mtime `2025-05-14 22:12:05`.
- Firmware binary contains build date string: `May 14 2025 19:59:07`.
- HEAD commit time is `2025-05-14 23:05:14 +0300`, so the existing binary predates the final local commit. It may be close, but cannot prove exact match.

Important code observations:

- `src/core/main.cpp` has `//initUDPLogging();`, so no UDP logs on `255.255.255.255:7777` are expected from current source.
- `src/network/udp.cpp` `getIP()` uses `WiFi.localIP()` even though networking is W6100 Ethernet. Likely should use `ETH.localIP()`.
- Current local branch defines `GPS_HEADING true`; upstream Xyntexx now makes heading GPS build-flag selectable with default `GPS_HEADING=0`. This is relevant for the tractor because it is currently single-GPS.
- GPS and heading tasks run at priority `10` with `1 ms` loops.
- `src/autosteer/udp_io.cpp` logs every steer response via `debugf`, which should be removed or compiled out for field use.

## Best Next Firmware Instrumentation

Add a 1 Hz UDP heartbeat on port `7777`:

- `millis()`
- `esp_reset_reason()`
- free heap / minimum free heap
- task stack high-water marks
- counters for GPS bytes received, UDP GPS sends, correction packets received, W6100 link status
- monotonic sequence number

If heartbeat `millis()` resets during the dropout: reboot/power/watchdog.
If heartbeat continues while GPS packets stop: firmware path or GPS serial path is stalling.
If heartbeat also stops but uptime continues after: network/W6100/task starvation.
