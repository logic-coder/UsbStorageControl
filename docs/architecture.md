# Architecture

`UsbStorageControl` separates policy management from policy enforcement. The
user-mode tool owns configuration and audit workflows. The KMDF filter driver
owns storage I/O enforcement.

## Components

The system has three main components:

- `UsbStorageControlCli.exe`: Provides commands for audit, device listing, and
  policy management.
- `UsbStorageControl`: Provides reusable user-mode code for registry policy,
  device enumeration, and service status.
- `UsbStorageControlFilter.sys`: Attaches as a KMDF filter and enforces the
  current policy on write-like storage requests.

## Data flow

The CLI writes policy to `HKLM\SOFTWARE\UsbStorageControl`. The driver reads
the global and device-specific policy from the same path when it handles I/O.
The registry-backed model keeps the management surface small and auditable.

## Enforcement model

The driver forwards I/O by default and blocks only requests that match the
configured policy.

- `allow`: Forward all requests.
- `read-only`: Block write-like requests.
- `deny`: Block requests handled by the filter.

Device-specific policy lists take precedence over the global policy. The
driver checks deny, read-only, and allow lists in that order by matching the
device instance ID.

The write classifier treats `IRP_MJ_WRITE` as a write. It also checks common
SCSI write opcodes when a request exposes an SRB. Additional storage protocol
coverage belongs in focused driver tests before release.

## Driver I/O path

The KMDF default queue handles each request by refreshing policy, classifying
the request when needed, and then either completing the request locally or
forwarding it to the next lower device object.

```mermaid
flowchart TB
    Request["I/O request enters KMDF default queue"]
    Context["Read device context and cached instance ID"]
    Policy["Resolve policy from HKLM\\SOFTWARE\\UsbStorageControl"]
    Deny{"Policy is deny?"}
    ReadOnly{"Policy is read-only?"}
    Classifier["Run write classifier"]
    IsWrite{"Write-like request?"}
    Block["Complete request with STATUS_MEDIA_WRITE_PROTECTED"]
    Format["Format request using current request type"]
    Send["Send to next lower I/O target"]
    SendFailed{"Send failed?"}
    CompleteFailure["Complete with WDF request status"]
    Lower["Windows USB storage stack"]

    Request --> Context
    Context --> Policy
    Policy --> Deny
    Deny -- "yes" --> Block
    Deny -- "no" --> ReadOnly
    ReadOnly -- "yes" --> Classifier
    ReadOnly -- "no" --> Format
    Classifier --> IsWrite
    IsWrite -- "yes" --> Block
    IsWrite -- "no" --> Format
    Format --> Send
    Send --> SendFailed
    SendFailed -- "yes" --> CompleteFailure
    SendFailed -- "no" --> Lower
```

## Modern Windows scope

The project targets Windows 10 and Windows 11. It removes old operating system
branches and uses the Windows 10 WDK model. The INF uses modern filter
registration syntax for Windows 10 version 1903 and later.

## Signing and deployment

The project uses the standard Windows driver signing model. Test builds use
normal Windows driver test-signing procedures. Release builds follow Microsoft
driver signing requirements.
