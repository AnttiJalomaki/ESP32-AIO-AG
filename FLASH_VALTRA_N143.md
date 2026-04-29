# Valtra N143 ESP32-AIO Flash Note

Project folder after pulling the GitHub update:

`C:\Users\dell7\Documents\ESP32-AIO-AG`

Published branch:

`AnttiJalomaki/ESP32-AIO-AG` branch `dual-gps`

Built firmware:

`C:\Users\dell7\Documents\ESP32-AIO-AG\.pio\build\esp32-s3\firmware.bin`

## Why this patch

The tractor currently uses one GPS antenna. The previous local firmware build was still configured as a dual-GPS heading build.

Packet capture on the Dell tablet showed the ESP32-AIO stopped sending all UDP packets for about 17 seconds while AgOpenGPS raised `No GPS Warning - Lost GPS`. The Dell Ethernet link did not drop and AgIO/caster/base looked healthy, so this patch focuses on ESP32-side firmware visibility and removes dual-GPS work from the active build.

## Changes included

- Builds the `esp32-s3` environment with `GPS_HEADING=0`.
- Sets firmware version to `0.0.2-valtra-n143-single-gps`.
- Enables UDP logs on port `7777`.
- Adds one-second heartbeat diagnostics with reset reason, heap, Ethernet link state, IP, UDP TX/RX counters, and TX failures.
- Forwards GPS UART data to AgIO in bounded chunks with a 256-byte cap.
- Reverts the tested newline-only GPS forwarding change because it prevented AgOpenGPS from seeing GPS data on this setup.
- Uses `ETH.localIP()` for Ethernet IP reporting instead of `WiFi.localIP()`.
- Removes a high-rate autosteer response debug line.
- Logs task/UDP initialization failures and warns if task stack margin gets low.

## Backup Copy

The original full raw flash backup was copied from this Fedora laptop to the Dell tablet:

`C:\Users\dell7\Documents\ESP32-AIO-AG-backups\valtra-n143-esp32s3-20260429-173037-8mb.bin`

Backup SHA-256:

`f785477e9d4d439e77a102ed7dc5fe32513c099b74daa1dc99439c1259dbc7be`

## Build

If working from another machine, open a PowerShell SSH session to the Dell Windows tablet first:

```powershell
ssh dell7220
```

```powershell
cd C:\Users\dell7\Documents\ESP32-AIO-AG
git fetch origin
git checkout dual-gps
git pull --ff-only origin dual-gps
$env:PYTHONUTF8='1'
& C:\Users\dell7\.platformio\penv\Scripts\platformio.exe run -e esp32-s3
```

Build result on this tablet: `SUCCESS`.

## Flash

If working from another machine, use the same PowerShell SSH session to Windows:

```powershell
ssh dell7220
```

No ESP32 USB/JTAG serial device was visible during investigation. Connect the ESP32-AIO programming USB cable first, then identify the port:

```powershell
& C:\Users\dell7\.platformio\penv\Scripts\platformio.exe device list
```

Then flash, replacing `COMx` with the ESP32 port:

```powershell
cd C:\Users\dell7\Documents\ESP32-AIO-AG
$env:PYTHONUTF8='1'
& C:\Users\dell7\.platformio\penv\Scripts\platformio.exe run -e esp32-s3 -t upload --upload-port COMx
```

## Verify after flash

Listen for ESP32 firmware logs:

```powershell
$client = [System.Net.Sockets.UdpClient]::new(7777)
while ($true) {
  $remote = [System.Net.IPEndPoint]::new([System.Net.IPAddress]::Any, 0)
  $bytes = $client.Receive([ref]$remote)
  [Text.Encoding]::UTF8.GetString($bytes)
}
```

Expected heartbeat once per second:

```text
HB seq=... ms=... reset=... heap=... minHeap=... link=1 ip=192.168.178.126 gpsTx=... corrRx=... steerTx=... steerRx=... txFail=0
```

If AgOpenGPS loses GPS again:

- If heartbeat/logs also stop, suspect ESP32 reset, firmware stall, W6100 Ethernet lockup, or ESP32-AIO power issue.
- If heartbeat continues and `link=1`, check whether `gpsTx` stops incrementing. If it does, suspect GPS serial input or u-blox module side.
- If heartbeat continues and `txFail` rises, suspect Ethernet/UDP send path.
- If `corrRx` stops but `gpsTx` continues, the GPS loss is not caused by missing RTCM corrections.
