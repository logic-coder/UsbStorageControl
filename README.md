# UsbStorageControl

`UsbStorageControl` is a Windows 10 and Windows 11 USB storage control
project. It contains a user-mode management tool and a modern KMDF filter
driver for defensive endpoint storage policy research.

The project targets supported Windows 10 and Windows 11 systems and uses the
standard Windows driver signing model.

## Driver safety

The driver component can affect storage I/O when installed and enabled. Use an
isolated Windows test machine or virtual machine with a rollback path for
driver validation.

## Architecture

The project separates management, policy storage, and kernel-mode enforcement.
The CLI owns audit and configuration workflows, while the KMDF filter driver
enforces the active policy in the USB storage path.

```mermaid
flowchart TB
    User["Administrator or audit user"]
    Cli["UsbStorageControlCli.exe"]
    Lib["UsbStorageControl user-mode library"]
    Policy["HKLM\\SOFTWARE\\UsbStorageControl"]
    Scm["Windows SCM and driver store"]
    Inf["UsbStorageControlFilter.inf"]
    Driver["UsbStorageControlFilter.sys"]
    Stack["Windows USB storage stack"]
    Device["USB storage device"]
    Docs["docs: architecture, install, testing, risk model"]

    User --> Cli
    Cli --> Lib
    Cli --> Docs
    Lib -->|audit: enumerate devices| Stack
    Lib -->|policy get/set| Policy
    Lib -->|driver status/install/uninstall| Scm
    Scm --> Inf
    Inf --> Driver
    Policy -->|policy read| Driver
    Driver -->|allow, read-only, deny| Stack
    Stack --> Device
```

## Features

The user-mode tool provides these capabilities:

- Enumerate present USB storage devices.
- Read and write global policy under `HKLM\SOFTWARE\UsbStorageControl`.
- Manage allow, read-only, and deny device policy lists.
- Audit service state, disk-class filter registration, policy, and devices.

The driver component provides these capabilities:

- KMDF filter driver integration.
- Transparent pass-through for allowed I/O.
- Policy reading from `HKLM\SOFTWARE\UsbStorageControl`.
- Write-like request classification for deny and read-only modes.
- Modern INF package targeting Windows 10 version 1903 and later.

## Repository layout

The repository separates user-mode code, kernel-mode code, and documentation.

- `src/UsbStorageControl`: User-mode library.
- `tools/UsbStorageControlCli`: Command-line management tool.
- `driver/UsbStorageControlFilter`: KMDF filter driver project and INF.
- `docs`: Architecture, installation, testing, and risk documentation.

## Build the user-mode tool

Use CMake and a Visual Studio C++ toolchain to build the CLI.

```powershell
cmake -S . -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
```

The output executable is:

```text
build\tools\UsbStorageControlCli\Release\UsbStorageControlCli.exe
```

## Build the driver

The driver project requires Visual Studio with the Windows Driver Kit and the
kernel-mode driver platform toolset installed. This repository includes a
Visual Studio 2019 solution and a KMDF driver project:

```text
UsbStorageControl.sln
driver\UsbStorageControlFilter\UsbStorageControlFilter.vcxproj
```

If MSBuild reports that `WindowsKernelModeDriver10.0` is unavailable, install
the matching WDK integration for Visual Studio before building the driver.
The repository has been checked with the Windows 10 SDK installed. The driver
project also requires the Visual Studio kernel-mode driver platform toolset,
which must be installed separately before local driver builds can run.

## CLI usage

Run read-only commands without administrative privileges:

```powershell
UsbStorageControlCli.exe audit
UsbStorageControlCli.exe list
UsbStorageControlCli.exe policy get
UsbStorageControlCli.exe whitelist list
```

Run policy-changing commands from an elevated prompt:

```powershell
UsbStorageControlCli.exe policy set allow
UsbStorageControlCli.exe policy set read-only
UsbStorageControlCli.exe policy set deny
UsbStorageControlCli.exe whitelist add allow "USBSTOR\..."
UsbStorageControlCli.exe whitelist add read-only "USBSTOR\..."
UsbStorageControlCli.exe whitelist add deny "USBSTOR\..."
UsbStorageControlCli.exe whitelist remove "USBSTOR\..."
UsbStorageControlCli.exe driver status
UsbStorageControlCli.exe driver install ".\driver\UsbStorageControlFilter\UsbStorageControlFilter.inf"
UsbStorageControlCli.exe driver uninstall "oemNN.inf"
```

## Policy model

The user-mode policy store uses this registry path:

```text
HKLM\SOFTWARE\UsbStorageControl
```

The global policy accepts these values:

- `allow`: Permit USB storage I/O.
- `read-only`: Block write-like storage requests.
- `deny`: Block USB storage requests handled by the filter.

Device-specific lists are stored as semicolon-delimited registry strings. This
format keeps the policy readable with standard Windows registry tools.

## Safety boundaries

This project excludes these behaviors:

- Driver signature enforcement bypass.
- Unsupported pre-Windows 10 operating system code.
- Legacy DDK `SOURCES` or `MAKEFILE` build flow.
- SourceSafe or personal environment artifacts.

See `docs/risk-review.md` before installing or extending the driver.
See `SECURITY.md` for reporting guidance and driver validation requirements.

## License

`UsbStorageControl` is licensed under the MIT License. See `LICENSE` for the
full license text. See `NOTICE` for project notices.

## References

Use Microsoft Learn as the source of truth for driver behavior and signing:

- [Kernel-Mode Driver Framework](https://learn.microsoft.com/windows-hardware/drivers/wdf/)
- [Windows driver samples](https://learn.microsoft.com/windows-hardware/drivers/samples/)
- [Device filter driver ordering](https://learn.microsoft.com/windows-hardware/drivers/develop/device-filter-driver-ordering)
- [Release-signing a driver](https://learn.microsoft.com/windows-hardware/drivers/dashboard/release-signing)
