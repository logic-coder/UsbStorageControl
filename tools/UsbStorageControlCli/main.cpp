#include "UsbStorageControl/UsbStorageControl.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using UsbStorageControl::DriverStatus;
using UsbStorageControl::PolicyMode;
using UsbStorageControl::PolicyState;

namespace {

void PrintUsage() {
    std::wcout
        << L"UsbStorageControlCli commands:\n"
        << L"  audit\n"
        << L"  list\n"
        << L"  policy get\n"
        << L"  policy set <allow|read-only|deny>\n"
        << L"  whitelist list\n"
        << L"  whitelist add <allow|read-only|deny> <device-instance-id>\n"
        << L"  whitelist remove <device-instance-id>\n"
        << L"  driver status\n"
        << L"  driver install <path-to-inf>\n"
        << L"  driver uninstall <path-to-inf>\n";
}

std::wstring Arg(int argc, wchar_t** argv, int index) {
    if (index >= argc) {
        return L"";
    }
    return argv[index];
}

void PrintPolicy(const PolicyState& policy) {
    std::wcout << L"Global policy: "
               << UsbStorageControl::ToString(policy.globalMode) << L"\n";

    auto printList = [](const wchar_t* name,
                        const std::vector<std::wstring>& values) {
        std::wcout << name << L":\n";
        if (values.empty()) {
            std::wcout << L"  <empty>\n";
            return;
        }
        for (const auto& value : values) {
            std::wcout << L"  " << value << L"\n";
        }
    };

    printList(L"Allow list", policy.allowList);
    printList(L"Read-only list", policy.readOnlyList);
    printList(L"Deny list", policy.denyList);
}

void PrintDriverStatus(const DriverStatus& status) {
    std::wcout << L"Service installed: "
               << (status.serviceInstalled ? L"yes" : L"no") << L"\n";
    std::wcout << L"Service state: "
               << (status.serviceState.empty() ? L"unknown" : status.serviceState)
               << L"\n";
    std::wcout << L"Disk class filter registered: "
               << (status.filterRegistered ? L"yes" : L"no") << L"\n";
    std::wcout << L"LowerFilters: "
               << (status.lowerFilters.empty() ? L"<empty>" : status.lowerFilters)
               << L"\n";
}

int RunList() {
    const auto devices = UsbStorageControl::EnumerateUsbStorageDevices();
    if (devices.empty()) {
        std::wcout << L"No USB storage devices found.\n";
        return 0;
    }

    for (const auto& device : devices) {
        std::wcout << L"Instance ID: " << device.instanceId << L"\n";
        std::wcout << L"Description: "
                   << (device.description.empty() ? L"<unknown>"
                                                  : device.description)
                   << L"\n";
        std::wcout << L"Service: "
                   << (device.service.empty() ? L"<unknown>" : device.service)
                   << L"\n\n";
    }
    return 0;
}

int RunAudit() {
    std::wcout << L"Driver status\n";
    std::wcout << L"-------------\n";
    PrintDriverStatus(UsbStorageControl::QueryDriverStatus());
    std::wcout << L"\nPolicy\n";
    std::wcout << L"------\n";
    PrintPolicy(UsbStorageControl::LoadPolicy());
    std::wcout << L"\nUSB storage devices\n";
    std::wcout << L"-------------------\n";
    return RunList();
}

void RemoveFromList(std::vector<std::wstring>* list, const std::wstring& value) {
    list->erase(std::remove(list->begin(), list->end(), value), list->end());
}

int RunWhitelistAdd(int argc, wchar_t** argv) {
    PolicyMode mode = PolicyMode::Allow;
    if (!UsbStorageControl::TryParsePolicyMode(Arg(argc, argv, 3), &mode) ||
        Arg(argc, argv, 4).empty()) {
        PrintUsage();
        return 2;
    }

    const std::wstring instanceId = Arg(argc, argv, 4);
    PolicyState policy = UsbStorageControl::LoadPolicy();
    RemoveFromList(&policy.allowList, instanceId);
    RemoveFromList(&policy.readOnlyList, instanceId);
    RemoveFromList(&policy.denyList, instanceId);

    if (mode == PolicyMode::Allow) {
        policy.allowList.push_back(instanceId);
    } else if (mode == PolicyMode::ReadOnly) {
        policy.readOnlyList.push_back(instanceId);
    } else {
        policy.denyList.push_back(instanceId);
    }

    UsbStorageControl::SavePolicy(policy);
    std::wcout << L"Updated policy entry for " << instanceId << L".\n";
    return 0;
}

int RunWhitelistRemove(int argc, wchar_t** argv) {
    if (Arg(argc, argv, 3).empty()) {
        PrintUsage();
        return 2;
    }

    const std::wstring instanceId = Arg(argc, argv, 3);
    PolicyState policy = UsbStorageControl::LoadPolicy();
    RemoveFromList(&policy.allowList, instanceId);
    RemoveFromList(&policy.readOnlyList, instanceId);
    RemoveFromList(&policy.denyList, instanceId);
    UsbStorageControl::SavePolicy(policy);
    std::wcout << L"Removed policy entry for " << instanceId << L".\n";
    return 0;
}

int RunPolicySet(int argc, wchar_t** argv) {
    PolicyMode mode = PolicyMode::Allow;
    if (!UsbStorageControl::TryParsePolicyMode(Arg(argc, argv, 3), &mode)) {
        PrintUsage();
        return 2;
    }

    PolicyState policy = UsbStorageControl::LoadPolicy();
    policy.globalMode = mode;
    UsbStorageControl::SavePolicy(policy);
    std::wcout << L"Global policy set to "
               << UsbStorageControl::ToString(mode) << L".\n";
    return 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    try {
        const std::wstring command = Arg(argc, argv, 1);
        const std::wstring subcommand = Arg(argc, argv, 2);

        if (command == L"list") {
            return RunList();
        }
        if (command == L"audit") {
            return RunAudit();
        }
        if (command == L"policy" && subcommand == L"get") {
            PrintPolicy(UsbStorageControl::LoadPolicy());
            return 0;
        }
        if (command == L"policy" && subcommand == L"set") {
            return RunPolicySet(argc, argv);
        }
        if (command == L"whitelist" && subcommand == L"list") {
            PrintPolicy(UsbStorageControl::LoadPolicy());
            return 0;
        }
        if (command == L"whitelist" && subcommand == L"add") {
            return RunWhitelistAdd(argc, argv);
        }
        if (command == L"whitelist" && subcommand == L"remove") {
            return RunWhitelistRemove(argc, argv);
        }
        if (command == L"driver" && subcommand == L"status") {
            PrintDriverStatus(UsbStorageControl::QueryDriverStatus());
            return 0;
        }
        if (command == L"driver" && subcommand == L"install" && !Arg(argc, argv, 3).empty()) {
            UsbStorageControl::InstallDriverPackage(Arg(argc, argv, 3));
            std::wcout << L"Driver package installed.\n";
            return 0;
        }
        if (command == L"driver" && subcommand == L"uninstall" && !Arg(argc, argv, 3).empty()) {
            UsbStorageControl::UninstallDriverPackage(Arg(argc, argv, 3));
            std::wcout << L"Driver package uninstalled.\n";
            return 0;
        }

        PrintUsage();
        return command.empty() ? 0 : 2;
    } catch (const std::exception& error) {
        std::wcerr << L"Error: " << error.what() << L"\n";
        return 1;
    }
}
