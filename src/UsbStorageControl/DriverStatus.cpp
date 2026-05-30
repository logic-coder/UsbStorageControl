#include "UsbStorageControl/UsbStorageControl.h"

#include "Win32Handle.h"

#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <vector>

namespace UsbStorageControl {
namespace {

constexpr wchar_t kServiceName[] = L"UsbStorageControl";
constexpr wchar_t kDiskClassKey[] =
    L"SYSTEM\\CurrentControlSet\\Control\\Class\\"
    L"{4D36E967-E325-11CE-BFC1-08002BE10318}";

std::wstring QueryMultiStringValue(HKEY key, const wchar_t* valueName) {
    DWORD type = 0;
    DWORD bytes = 0;
    LONG result = RegQueryValueExW(
        key, valueName, nullptr, &type, nullptr, &bytes);
    if (result != ERROR_SUCCESS || bytes == 0) {
        return L"";
    }
    if (type != REG_MULTI_SZ && type != REG_SZ) {
        return L"";
    }

    std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 2, L'\0');
    result = RegQueryValueExW(
        key, valueName, nullptr, &type,
        reinterpret_cast<LPBYTE>(buffer.data()), &bytes);
    if (result != ERROR_SUCCESS) {
        return L"";
    }

    std::wstring joined;
    for (const wchar_t* cursor = buffer.data(); *cursor != L'\0';
         cursor += wcslen(cursor) + 1) {
        if (!joined.empty()) {
            joined += L";";
        }
        joined += cursor;
    }
    return joined;
}

bool EqualsInsensitive(const std::wstring& left, const wchar_t* right) {
    const std::wstring rightValue(right);
    return left.size() == rightValue.size() &&
        std::equal(left.begin(), left.end(), rightValue.begin(),
            [](wchar_t leftChar, wchar_t rightChar) {
                return std::towlower(leftChar) == std::towlower(rightChar);
            });
}

bool ContainsServiceName(const std::wstring& value) {
    size_t start = 0;
    while (start <= value.size()) {
        const size_t end = value.find(L';', start);
        const std::wstring entry = value.substr(
            start,
            end == std::wstring::npos ? std::wstring::npos : end - start);
        if (EqualsInsensitive(entry, kServiceName)) {
            return true;
        }
        if (end == std::wstring::npos) {
            break;
        }
        start = end + 1;
    }
    return false;
}

std::wstring ServiceStateToString(DWORD state) {
    switch (state) {
    case SERVICE_STOPPED:
        return L"stopped";
    case SERVICE_START_PENDING:
        return L"start-pending";
    case SERVICE_STOP_PENDING:
        return L"stop-pending";
    case SERVICE_RUNNING:
        return L"running";
    case SERVICE_CONTINUE_PENDING:
        return L"continue-pending";
    case SERVICE_PAUSE_PENDING:
        return L"pause-pending";
    case SERVICE_PAUSED:
        return L"paused";
    default:
        return L"unknown";
    }
}

}  // namespace

// Reads SCM and disk-class filter status without modifying system state.
DriverStatus QueryDriverStatus() {
    DriverStatus status;

    ServiceHandle scm(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
    if (scm) {
        ServiceHandle service(OpenServiceW(
            scm.get(), kServiceName, SERVICE_QUERY_STATUS));
        status.serviceInstalled = static_cast<bool>(service);
        if (service) {
            SERVICE_STATUS_PROCESS processStatus = {};
            DWORD bytesNeeded = 0;
            if (QueryServiceStatusEx(
                    service.get(), SC_STATUS_PROCESS_INFO,
                    reinterpret_cast<LPBYTE>(&processStatus),
                    sizeof(processStatus), &bytesNeeded)) {
                status.serviceRunning =
                    processStatus.dwCurrentState == SERVICE_RUNNING;
                status.serviceState =
                    ServiceStateToString(processStatus.dwCurrentState);
            }
        }
    }

    RegKey diskClass;
    if (RegOpenKeyExW(
            HKEY_LOCAL_MACHINE, kDiskClassKey, 0, KEY_READ, diskClass.put()) ==
        ERROR_SUCCESS) {
        status.lowerFilters = QueryMultiStringValue(diskClass.get(), L"LowerFilters");
        status.filterRegistered = ContainsServiceName(status.lowerFilters);
    }

    return status;
}

}  // namespace UsbStorageControl
