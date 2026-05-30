# Testing

Testing verifies that audit commands are read-only and that enforcement
commands behave predictably on an isolated Windows test machine.

## Static checks

Run these checks from the repository root:

```powershell
rg -n "XP|2003|CH_|CingHoo|USBFirewall|simple_encript|SetDrvSignPolicy|LUOJI|mssccprj|vssver2" . --glob "!docs/testing.md" --glob "!*.vcxproj"
rg -n "[\p{Han}]" . --glob "!docs/testing.md"
```

The expected result is no matches in source and project files.

## User-mode tests

Run these commands:

```powershell
UsbStorageControlCli.exe audit
UsbStorageControlCli.exe list
UsbStorageControlCli.exe policy get
```

The commands must not modify registry values or install services.

Run these commands from an elevated prompt:

```powershell
UsbStorageControlCli.exe policy set allow
UsbStorageControlCli.exe policy set read-only
UsbStorageControlCli.exe policy set deny
UsbStorageControlCli.exe whitelist add allow "USBSTOR\TEST"
UsbStorageControlCli.exe whitelist remove "USBSTOR\TEST"
```

The commands must update only `HKLM\SOFTWARE\UsbStorageControl`.

## Driver tests

Run driver tests only on an isolated test machine.

1. Install the test-signed driver package.
2. Verify that `UsbStorageControl` appears as an installed service.
3. Insert a USB storage device.
4. Set `allow`, `read-only`, and `deny` policies.
5. Verify read and write behavior for each policy.
6. Uninstall the package.
7. Verify that the storage stack returns to its previous filter state.

## Failure-mode tests

Exercise these failure cases before release:

- Remove the policy key and verify the driver defaults to `allow`.
- Set an invalid global policy and verify the driver defaults to `allow`.
- Remove the USB device during active reads and writes.
- Reboot with the driver installed.
- Uninstall after a failed install attempt.
