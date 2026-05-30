#include "UsbStorageControl/UsbStorageControl.h"

#include "Win32Handle.h"

#include <windows.h>

#include <string>
#include <sstream>
#include <stdexcept>

namespace UsbStorageControl {
namespace {

constexpr wchar_t kPolicyKey[] = L"SOFTWARE\\UsbStorageControl";
constexpr wchar_t kGlobalModeValue[] = L"GlobalMode";
constexpr wchar_t kAllowListValue[] = L"AllowList";
constexpr wchar_t kReadOnlyListValue[] = L"ReadOnlyList";
constexpr wchar_t kDenyListValue[] = L"DenyList";

std::vector<std::wstring> SplitList(const std::wstring& value) {
    std::vector<std::wstring> result;
    std::wstringstream stream(value);
    std::wstring item;
    while (std::getline(stream, item, L';')) {
        if (!item.empty()) {
            result.push_back(item);
        }
    }
    return result;
}

std::wstring JoinList(const std::vector<std::wstring>& values) {
    std::wstring result;
    for (const auto& value : values) {
        if (!result.empty()) {
            result += L";";
        }
        result += value;
    }
    return result;
}

std::wstring ReadStringValue(HKEY key, const wchar_t* name) {
    DWORD type = 0;
    DWORD bytes = 0;
    LONG result = RegQueryValueExW(key, name, nullptr, &type, nullptr, &bytes);
    if (result != ERROR_SUCCESS || bytes == 0 || type != REG_SZ) {
        return L"";
    }

    std::wstring value(bytes / sizeof(wchar_t), L'\0');
    result = RegQueryValueExW(
        key, name, nullptr, &type, reinterpret_cast<LPBYTE>(value.data()), &bytes);
    if (result != ERROR_SUCCESS) {
        return L"";
    }
    while (!value.empty() && value.back() == L'\0') {
        value.pop_back();
    }
    return value;
}

void WriteStringValue(HKEY key, const wchar_t* name, const std::wstring& value) {
    const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    LONG result = RegSetValueExW(
        key, name, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()), bytes);
    if (result != ERROR_SUCCESS) {
        throw std::runtime_error(
            "failed to write registry policy value (Win32 error " +
            std::to_string(result) + ")");
    }
}

}  // namespace

// Converts a policy mode to its registry and command-line representation.
std::wstring ToString(PolicyMode mode) {
    switch (mode) {
    case PolicyMode::Allow:
        return L"allow";
    case PolicyMode::ReadOnly:
        return L"read-only";
    case PolicyMode::Deny:
        return L"deny";
    default:
        return L"allow";
    }
}

// Parses a policy mode from command-line input or registry data.
bool TryParsePolicyMode(const std::wstring& value, PolicyMode* mode) {
    if (!mode) {
        return false;
    }
    if (value == L"allow") {
        *mode = PolicyMode::Allow;
        return true;
    }
    if (value == L"read-only" || value == L"readonly") {
        *mode = PolicyMode::ReadOnly;
        return true;
    }
    if (value == L"deny") {
        *mode = PolicyMode::Deny;
        return true;
    }
    return false;
}

// Loads policy data from HKLM without creating missing keys.
PolicyState LoadPolicy() {
    PolicyState state;
    RegKey key;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, kPolicyKey, 0, KEY_READ, key.put()) !=
        ERROR_SUCCESS) {
        return state;
    }

    PolicyMode mode = PolicyMode::Allow;
    if (TryParsePolicyMode(ReadStringValue(key.get(), kGlobalModeValue), &mode)) {
        state.globalMode = mode;
    }
    state.allowList = SplitList(ReadStringValue(key.get(), kAllowListValue));
    state.readOnlyList = SplitList(ReadStringValue(key.get(), kReadOnlyListValue));
    state.denyList = SplitList(ReadStringValue(key.get(), kDenyListValue));
    return state;
}

// Saves policy data under HKLM and requires administrative privileges.
void SavePolicy(const PolicyState& state) {
    RegKey key;
    DWORD disposition = 0;
    LONG result = RegCreateKeyExW(
        HKEY_LOCAL_MACHINE, kPolicyKey, 0, nullptr, 0,
        KEY_SET_VALUE, nullptr, key.put(), &disposition);
    if (result != ERROR_SUCCESS) {
        throw std::runtime_error(
            "failed to create or open policy registry key (Win32 error " +
            std::to_string(result) + ")");
    }

    WriteStringValue(key.get(), kGlobalModeValue, ToString(state.globalMode));
    WriteStringValue(key.get(), kAllowListValue, JoinList(state.allowList));
    WriteStringValue(key.get(), kReadOnlyListValue, JoinList(state.readOnlyList));
    WriteStringValue(key.get(), kDenyListValue, JoinList(state.denyList));
}

}  // namespace UsbStorageControl
