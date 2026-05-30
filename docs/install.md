# Installation

This document describes the installation flow for development and test
environments. Use an isolated machine or VM for driver validation.

## Requirements

Use a Windows 10 or Windows 11 test machine with these tools:

- Visual Studio with C++ desktop development support.
- Windows Driver Kit with Visual Studio integration.
- Test-signing configuration for driver development.
- A VM snapshot or other rollback method.

## Build

Build the user-mode CLI with CMake:

```powershell
cmake -S . -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
```

Build the driver from `UsbStorageControl.sln` after WDK integration is
installed. If MSBuild cannot find the kernel-mode driver toolset, install or
repair the WDK integration before continuing.

## Driver package

The driver package is defined by:

```text
driver\UsbStorageControlFilter\UsbStorageControlFilter.inf
```

The INF targets Windows 10 version 1903 and later. It registers
`UsbStorageControl` as an upper filter for matching USB storage devices.

The CLI can copy an INF into the Windows driver store:

```powershell
UsbStorageControlCli.exe driver install ".\driver\UsbStorageControlFilter\UsbStorageControlFilter.inf"
```

Removing a package requires the published OEM INF name, such as `oem42.inf`:

```powershell
UsbStorageControlCli.exe driver uninstall "oem42.inf"
```

## Uninstall

The uninstall workflow must remove the filter registration and the service.
Manual INF installation is intended for development and test machines. A
release package needs a hardened installer and uninstaller.
