# Risk model

`UsbStorageControl` contains kernel-mode enforcement code. Validate driver
changes on an isolated machine before using them on a workstation.

## High-risk areas

These areas require focused validation:

- Filter registration can affect the USB storage stack.
- Blocking write requests can cause application errors and data loss if policy
  is wrong.
- Kernel bugs can crash the machine.
- Driver install and uninstall flows must restore the previous filter state.
- Driver signing must follow Microsoft requirements.

## Exclusions

The project excludes these behaviors:

- No driver signature policy bypass.
- No legacy operating system compatibility branch.
- No hidden policy file.
- No custom encryption for policy data.
- No SourceSafe or personal environment artifacts.

## Release criteria

A release is ready only when these facts are true:

- The license decision is documented.
- Driver signing and installation instructions are accurate.
- The driver has been tested on Windows 10 and Windows 11 test machines.
- Uninstall restores filter registration correctly.
