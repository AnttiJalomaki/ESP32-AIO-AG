# Valtra N143 ESP32-AIO Session Handover - 2026-04-29

This handover is for continuing from the Dell tablet under `C:\Users\dell7\Documents` after moving the ESP32 USB cable to the tablet PC.

## Current Stop Point

The active debugging session was stopped intentionally because the USB cable is being moved to the Dell tablet.

Do not assume the final post-hotfix verification has been completed. The last completed action was flashing the hotfixed firmware from the Linux machine; the requested readback/capture verification after that flash was not finished.

## Important State

- ESP32-AIO static IP: `192.168.178.126`.
- ESP32-AIO MAC: `7c-df-a1-ec-0d-3c`.
- Dell Ethernet adapter: `Ethernet 2`, `192.168.178.1/24`, link up at `100 Mbps`.
- AgIO listens on UDP `0.0.0.0:9999`.
- AgIO sends module scan/autosteer traffic to UDP `8888`.
- AgIO sends RTCM/correction traffic to UDP `2233`.
- Firmware UDP diagnostics use port `7777`.
- PowerShell SSH from another machine: `ssh dell7220`.

## Firmware Backup

A full 8 MB raw flash backup was taken before flashing.

Backup file on the Linux machine:

`/home/antti/code/public/n143/ESP32-AIO-AG-ValtraN143-patch/backups/valtra-n143-esp32s3-20260429-173037-8mb.bin`

Backup copy on the Dell tablet:

`C:\Users\dell7\Documents\ESP32-AIO-AG-backups\valtra-n143-esp32s3-20260429-173037-8mb.bin`

Backup size: `8,388,608 bytes`

Backup SHA-256:

`f785477e9d4d439e77a102ed7dc5fe32513c099b74daa1dc99439c1259dbc7be`

If the backup is needed from Windows, copy it from the Linux machine first. Do not overwrite the box from a partial or wrong-size backup.

## What Was Flashed

Initial patched firmware was flashed and app-region readback matched the built image.

Then AgOpenGPS appeared to not connect. Investigation showed:

- The ESP32 did answer ping/ARP after a clean reset.
- `pktmon` on the Dell saw ESP32 autosteer/module packets:
  - `192.168.178.126:8888 -> 192.168.178.255:9999`
- `pktmon` also saw heartbeat packets:
  - `192.168.178.126:7777 -> 192.168.178.255:7777`
- A normal PowerShell `UdpClient` listener did not receive the `7777` broadcasts, but `pktmon` saw them on the wire. Trust `pktmon` for wire-level truth.
- The likely regression was GPS forwarding: the patch had changed GPS serial forwarding to wait for newline-terminated NMEA sentences. That appeared to prevent AgOpenGPS from receiving GPS data.

A hotfix was made in the Linux workspace:

`/home/antti/code/public/n143/ESP32-AIO-AG-ValtraN143-patch/src/gps/gps_module.cpp`

The hotfix restores chunk forwarding from GPS UART to UDP, while keeping the 256-byte buffer cap. The relevant function should look like this:

```cpp
void handler() {
    // Check if there's data coming from the serial port
    if (gpsConnected && udp_send_func != nullptr) {
        while (GPSSerial.available() && buffer_pos < static_cast<int>(buffer_size)) {
            char c = GPSSerial.read();
            buffer[buffer_pos++] = c;
        }

        if (buffer_pos > 0) {
            udp_send_func(buffer, buffer_pos);
            buffer_pos = 0;
        }
    }
}
```

Hotfix build result from Linux: `SUCCESS`.

Hotfix upload result from Linux: OpenOCD `Verify OK` for all programmed regions.

Hotfix firmware size: `842,976 bytes`

Hotfix firmware SHA-256:

`b1a908cc2dafcfd8db6f56f46e597b76eb5531246cf55c2a29150da796337820`

