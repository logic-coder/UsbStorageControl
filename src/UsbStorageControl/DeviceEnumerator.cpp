#include "UsbStorageControl/UsbStorageControl.h"

#include <windows.h>
#include <cfgmgr32.h>

#include <algorithm>
#include <cwctype>
#include <stdexcept>

namespace UsbStorageControl {
namespace {

std::wstring QueryDeviceString(DEVINST device, ULONG property) {
    ULONG type = 0;
    ULONG size = 0;
    CONFIGRET result = CM_Get_DevNode_Registry_PropertyW(
        device, property, &type, nullptr, &size, 0);
    if (result != CR_BUFFER_SMALL || size == 0) {
        return L"";
    }

    std::wstring value(size / sizeof(wchar_t), L'\0');
    result = CM_Get_DevNode_Registry_PropertyW(
        device, property, &type, value.data(), &size, 0);
    if (result != CR_SUCCESS) {
        return L"";
    }

    while (!value.empty() && value.back() == L'\0') {
        value.pop_back();
    }
    return value;
}

std::wstring QueryDeviceId(DEVINST device) {
    ULONG length = 0;
    if (CM_Get_Device_ID_Size(&length, device, 0) != CR_SUCCESS) {
        return L"";
    }

    std::wstring value(length + 1, L'\0');
    if (CM_Get_Device_IDW(device, value.data(), static_cast<ULONG>(value.size()), 0) !=
        CR_SUCCESS) {
        return L"";
    }

    while (!value.empty() && value.back() == L'\0') {
        value.pop_back();
    }
    return value;
}

bool StartsWithInsensitive(const std::wstring& value, const wchar_t* prefix) {
    const std::wstring prefixValue(prefix);
    if (value.size() < prefixValue.size()) {
        return false;
    }

    return std::equal(prefixValue.begin(), prefixValue.end(), value.begin(),
        [](wchar_t left, wchar_t right) {
            return std::towlower(left) == std::towlower(right);
        });
}

void VisitDeviceTree(DEVINST device, std::vector<UsbStorageDevice>* devices) {
    for (DEVINST current = device; current != 0;) {
        const std::wstring instanceId = QueryDeviceId(current);
        const std::wstring service =
            QueryDeviceString(current, CM_DRP_SERVICE);

        if (StartsWithInsensitive(instanceId, L"USBSTOR\\") ||
            StartsWithInsensitive(service, L"USBSTOR")) {
            UsbStorageDevice item;
            item.instanceId = instanceId;
            item.description =
                QueryDeviceString(current, CM_DRP_FRIENDLYNAME);
            if (item.description.empty()) {
                item.description =
                    QueryDeviceString(current, CM_DRP_DEVICEDESC);
            }
            item.service = service;
            devices->push_back(std::move(item));
        }

        DEVINST child = 0;
        if (CM_Get_Child(&child, current, 0) == CR_SUCCESS) {
            VisitDeviceTree(child, devices);
        }

        DEVINST sibling = 0;
        if (CM_Get_Sibling(&sibling, current, 0) != CR_SUCCESS) {
            break;
        }
        current = sibling;
    }
}

}  // namespace

// Enumerates present USB storage devices without changing device state.
std::vector<UsbStorageDevice> EnumerateUsbStorageDevices() {
    DEVINST root = 0;
    if (CM_Locate_DevNodeW(&root, nullptr, CM_LOCATE_DEVNODE_NORMAL) !=
        CR_SUCCESS) {
        throw std::runtime_error("failed to locate the device tree root");
    }

    std::vector<UsbStorageDevice> devices;
    VisitDeviceTree(root, &devices);
    return devices;
}

}  // namespace UsbStorageControl
