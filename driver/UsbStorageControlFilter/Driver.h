#pragma once

#include <ntddk.h>
#include <wdf.h>
#include <scsi.h>

#define USC_POOL_TAG 'cSsU'

typedef enum _USC_POLICY_MODE {
    UscPolicyAllow = 0,
    UscPolicyReadOnly = 1,
    UscPolicyDeny = 2
} USC_POLICY_MODE;

typedef struct _USC_DEVICE_CONTEXT {
    WDFDEVICE Device;
    USC_POLICY_MODE CachedPolicy;
    UNICODE_STRING InstanceId;
    WCHAR InstanceIdBuffer[512];
} USC_DEVICE_CONTEXT, *PUSC_DEVICE_CONTEXT;

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(USC_DEVICE_CONTEXT, UscGetDeviceContext)

EVT_WDF_DRIVER_DEVICE_ADD UscEvtDeviceAdd;
EVT_WDF_IO_QUEUE_IO_DEFAULT UscEvtIoDefault;
EVT_WDF_OBJECT_CONTEXT_CLEANUP UscEvtDriverContextCleanup;

NTSTATUS UscResolvePolicyForDevice(
    _In_opt_ PUNICODE_STRING InstanceId,
    _Out_ USC_POLICY_MODE* Policy);
BOOLEAN UscShouldBlockWriteRequest(_In_ PIRP Irp);
