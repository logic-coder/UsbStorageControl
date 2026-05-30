#pragma once

#include <string>
#include <vector>

namespace UsbStorageControl {

enum class PolicyMode {
    Allow,
    ReadOnly,
    Deny
};

struct UsbStorageDevice {
    std::wstring instanceId;
    std::wstring description;
    std::wstring service;
};

struct DriverStatus {
    bool serviceInstalled = false;
    bool serviceRunning = false;
    bool filterRegistered = false;
    std::wstring serviceState;
    std::wstring lowerFilters;
};

struct PolicyState {
    PolicyMode globalMode = PolicyMode::Allow;
    std::vector<std::wstring> allowList;
    std::vector<std::wstring> readOnlyList;
    std::vector<std::wstring> denyList;
};

// Enumerates present USB storage devices using the Windows device tree.
std::vector<UsbStorageDevice> EnumerateUsbStorageDevices();

// Reads the installed service and disk-class filter state without modifying it.
DriverStatus QueryDriverStatus();

// Loads policy values from HKLM\SOFTWARE\UsbStorageControl.
PolicyState LoadPolicy();

// Writes policy values to HKLM\SOFTWARE\UsbStorageControl.
void SavePolicy(const PolicyState& state);

// Installs the driver package from an INF path using the Windows driver APIs.
void InstallDriverPackage(const std::wstring& infPath);

// Uninstalls the published OEM INF name using the Windows driver APIs.
void UninstallDriverPackage(const std::wstring& publishedInfName);

// Converts a policy mode to the stable command-line string.
std::wstring ToString(PolicyMode mode);

// Parses a stable command-line policy string.
bool TryParsePolicyMode(const std::wstring& value, PolicyMode* mode);

}  // namespace UsbStorageControl
