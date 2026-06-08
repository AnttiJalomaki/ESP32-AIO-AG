# Valtra N143 Windows Troubleshooting Diary - 2026-05-08

This file is the log/diary. Keep it separate from the clean recovery and
settings files.

## Initial Remote State

- SSH alias `dell7220` points to `100.122.1.51` as user `dell7`.
- Tailscale peer name appears as `dell7720`.
- The tablet repeatedly dropped internal cellular.
- Remote access was later restored through the farmer's Android hotspot.

## Evidence Collected

- Tablet model: Dell Latitude 7220 Rugged Extreme Tablet.
- Windows: Windows 11 Pro, 10.0.26100.
- WWAN device: `DW5821e Snapdragon X20 LTE`.
- Firmware string reported by modem:
  `T77W968.F1.0.0.5.2.GC.013045`

Failure evidence:

- `netsh mbn show readyinfo interface="Cellular"` reported `SIM not inserted`.
- `netsh mbn show connection interface="Cellular"` reported not connected.
- `Cellular` had only link-local `169.254.x.x`.
- Modem AT interface replied to `AT` and `ATI`.
- `AT+CPIN?` returned either:
  - `+CME ERROR: SIM failure`
  - later `+CME ERROR: SIM not inserted`

## Successful Temporary Recovery

At one point, modem reset with `AT+CFUN=1,1` recovered the modem:

- SIM became visible.
- Provider: Telia FI.
- Register state: Home.
- Data class: LTE.
- APN: `internet`.
- Cellular got a carrier IP and default gateway.

Later attempts with the same reset did not recover SIM detection.

## Power Policy Change

Changed tablet power policy:

- sleep disabled on AC and battery
- hibernation disabled
- critical battery level set to 20%
- critical action set to shutdown
- low/critical battery notifications disabled

Verified after reboot.

## Windows Network Reset

Manual Windows Network Reset was performed through RustDesk.

After reset:

- remote access returned through Android hotspot over Wi-Fi
- AIO Realtek adapter was renamed from `Ethernet 2` to `Ethernet`
- static IP was lost
- adapter had link-local address

Restored afterward:

- renamed back to `Ethernet 2`
- DHCP disabled
- `192.168.178.1/24` restored
- no gateway
- metric `35`

The optional `192.168.137.1/24` address was not restored to `Ethernet 2`
because Windows had placed it on a Wi-Fi Direct virtual adapter.

## DW5821e PnP / Driver Work

Tried:

- modem radio off/on
- `WwanSvc` restart
- DW5821e network function disable/enable
- USB broadband module disable/enable
- `pnputil /restart-device`
- `AT+CFUN=0`, `AT+CFUN=1`, `AT+CFUN=1,1`
- full DW5821e USB subtree remove and rescan
- reboot
- Windows Network Reset

After full PnP reset:

- modem rebuilt with a new Mobile Broadband GUID
- application AT port moved from `COM4` to `COM7`
- stale `QUSB_Fast_Enum_SN:3C12733F` appeared

Downloaded and installed Dell package:

- package: `RX8NT`
- version: `1.0.1.73 A23`
- SHA-256 verified:
  `8f4c87688ed0c3bfdb1b9ba14522ea9928ff52a3b259ead577739978e68cadc0`
- installer result: `SUCCESS`
- rebooted after install

Cleaned stale/unknown DW5821e device instances:

- old `SWD\MBFW` GUID
- old `SWD\RADIO` GUIDs
- stale `QUSB_Fast_Enum_SN:3C12733F`

After cleanup:

- current DW5821e device tree showed OK
- cellular still reported `SIM not inserted`

## Final State For The Day

- Use Android hotspot for internet.
- Tailscale/SSH remote access works over Wi-Fi/hotspot.
- `Ethernet 2` restored with `192.168.178.1/24`.
- Internal DW5821e modem still unusable.
- Stop field troubleshooting and resume later.

