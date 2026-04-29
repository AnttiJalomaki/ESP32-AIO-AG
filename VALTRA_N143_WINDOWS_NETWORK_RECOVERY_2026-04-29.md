# Valtra N143 Windows Network Recovery Note - 2026-04-29

This note captures the known-good Windows 11 network setup on the Dell tablet used with AgOpenGPS and the ESP32-AIO box. It is intentionally written as a recovery description, not as an export of Windows configuration files.

Do not store AgIO/NTRIP usernames or passwords in this repository. They remain in the tablet's local AgIO settings and are not included here.

## Physical Connections

- Dell tablet runs AgOpenGPS 6.8.4 and AgIO.
- The ESP32-AIO box is connected to the tablet in two ways:
  - Ethernet data path through the tablet's USB Ethernet adapter named `Ethernet 2`.
  - USB serial path as `COM8`, used for reset, firmware upload, and diagnostics. AgOpenGPS runtime GPS traffic does not use this serial port.
- The tablet's cellular modem provides internet for NTRIP/corrections.
- Wi-Fi is not part of the AIO link in the known-good state.

## Required AIO Ethernet Adapter

Windows adapter:

- Name: `Ethernet 2`
- Description: `Realtek Gaming USB 2.5GbE Family Controller`
- MAC: `00-E0-4C-68-00-02`
- Status when connected: `Up`
- Link speed when connected to the AIO side: `100 Mbps`
- Network profile: `Unidentified network`, `Public`
- DHCP: disabled
- Interface metric: `35`
- Default gateway: none
- DNS servers: none

IPv4 addresses currently present on `Ethernet 2`:

- Required AIO subnet address: `192.168.178.1/24`
- Extra Windows/ICS-style address also present: `192.168.137.1/24`

The `192.168.178.1/24` address is the important one for AgOpenGPS and the ESP32-AIO box. Do not put a default gateway on `Ethernet 2`; internet should stay on the cellular adapter.

## ESP32-AIO Network Identity

- ESP32-AIO static IP: `192.168.178.126`
- ESP32-AIO MAC: `7c-df-a1-ec-0d-3c`
- Expected ARP entry on the tablet:
  - `192.168.178.126 -> 7c-df-a1-ec-0d-3c`
- Expected ping when the box is alive:
  - `ping 192.168.178.126` replies in about `1-3 ms`

USB serial identity:

- Port: `COM8`
- Description: `USB Serial Device (COM8)`
- Hardware ID: `USB VID:PID=303A:1001 SER=7C:DF:A1:EC:0D:3C`

Opening `COM8` can reset the ESP32, so avoid opening the serial port while actively driving unless a reset is intended.

## AgOpenGPS / AgIO Runtime Ports

Observed running processes:

- `AgOpenGPS.exe`
- `AgIO.exe`

Known-good UDP binds on the tablet:

- AgIO listens on `0.0.0.0:9999`
- AgOpenGPS listens on loopback `127.0.0.1:15555`
- AgIO listens on loopback `127.0.0.1:17777`

AgIO settings of interest:

- UDP is enabled.
- AgIO local UDP port: `9999`
- Autosteer/module UDP port: `8888`
- NTRIP/correction UDP destination port: `2233`
- AgIO selected the AIO subnet as `192.168.178.255:8888` in the log.

Do not document or commit the NTRIP username/password. If AgIO/NTRIP needs to be rebuilt by hand, use the local tablet settings or the operator's credential store.

## Expected UDP Traffic

Healthy packet flow on `Ethernet 2`:

- ESP32-AIO GPS data to AgIO:
  - `192.168.178.126:2233 -> 192.168.178.255:9999`
  - Payload is NMEA, currently `$GNVTG` plus `$GNGGA` at about 10 Hz.
- ESP32-AIO autosteer/module traffic to AgIO:
  - `192.168.178.126:8888 -> 192.168.178.255:9999`
- ESP32-AIO diagnostics heartbeat:
  - `192.168.178.126:7777 -> 192.168.178.255:7777`
- Tablet AgIO scan/autosteer traffic to the AIO box:
  - `192.168.178.1:9999 -> 192.168.178.255:8888`
- Tablet AgIO NTRIP/correction traffic to the AIO box:
  - `192.168.178.1:9999 -> 192.168.178.255:2233`

Use `pktmon` for wire-level truth. PowerShell UDP listeners may miss broadcast packets even when packets are on the wire.

