#include "Driver.h"

DRIVER_INITIALIZE DriverEntry;

// Releases process-wide driver resources allocated by DriverEntry.
VOID UscEvtDriverContextCleanup(_In_ WDFOBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);
}

// Initializes the KMDF filter driver and registers the AddDevice callback.
NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
) {
    WDF_DRIVER_CONFIG config;
    WDF_OBJECT_ATTRIBUTES attributes;

    WDF_DRIVER_CONFIG_INIT(&config, UscEvtDeviceAdd);
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.EvtCleanupCallback = UscEvtDriverContextCleanup;

    return WdfDriverCreate(
        DriverObject,
        RegistryPath,
        &attributes,
        &config,
        WDF_NO_HANDLE);
}

// Creates a transparent filter device and default queue for pass-through I/O.
NTSTATUS UscEvtDeviceAdd(
    _In_ WDFDRIVER Driver,
    _Inout_ PWDFDEVICE_INIT DeviceInit
) {
    NTSTATUS status;
    WDFDEVICE device;
    WDF_IO_QUEUE_CONFIG queueConfig;
    WDF_OBJECT_ATTRIBUTES attributes;
    PUSC_DEVICE_CONTEXT context;

    UNREFERENCED_PARAMETER(Driver);

    WdfFdoInitSetFilter(DeviceInit);
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attributes, USC_DEVICE_CONTEXT);

    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    context = UscGetDeviceContext(device);
    context->Device = device;
    context->CachedPolicy = UscPolicyAllow;
    RtlInitEmptyUnicodeString(
        &context->InstanceId,
        context->InstanceIdBuffer,
        sizeof(context->InstanceIdBuffer));
    status = WdfDeviceRetrieveDeviceInstanceId(
        device,
        &context->InstanceId);
    if (!NT_SUCCESS(status)) {
        context->InstanceId.Length = 0;
    }
    (void)UscResolvePolicyForDevice(
        &context->InstanceId,
        &context->CachedPolicy);

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(
        &queueConfig,
        WdfIoQueueDispatchParallel);
    queueConfig.EvtIoDefault = UscEvtIoDefault;

    return WdfIoQueueCreate(
        device,
        &queueConfig,
        WDF_NO_OBJECT_ATTRIBUTES,
        WDF_NO_HANDLE);
}

// Applies the cached policy to write-like requests and forwards all other I/O.
VOID UscEvtIoDefault(
    _In_ WDFQUEUE Queue,
    _In_ WDFREQUEST Request
) {
    WDFDEVICE device = WdfIoQueueGetDevice(Queue);
    PUSC_DEVICE_CONTEXT context = UscGetDeviceContext(device);
    WDF_REQUEST_SEND_OPTIONS sendOptions;
    PIRP irp = WdfRequestWdmGetIrp(Request);

    (void)UscResolvePolicyForDevice(
        &context->InstanceId,
        &context->CachedPolicy);

    if (context->CachedPolicy == UscPolicyDeny ||
        (context->CachedPolicy == UscPolicyReadOnly &&
            UscShouldBlockWriteRequest(irp))) {
        WdfRequestComplete(Request, STATUS_MEDIA_WRITE_PROTECTED);
        return;
    }

    WdfRequestFormatRequestUsingCurrentType(Request);
    WDF_REQUEST_SEND_OPTIONS_INIT(
        &sendOptions,
        WDF_REQUEST_SEND_OPTION_SEND_AND_FORGET);

    if (!WdfRequestSend(Request, WdfDeviceGetIoTarget(device), &sendOptions)) {
        WdfRequestComplete(Request, WdfRequestGetStatus(Request));
    }
}
