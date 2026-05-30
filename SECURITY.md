# Security policy

`UsbStorageControl` includes a kernel-mode filter driver and user-mode tooling
that can change USB storage behavior. Treat driver builds and policy changes as
security-sensitive operations.

## Supported scope

Security review currently covers the source code in this repository on Windows
10 and Windows 11. The driver project requires the Windows Driver Kit and the
Visual Studio kernel-mode driver platform toolset before driver build results
can be validated locally.

## Reporting security issues

Do not publish exploit details or crash reproducers in public issues. Report
security problems through the repository owner's private security contact or a
private advisory channel. Include this information when available:

- Affected commit or release.
- Windows version and architecture.
- Whether the issue affects the CLI, policy store, INF package, or driver.
- Steps to reproduce on an isolated test machine.
- Expected behavior and observed behavior.
- Crash dump, debugger output, or event logs with sensitive data removed.

## Driver safety requirements

Use an isolated Windows test machine or VM when testing driver changes. A
driver validation setup needs:

- Kernel debugging or crash dump collection.
- A rollback path, such as a VM snapshot.
- Test signing configured through supported Windows driver development tools.
- No production storage devices attached during destructive policy tests.

## Security boundaries

The project excludes these behaviors:

- Driver signature enforcement bypass.
- Unsupported pre-Windows 10 operating system code.
- Hidden policy files.
- Custom encryption for policy data.
- SourceSafe or personal environment artifacts.

## Release criteria

A security-sensitive release needs these checks:

- User-mode audit commands are read-only.
- Policy-changing commands write only `HKLM\SOFTWARE\UsbStorageControl`.
- Driver install and uninstall restore the expected filter state.
- `allow`, `read-only`, and `deny` behavior is tested on Windows 10 and
  Windows 11.
- Driver signing instructions match Microsoft requirements.
