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

### Targeted DW5821e Modem Recovery

On 2026-05-08, Windows 11 dropped the internal DW5821e modem after
Modern Standby / hibernate activity. A full Windows network reset was not
needed and should be avoided because it removes the AgOpenGPS Ethernet
adapter setup above.

Observed failure state:

- `netsh mbn show readyinfo interface="Cellular"` reported `SIM not inserted`.
- `netsh mbn show connection interface="Cellular"` reported `Register State: Unknown`.
- `Cellular` had only a link-local `169.254.x.x` IPv4 address and no cellular default route.
- The modem AT interface on `COM4` answered `AT`, but `AT+CPIN?` returned `+CME ERROR: SIM failure`.

The targeted recovery that restored SIM detection and LTE service was an
AT function reset of the modem:

```powershell
$port = [System.IO.Ports.SerialPort]::new('COM4', 115200, 'None', 8, 'One')
$port.ReadTimeout = 1500
$port.WriteTimeout = 1500
$port.Open()
$port.Write("AT+CFUN=1,1`r")
Start-Sleep -Milliseconds 2000
$port.Close()

# Wait about 60 seconds for the modem to re-enumerate, then verify:
netsh mbn show readyinfo interface="Cellular"
netsh mbn show signal interface="Cellular"
netsh mbn show connection interface="Cellular"
Get-NetIPConfiguration -InterfaceAlias "Cellular"
```

Expected good signs after recovery:

- Ready state shows the SIM initialized, not `SIM not inserted`.
- Connection state is `Connected`.
- Register state is `Home`.
- Provider data class is `LTE`.
- APN is `internet`.
- `Cellular` has a carrier IPv4 address and a default gateway.

If this command is run over Tailscale while cellular is the only internet
path, expect the SSH session to drop until the modem reconnects. If Wi-Fi is
available, keep Wi-Fi connected while running the recovery.

If the modem still reports `SIM not inserted` or `+CME ERROR: SIM failure`
after this reset, do not use Windows network reset as the next step. Reboot
the tablet. If it still fails after reboot, power-cycle/reseat the SIM/modem
instead.

Observed on 2026-05-08 after a Windows restart:

- The power policy below survived reboot.
- `Ethernet 2` kept `192.168.178.1/24` and `192.168.137.1/24`.
- The DW5821e still reported `SIM not inserted`.
- `AT+CPIN?` on `COM4` returned `+CME ERROR: SIM not inserted`.
- Cellular had only `169.254.29.101` and no default gateway.

This points to the modem/SIM side, not the AgOpenGPS Ethernet settings.

Additional remote recovery attempt on 2026-05-08:

```powershell
pnputil /remove-device "USB\VID_413C&PID_81D7\0123456789ABCDEF" /subtree
pnputil /scan-devices
shutdown /r /t 0 /f
```

Result:

- Windows removed the DW5821e subtree and required reboot.
- After reboot, the modem rebuilt with a new Mobile Broadband GUID.
- Application AT port moved from `COM4` to `COM7`.
- `Ethernet 2` was still intact.
- `Cellular` still had only a link-local address and no default gateway.
- `netsh mbn show readyinfo interface="Cellular"` still reported `SIM not inserted`.
- `AT+CPIN?` on `COM7` returned `+CME ERROR: SIM not inserted`.
- `netsh mbn set slotmapping` failed with `error 0x32`.

If hands-on SIM/modem power-cycling is not available and the SIM is known to
be correctly seated, Windows Network Reset is the next software-side fallback.
It is invasive, so use the manual values below to restore the AIO network
afterward.

### Manual Windows Network Reset Path

Do not add startup scripts or watchdog automation for this tablet. If Windows
Network Reset is used, do it manually through RustDesk while the farmer keeps
the Android hotspot available.

Expected disruption:

- RustDesk, SSH, and Tailscale may disconnect during the reset/reboot.
- The farmer may need to reconnect Windows Wi-Fi to the Android hotspot.
- Windows may recreate network adapters and reset adapter names/profiles.
- Recheck the AgOpenGPS Ethernet adapter before field use.

Manual values to restore after reset:

- AIO adapter name: `Ethernet 2`
- AIO adapter description: `Realtek Gaming USB 2.5GbE Family Controller`
- AIO adapter MAC: `00-E0-4C-68-00-02`
- Required static IPv4: `192.168.178.1/24`
- Subnet mask if Windows asks for dotted mask: `255.255.255.0`
- Extra known-good IPv4 also previously present: `192.168.137.1/24`
- Default gateway on `Ethernet 2`: blank / none
- DNS servers on `Ethernet 2`: blank / none
- Interface metric: `35`, if Windows exposes it
- ESP32-AIO target IP: `192.168.178.126`
- ESP32-AIO expected MAC: `7c-df-a1-ec-0d-3c`

After reset, confirm:

- `Ethernet 2` has `192.168.178.1/24`.
- `Ethernet 2` has no default gateway.
- Internet default route is on `Cellular` when the modem recovers, or on
  `Wi-Fi` while using the Android hotspot.
- `ping 192.168.178.126` replies when the AIO box is powered.
- AgIO still has a firewall allow rule on Public networks.

Observed after a manual Windows Network Reset on 2026-05-08:

- Remote access was restored through the farmer's Android hotspot over Wi-Fi.
- Windows renamed the AIO adapter from `Ethernet 2` to `Ethernet`.
- Windows removed the AIO static IP and left the adapter at a link-local
  address.
- The AIO adapter was manually renamed back to `Ethernet 2`.
- `Ethernet 2` was restored to:
  - DHCP disabled
  - static IPv4 `192.168.178.1/24`
  - no default gateway
  - interface metric `35`
- `192.168.137.1/24` was not restored to `Ethernet 2` because Windows had
  placed it on a Wi-Fi Direct virtual adapter after the hotspot/reset path.
  This is not the critical AIO subnet; `192.168.178.1/24` is the required
  address for AgOpenGPS and the ESP32-AIO box.
- The DW5821e still reported `SIM not inserted`.

Additional software recovery performed after the manual Windows Network Reset:

- Downloaded Dell Wireless 5821e / Qualcomm Snapdragon X20 LTE firmware and
  GNSS driver package `RX8NT`, version `1.0.1.73 A23`, from Dell.
- Verified SHA-256:
  `8f4c87688ed0c3bfdb1b9ba14522ea9928ff52a3b259ead577739978e68cadc0`
- Installed the package successfully; installer log reported `Result:
  SUCCESS`.
- Rebooted Windows after installation.
- Removed stale unknown DW5821e device instances from older Mobile Broadband
  GUIDs and removed the stale `QUSB_Fast_Enum_SN:3C12733F` entry.
- After cleanup, only the current DW5821e device tree remained and all current
  DW5821e devices showed `OK` in Device Manager / PnP.
- Cellular still reported `SIM not inserted`, with only a link-local cellular
  IP and no cellular default gateway.

Stopping point on 2026-05-08:

- Continue farming using the Android hotspot for internet.
- Tailscale/SSH remote access is available over Wi-Fi/hotspot.
- `Ethernet 2` has the required AgOpenGPS IP `192.168.178.1/24`.
- Internal DW5821e cellular remains down with `SIM not inserted`.
- Do not spend more field time on this during active work.
- Resume later in a better maintenance window.

### Tablet Power Policy

This tablet is dedicated to AgOpenGPS and should not enter Windows sleep or
hibernate. Modern Standby / hibernate activity has been associated with the
DW5821e losing SIM detection.

Applied policy on 2026-05-08:

- Sleep after: `0` seconds on AC and DC.
- Hibernate after: `0` seconds on AC and DC.
- Hibernation: disabled with `powercfg /hibernate off`.
- Critical battery level: `20%` on AC and DC.
- Critical battery action: `Shut down` on AC and DC.
- Low and critical battery notifications: off.

PowerShell commands:

```powershell
powercfg /setacvalueindex SCHEME_CURRENT SUB_SLEEP STANDBYIDLE 0
powercfg /setdcvalueindex SCHEME_CURRENT SUB_SLEEP STANDBYIDLE 0
powercfg /setacvalueindex SCHEME_CURRENT SUB_SLEEP HIBERNATEIDLE 0
powercfg /setdcvalueindex SCHEME_CURRENT SUB_SLEEP HIBERNATEIDLE 0
powercfg /setacvalueindex SCHEME_CURRENT SUB_BATTERY BATLEVELCRIT 20
powercfg /setdcvalueindex SCHEME_CURRENT SUB_BATTERY BATLEVELCRIT 20
powercfg /setacvalueindex SCHEME_CURRENT SUB_BATTERY BATACTIONCRIT 3
powercfg /setdcvalueindex SCHEME_CURRENT SUB_BATTERY BATACTIONCRIT 3
powercfg /setacvalueindex SCHEME_CURRENT SUB_BATTERY BATFLAGSLOW 0
powercfg /setdcvalueindex SCHEME_CURRENT SUB_BATTERY BATFLAGSLOW 0
powercfg /setacvalueindex SCHEME_CURRENT SUB_BATTERY BATFLAGSCRIT 0
powercfg /setdcvalueindex SCHEME_CURRENT SUB_BATTERY BATFLAGSCRIT 0
powercfg /hibernate off
powercfg /setactive SCHEME_CURRENT
```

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
