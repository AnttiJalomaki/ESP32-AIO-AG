# Valtra N143 Windows Recovery Playbook

This file is the clean recovery procedure. It intentionally avoids diary/log
details and does not install watchdog scripts.

## Rule 1: Preserve Remote Access

If cellular is down, keep the farmer's Android hotspot connected before doing
anything disruptive.

Do not rely on the internal modem for remote access during recovery.

## Check Current State

Run from an elevated PowerShell or via SSH:

```powershell
netsh mbn show readyinfo interface="Cellular"
netsh mbn show signal interface="Cellular"
netsh mbn show connection interface="Cellular"
Get-NetIPConfiguration
```

Good cellular signs:

- SIM initialized, not `SIM not inserted`
- Register state: `Home`
- Data class: `LTE`
- APN: `internet`
- `Cellular` has carrier IPv4 and a default gateway

Bad cellular signs seen on 2026-05-08:

- `SIM not inserted`
- `AT+CPIN?` returns `+CME ERROR: SIM not inserted`
- `Cellular` has only `169.254.x.x`
- no cellular default gateway

## Targeted Modem Reset

Find the DW5821e application port:

```powershell
Get-PnpDevice -Class Ports | Where-Object FriendlyName -match 'DW5821e'
```

The application interface was originally `COM4` and later moved to `COM7`
after PnP reset. Use the current `DW5821e Snapdragon X20 LTE Application
Interface` port.

Example using `COM7`:

```powershell
$port = [System.IO.Ports.SerialPort]::new('COM7', 115200, 'None', 8, 'One')
$port.ReadTimeout = 1500
$port.WriteTimeout = 1500
$port.DtrEnable = $true
$port.RtsEnable = $true
$port.Open()
$port.Write("AT+CFUN=1,1`r")
Start-Sleep -Milliseconds 2000
$port.Close()
```

Wait about 60-90 seconds, then recheck cellular state.

## Windows Network Reset Recovery

Use Windows Network Reset only when remote access through Android hotspot is
available and the operator accepts a reboot/disconnect.

After Network Reset, restore the AIO adapter manually:

- Rename Realtek adapter to `Ethernet 2` if Windows renamed it.
- Disable DHCP on `Ethernet 2`.
- Set static IPv4 `192.168.178.1/24`.
- Leave gateway blank.
- Leave DNS blank.
- Set metric `35` if available.

Manual verification:

```powershell
Get-NetIPConfiguration -InterfaceAlias "Ethernet 2"
Get-NetIPInterface -InterfaceAlias "Ethernet 2" -AddressFamily IPv4
```

Required result:

- `Ethernet 2` has `192.168.178.1`
- DHCP disabled
- no default gateway
- metric `35`

## Dell DW5821e Driver/Firmware Package

Official Dell package used on 2026-05-08:

- Driver ID: `RX8NT`
- Version: `1.0.1.73 A23`
- File: `Dell-Wireless-5821e-Qualcomm-Snapdragon-X20-LTE-Firmware_RX8NT_WIN_1.0.1.73_A23.EXE`
- SHA-256:
  `8f4c87688ed0c3bfdb1b9ba14522ea9928ff52a3b259ead577739978e68cadc0`

It installed successfully on 2026-05-08 but did not restore SIM detection.

## When To Stop

Stop remote recovery and keep farming if:

- Android hotspot works
- Tailscale/RustDesk works over hotspot
- `Ethernet 2` has `192.168.178.1/24`
- internal cellular still reports `SIM not inserted`

Resume later during a maintenance window.