## Other Tablet Network Roles

Cellular adapter:

- Name: `Cellular`
- Description family: `DW5821e Snapdragon X20 LTE`
- Known-good state: `Up`
- IPv4 address observed: `10.16.250.170/30`
- Default route: through cellular gateway `10.16.250.169`
- DNS observed: `192.89.123.230`, `192.89.123.231`
- Purpose: internet access, including NTRIP.

Tailscale:

- Name: `Tailscale`
- IPv4 address observed: `100.122.1.51/32`
- Purpose: remote administration.
- Not required for local AIO UDP traffic.

Wi-Fi:

- Name: `Wi-Fi`
- Known-good state during capture: disconnected.
- Not required for local AIO UDP traffic.

WSL virtual Ethernet:

- Name: `vEthernet (WSL (Hyper-V firewall))`
- IPv4 address observed: `172.18.160.1/20`
- Not required for local AIO UDP traffic.

## Windows Firewall Expectations

The `Ethernet 2` profile is Public, so firewall rules must allow AgIO on Public networks.

Observed allow rules include inbound Public/Private rules for:

- `C:\Users\dell7\Documents\6.8.4\AgOpenGPS_6.8.4\AgIO.exe`
- `C:\Users\dell7\Documents\6.8.4\AgOpenGPS_6.8.4\AgDiag.exe`
- `C:\Users\dell7\Documents\6.8.4\AgOpenGPS_6.8.4\GPS_Out.exe`
- `C:\Users\dell7\Documents\6.8.4\AgOpenGPS_6.8.4\ModSim.exe`

If Windows asks after an update, allow AgIO on Public networks. If AgIO cannot receive AIO packets after a Windows update, check these firewall rules before reflashing or changing ESP32 firmware.

## Minimal Restore Checklist

If Windows resets the adapter, restore this first:

1. Make sure the USB Ethernet adapter is present and named `Ethernet 2`.
2. Disable DHCP on `Ethernet 2`.
3. Set `Ethernet 2` to static IPv4 `192.168.178.1/24`.
4. Leave default gateway blank on `Ethernet 2`.
5. Leave DNS blank on `Ethernet 2`.
6. Keep internet default route on `Cellular`, not on `Ethernet 2`.
7. Confirm `ping 192.168.178.126` replies.
8. Confirm `arp -a` shows `192.168.178.126` at MAC `7c-df-a1-ec-0d-3c`.
9. Start AgOpenGPS/AgIO and confirm AgIO reports UDP network on `192.168.178.255:8888`.
10. If AgIO does not receive packets, verify Windows firewall allows `AgIO.exe` on Public networks.

PowerShell restore commands, if needed from an elevated shell:

```powershell
Set-NetIPInterface -InterfaceAlias "Ethernet 2" -AddressFamily IPv4 -Dhcp Disabled
Set-DnsClientServerAddress -InterfaceAlias "Ethernet 2" -ResetServerAddresses

# Remove wrong addresses from Ethernet 2 before adding these if Windows created conflicts.
New-NetIPAddress -InterfaceAlias "Ethernet 2" -IPAddress 192.168.178.1 -PrefixLength 24

# Optional: recreate the extra address seen in the known-good state.
New-NetIPAddress -InterfaceAlias "Ethernet 2" -IPAddress 192.168.137.1 -PrefixLength 24
```

Do not add a gateway in those commands.

## Quick Packet Verification

```powershell
pktmon stop | Out-Null
pktmon filter remove
pktmon filter add -i 192.168.178.126
pktmon filter add -p 8888
pktmon filter add -p 9999
pktmon filter add -p 7777
pktmon filter add -p 2233

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$etl = Join-Path $env:TEMP "valtra-network-check-$stamp.etl"
$txt = Join-Path $env:TEMP "valtra-network-check-$stamp.txt"

pktmon start --capture --pkt-size 0 --file-name $etl
Start-Sleep -Seconds 15
pktmon stop
pktmon format $etl -o $txt | Out-Null

Select-String -Path $txt -Pattern '192\.168\.178\.126|8888|9999|7777|2233' | Select-Object -First 120
```

Good signs are packets from the ESP32-AIO to the tablet:

- `192.168.178.126.2233 > 192.168.178.255.9999`
- `192.168.178.126.8888 > 192.168.178.255.9999`
- `192.168.178.126.7777 > 192.168.178.255.7777`
