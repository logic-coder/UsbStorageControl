#include "UsbStorageControl/UsbStorageControl.h"

#include <windows.h>
#include <setupapi.h>

#include <string>
#include <stdexcept>

namespace UsbStorageControl {
namespace {

std::runtime_error LastError(const char* message) {
    return std::runtime_error(
        std::string(message) + " (Win32 error " +
        std::to_string(GetLastError()) + ")");
}

}  // namespace

// Copies the signed driver package into the Windows driver store.
void InstallDriverPackage(const std::wstring& infPath) {
    if (!SetupCopyOEMInfW(
            infPath.c_str(),
            nullptr,
            SPOST_PATH,
            0,
            nullptr,
            0,
            nullptr,
            nullptr)) {
        throw LastError("failed to install driver package");
    }
}

// Removes the published OEM INF from the Windows driver store.
void UninstallDriverPackage(const std::wstring& publishedInfName) {
    if (!SetupUninstallOEMInfW(
            publishedInfName.c_str(),
            0,
            nullptr)) {
        throw LastError("failed to uninstall driver package");
    }
}

}  // namespace UsbStorageControl
