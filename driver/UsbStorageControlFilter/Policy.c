#include "Driver.h"

#include <ntstrsafe.h>

static const WCHAR UscPolicyRegistryPath[] =
    L"\\Registry\\Machine\\Software\\UsbStorageControl";
static const WCHAR UscGlobalModeValue[] = L"GlobalMode";
static const WCHAR UscAllowListValue[] = L"AllowList";
static const WCHAR UscReadOnlyListValue[] = L"ReadOnlyList";
static const WCHAR UscDenyListValue[] = L"DenyList";

// Converts a registry string into the driver's policy enum.
static USC_POLICY_MODE UscPolicyFromString(_In_ PUNICODE_STRING Value) {
    UNICODE_STRING allow;
    UNICODE_STRING readOnly;
    UNICODE_STRING deny;

    RtlInitUnicodeString(&allow, L"allow");
    RtlInitUnicodeString(&readOnly, L"read-only");
    RtlInitUnicodeString(&deny, L"deny");

    if (RtlEqualUnicodeString(Value, &deny, TRUE)) {
        return UscPolicyDeny;
    }
    if (RtlEqualUnicodeString(Value, &readOnly, TRUE)) {
        return UscPolicyReadOnly;
    }
    if (RtlEqualUnicodeString(Value, &allow, TRUE)) {
        return UscPolicyAllow;
    }

    return UscPolicyAllow;
}

// Returns TRUE if a semicolon-delimited registry list contains the instance ID.
static BOOLEAN UscListContainsInstanceId(
    _In_reads_bytes_(ListLength) const WCHAR* List,
    _In_ ULONG ListLength,
    _In_ PUNICODE_STRING InstanceId
) {
    ULONG chars;
    ULONG offset;

    if (List == NULL || InstanceId == NULL || InstanceId->Length == 0) {
        return FALSE;
    }

    chars = ListLength / sizeof(WCHAR);
    offset = 0;
    while (offset < chars) {
        ULONG start = offset;
        UNICODE_STRING entry;

        while (offset < chars && List[offset] != L';' && List[offset] != L'\0') {
            offset++;
        }

        entry.Buffer = (PWSTR)&List[start];
        entry.Length = (USHORT)((offset - start) * sizeof(WCHAR));
        entry.MaximumLength = entry.Length;

        if (entry.Length != 0 &&
            RtlEqualUnicodeString(&entry, InstanceId, TRUE)) {
            return TRUE;
        }

        offset++;
    }

    return FALSE;
}

// Reads a REG_SZ value into the supplied buffer without creating keys.
static NTSTATUS UscReadStringValue(
    _In_ HANDLE KeyHandle,
    _In_ PCWSTR ValueNameText,
    _Out_writes_bytes_(BufferLength) PKEY_VALUE_PARTIAL_INFORMATION Buffer,
    _In_ ULONG BufferLength
) {
    UNICODE_STRING valueName;
    ULONG resultLength = 0;

    RtlInitUnicodeString(&valueName, ValueNameText);
    return ZwQueryValueKey(
        KeyHandle,
        &valueName,
        KeyValuePartialInformation,
        Buffer,
        BufferLength,
        &resultLength);
}

// Resolves device policy from device lists first, then from the global mode.
NTSTATUS UscResolvePolicyForDevice(
    _In_opt_ PUNICODE_STRING InstanceId,
    _Out_ USC_POLICY_MODE* Policy
) {
    NTSTATUS status;
    HANDLE keyHandle = NULL;
    OBJECT_ATTRIBUTES attributes;
    UNICODE_STRING keyPath;
    UCHAR valueBuffer[sizeof(KEY_VALUE_PARTIAL_INFORMATION) + 128] = {0};
    PKEY_VALUE_PARTIAL_INFORMATION valueInfo =
        (PKEY_VALUE_PARTIAL_INFORMATION)valueBuffer;

    if (Policy == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    *Policy = UscPolicyAllow;
    RtlInitUnicodeString(&keyPath, UscPolicyRegistryPath);
    InitializeObjectAttributes(
        &attributes,
        &keyPath,
        OBJ_CASE_INSENSITIVE | OBJ_KERNEL_HANDLE,
        NULL,
        NULL);

    status = ZwOpenKey(&keyHandle, KEY_READ, &attributes);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = UscReadStringValue(
        keyHandle,
        UscGlobalModeValue,
        valueInfo,
        sizeof(valueBuffer));

    if (InstanceId != NULL && InstanceId->Length != 0) {
        UCHAR listBuffer[sizeof(KEY_VALUE_PARTIAL_INFORMATION) + 4096] = {0};
        PKEY_VALUE_PARTIAL_INFORMATION listInfo =
            (PKEY_VALUE_PARTIAL_INFORMATION)listBuffer;

        if (NT_SUCCESS(UscReadStringValue(
                keyHandle, UscDenyListValue, listInfo, sizeof(listBuffer))) &&
            listInfo->Type == REG_SZ &&
            UscListContainsInstanceId(
                (const WCHAR*)listInfo->Data,
                listInfo->DataLength,
                InstanceId)) {
            *Policy = UscPolicyDeny;
            ZwClose(keyHandle);
            return STATUS_SUCCESS;
        }

        RtlZeroMemory(listBuffer, sizeof(listBuffer));
        if (NT_SUCCESS(UscReadStringValue(
                keyHandle, UscReadOnlyListValue, listInfo, sizeof(listBuffer))) &&
            listInfo->Type == REG_SZ &&
            UscListContainsInstanceId(
                (const WCHAR*)listInfo->Data,
                listInfo->DataLength,
                InstanceId)) {
            *Policy = UscPolicyReadOnly;
            ZwClose(keyHandle);
            return STATUS_SUCCESS;
        }

        RtlZeroMemory(listBuffer, sizeof(listBuffer));
        if (NT_SUCCESS(UscReadStringValue(
                keyHandle, UscAllowListValue, listInfo, sizeof(listBuffer))) &&
            listInfo->Type == REG_SZ &&
            UscListContainsInstanceId(
                (const WCHAR*)listInfo->Data,
                listInfo->DataLength,
                InstanceId)) {
            *Policy = UscPolicyAllow;
            ZwClose(keyHandle);
            return STATUS_SUCCESS;
        }
    }

    if (NT_SUCCESS(status) && valueInfo->Type == REG_SZ &&
        valueInfo->DataLength >= sizeof(WCHAR)) {
        UNICODE_STRING value;
        value.Buffer = (PWSTR)valueInfo->Data;
        value.Length = (USHORT)(valueInfo->DataLength - sizeof(WCHAR));
        value.MaximumLength = (USHORT)valueInfo->DataLength;
        *Policy = UscPolicyFromString(&value);
    }

    ZwClose(keyHandle);
    return status;
}
