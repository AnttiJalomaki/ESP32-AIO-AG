# Valtra N143 Windows Tablet Notes

These files document the Dell Latitude 7220 Rugged Extreme Tablet used for
AgOpenGPS.

Open files in this order:

1. `VALTRA_N143_WINDOWS_HANDOVER_2026-05-08.md`
   - Current state and where the previous session stopped.
2. `VALTRA_N143_WINDOWS_NETWORK_SETTINGS.md`
   - Clean known-good network settings for AgOpenGPS and the ESP32-AIO box.
3. `VALTRA_N143_WINDOWS_RECOVERY_PLAYBOOK.md`
   - Manual recovery steps. No watchdog scripts or startup automation.
4. `VALTRA_N143_WINDOWS_TROUBLESHOOTING_DIARY_2026-05-08.md`
   - Log of what was tried and what happened.

Current important status:

- Use the farmer's Android hotspot for internet and remote access.
- Internal DW5821e cellular modem still reports `SIM not inserted`.
- `Ethernet 2` should keep `192.168.178.1/24` for AgOpenGPS.
- Do not use Windows Network Reset casually. If used, restore `Ethernet 2`
  from the settings file afterward.

