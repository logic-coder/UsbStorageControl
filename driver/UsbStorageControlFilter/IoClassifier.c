#include "Driver.h"

#include <ntddscsi.h>

// Returns TRUE when the SCSI operation code changes storage media.
static BOOLEAN UscIsWriteOperation(_In_ UCHAR OperationCode) {
    return OperationCode == SCSIOP_WRITE ||
        OperationCode == SCSIOP_WRITE6 ||
        OperationCode == SCSIOP_WRITE12 ||
        OperationCode == SCSIOP_WRITE16 ||
        OperationCode == SCSIOP_WRITE_VERIFY ||
        OperationCode == SCSIOP_WRITE_VERIFY12 ||
        OperationCode == SCSIOP_WRITE_VERIFY16;
}

// Returns TRUE when an IRP is clearly a write or write-like storage request.
BOOLEAN UscShouldBlockWriteRequest(_In_ PIRP Irp) {
    PIO_STACK_LOCATION stack;

    if (Irp == NULL) {
        return FALSE;
    }

    stack = IoGetCurrentIrpStackLocation(Irp);
    if (stack == NULL) {
        return FALSE;
    }

    if (stack->MajorFunction == IRP_MJ_WRITE) {
        return TRUE;
    }

    if (stack->MajorFunction == IRP_MJ_SCSI) {
        PSCSI_REQUEST_BLOCK srb = stack->Parameters.Scsi.Srb;
        return srb != NULL && srb->CdbLength > 0 &&
            UscIsWriteOperation(srb->Cdb[0]);
    }

    if (stack->MajorFunction == IRP_MJ_DEVICE_CONTROL ||
        stack->MajorFunction == IRP_MJ_INTERNAL_DEVICE_CONTROL) {
        ULONG controlCode = stack->Parameters.DeviceIoControl.IoControlCode;

        if (controlCode == IOCTL_SCSI_PASS_THROUGH ||
            controlCode == IOCTL_SCSI_PASS_THROUGH_DIRECT) {
            PSCSI_PASS_THROUGH passThrough =
                (PSCSI_PASS_THROUGH)Irp->AssociatedIrp.SystemBuffer;
            if (passThrough != NULL && passThrough->CdbLength > 0) {
                return UscIsWriteOperation(passThrough->Cdb[0]);
            }
        }
    }

    return FALSE;
}