Important: rebuild and reflash from the Dell only after the GitHub update below has been pulled into `C:\Users\dell7\Documents\ESP32-AIO-AG`, or after confirming `src\gps\gps_module.cpp` contains the hotfix above.

## GitHub Update On Dell Tablet

Use the normal repo on the Dell tablet:

```powershell
cd C:\Users\dell7\Documents\ESP32-AIO-AG
git fetch origin
git checkout dual-gps
git pull --ff-only origin dual-gps
```

The older patch worktree folder can be kept for reference, but build and flash from `C:\Users\dell7\Documents\ESP32-AIO-AG` after this pull.

## Continue From Dell Tablet

Open PowerShell on the Dell tablet, or connect over SSH:

```powershell
ssh dell7220
```

Go to the project folder:

```powershell
cd C:\Users\dell7\Documents\ESP32-AIO-AG
```

After moving the USB cable, confirm the ESP32 serial port:

```powershell
& C:\Users\dell7\.platformio\penv\Scripts\platformio.exe device list
```

If the box does not appear in AgIO after moving the cable, first do a clean reset/power cycle of the ESP32-AIO and wait 30-45 seconds before judging the result. The GPS probe at boot can take several seconds.

Check IP reachability:

```powershell
Test-Connection 192.168.178.126 -Count 2
arp -a | Select-String 192.168.178.126
```

Expected ARP MAC:

`7c-df-a1-ec-0d-3c`

## Packet Verification With pktmon

Use `pktmon` because normal PowerShell UDP listeners may not receive broadcast packets even when they are visible on the wire.

```powershell
pktmon filter remove
pktmon filter add -i 192.168.178.126
pktmon filter add -p 8888
pktmon filter add -p 9999
pktmon filter add -p 7777
pktmon filter add -p 2233

$etl = Join-Path $env:TEMP 'valtra-pktmon-after-usb-move.etl'
$txt = Join-Path $env:TEMP 'valtra-pktmon-after-usb-move.txt'
Remove-Item -Force $etl,$txt -ErrorAction SilentlyContinue

pktmon start --capture --pkt-size 0 --file-name $etl
Start-Sleep -Seconds 15
pktmon stop
pktmon format $etl -o $txt | Out-Null
Select-String -Path $txt -Pattern '192\.168\.178\.126|8888|9999|7777|2233' | Select-Object -First 160
```

Good signs:

- Autosteer/module traffic from ESP32:
  - `192.168.178.126.8888 > 192.168.178.255.9999`
- Diagnostic heartbeat from ESP32:
  - `192.168.178.126.7777 > 192.168.178.255.7777`
- GPS data from ESP32 after the hotfix:
  - likely `192.168.178.126.2233 > 192.168.178.255.9999`

If autosteer and heartbeat packets are present but AgOpenGPS still shows no GPS, focus on whether GPS packets from `192.168.178.126` to UDP `9999` are present. If not, the GPS serial/module path is still the likely issue.

## AgIO / AgOpenGPS Observations

AgIO log path:

`C:\Users\dell7\Documents\AgOpenGPS\Logs\AgIO_Events_Log.txt`

AgOpenGPS log path:

`C:\Users\dell7\Documents\AgOpenGPS\Logs\AgOpenGPS_Events_Log.txt`

Recent logs showed AgIO selecting:

`UDP Network is connected: 192.168.178.255:8888`

There was one AgIO log entry:

`Socket Bind Error Scan UDP ... The requested address is not valid in its context`

But later AgIO restarted and again reported UDP network on `192.168.178.255:8888`.

## Do Not Lose These Points

- The AIO box is not dead: it answers ping/ARP after reset and emits UDP packets seen by `pktmon`.
- The firmware backup exists and should be preserved.
- The latest flashed firmware is the hotfix build with SHA-256 `b1a908cc2dafcfd8db6f56f46e597b76eb5531246cf55c2a29150da796337820`.
- Final verification after the hotfix flash was interrupted by the planned USB move. Continue by verifying packets from the Dell tablet after the cable move.
