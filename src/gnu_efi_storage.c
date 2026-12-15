#include <efi.h>
#include <efilib.h>

#include "northstar/gnu_efi_storage.h"
#include "northstar/uefi_path.h"

#define NS_EFI_PATH_CAPACITY NS_UEFI_PATH_CAPACITY

_Static_assert(sizeof(EFI_STATUS) == sizeof(uintptr_t),
               "EFI_STATUS must preserve native-width status values");
_Static_assert(sizeof(UINTN) == sizeof(size_t),
               "UINTN and size_t must have matching widths");
_Static_assert(sizeof(CHAR16) == sizeof(uint16_t),
               "CHAR16 and uint16_t must have matching widths");

static EFI_FILE_PROTOCOL *storage_root(void *context) {
    return (EFI_FILE_PROTOCOL *)context;
}

static EFI_STATUS make_efi_path(const char *path,
                                CHAR16 out[NS_EFI_PATH_CAPACITY]) {
    uint16_t units[NS_EFI_PATH_CAPACITY];
    ns_uefi_path_result result;
    size_t i;

    result = ns_uefi_path_to_utf16(path, units);
    if (result == NS_UEFI_PATH_INVALID)
        return EFI_INVALID_PARAMETER;
    if (result == NS_UEFI_PATH_TOO_LONG)
        return EFI_BAD_BUFFER_SIZE;

    for (i = 0; i < NS_EFI_PATH_CAPACITY; ++i)
        out[i] = (CHAR16)units[i];
    return EFI_SUCCESS;
}

static uintptr_t ns_efi_open_read(void *context, const char *path,
                                  void **handle) {
    EFI_FILE_PROTOCOL *root = storage_root(context);
    EFI_FILE_PROTOCOL *file = 0;
    CHAR16 efi_path[NS_EFI_PATH_CAPACITY];
    EFI_STATUS status;

    if (handle == 0 || root == 0)
        return (uintptr_t)EFI_INVALID_PARAMETER;
    *handle = 0;

    status = make_efi_path(path, efi_path);
    if (EFI_ERROR(status))
        return (uintptr_t)status;

    status = uefi_call_wrapper(root->Open, 5, root, &file, efi_path,
                               EFI_FILE_MODE_READ, 0);
    if (status == EFI_NOT_FOUND)
        return (uintptr_t)NS_STORAGE_NOT_FOUND;
    if (EFI_ERROR(status))
        return (uintptr_t)status;
    if (file == 0)
        return (uintptr_t)EFI_DEVICE_ERROR;

    *handle = file;
    return (uintptr_t)EFI_SUCCESS;
}

static uintptr_t ns_efi_open_write_truncate(void *context, const char *path,
                                            void **handle) {
    EFI_FILE_PROTOCOL *root = storage_root(context);
    EFI_FILE_PROTOCOL *file = 0;
    CHAR16 efi_path[NS_EFI_PATH_CAPACITY];
    union {
        EFI_FILE_INFO alignment;
        UINT8 bytes[SIZE_OF_EFI_FILE_INFO +
                    NS_EFI_PATH_CAPACITY * sizeof(CHAR16)];
    } info_storage;
    EFI_FILE_INFO *info = (EFI_FILE_INFO *)(void *)info_storage.bytes;
    EFI_STATUS status;
    UINTN info_size = (UINTN)sizeof(info_storage.bytes);
    UINTN name_units;
    UINTN i;
    int terminated = 0;

    if (handle == 0 || root == 0)
        return (uintptr_t)EFI_INVALID_PARAMETER;
    *handle = 0;

    status = make_efi_path(path, efi_path);
    if (EFI_ERROR(status))
        return (uintptr_t)status;

    status = uefi_call_wrapper(root->Open, 5, root, &file, efi_path,
                               EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE |
                                   EFI_FILE_MODE_CREATE,
                               0);
    if (EFI_ERROR(status))
        return (uintptr_t)status;
    if (file == 0)
        return (uintptr_t)EFI_DEVICE_ERROR;

    /*
     * CREATE does not truncate an existing file. Read the current EFI_FILE_INFO
     * first so SetInfo preserves the existing filename and attributes; an
     * empty FileName is the root-directory representation, not this file's
     * name. The fixed buffer accommodates the maximum accepted basename.
     */
    status = uefi_call_wrapper(file->GetInfo, 4, file, &gEfiFileInfoGuid,
                               &info_size, info);
    if (EFI_ERROR(status))
        goto close_on_error;

    if (info_size > sizeof(info_storage.bytes) ||
        info_size < SIZE_OF_EFI_FILE_INFO + sizeof(CHAR16) ||
        (info_size - SIZE_OF_EFI_FILE_INFO) % sizeof(CHAR16) != 0 ||
        info->Size != (UINT64)info_size) {
        status = EFI_DEVICE_ERROR;
        goto close_on_error;
    }

    name_units = (info_size - SIZE_OF_EFI_FILE_INFO) / sizeof(CHAR16);
    for (i = 0; i < name_units; ++i) {
        if (info->FileName[i] == 0) {
            terminated = 1;
            break;
        }
    }
    if (!terminated) {
        status = EFI_DEVICE_ERROR;
        goto close_on_error;
    }

    info->FileSize = 0;
    status = uefi_call_wrapper(file->SetInfo, 4, file, &gEfiFileInfoGuid,
                               info_size, info);
    if (EFI_ERROR(status))
        goto close_on_error;

    *handle = file;
    return (uintptr_t)EFI_SUCCESS;

close_on_error:
    (void)uefi_call_wrapper(file->Close, 1, file);
    return (uintptr_t)status;
}

static uintptr_t ns_efi_read(void *context, void *handle, uint8_t *buffer,
                             size_t capacity, size_t *bytes_read) {
    EFI_FILE_PROTOCOL *file = (EFI_FILE_PROTOCOL *)handle;
    UINTN amount;
    EFI_STATUS status;

    (void)context;
    if (file == 0 || buffer == 0 || bytes_read == 0 ||
        capacity > (size_t)~(UINTN)0)
        return (uintptr_t)EFI_INVALID_PARAMETER;

    *bytes_read = 0;
    amount = (UINTN)capacity;
    status = uefi_call_wrapper(file->Read, 3, file, &amount, buffer);
    *bytes_read = (size_t)amount;
    return (uintptr_t)status;
}

static uintptr_t ns_efi_write(void *context, void *handle,
                              const uint8_t *buffer, size_t length,
                              size_t *bytes_written) {
    EFI_FILE_PROTOCOL *file = (EFI_FILE_PROTOCOL *)handle;
    UINTN amount;
    EFI_STATUS status;

    (void)context;
    if (file == 0 || buffer == 0 || bytes_written == 0 ||
        length > (size_t)~(UINTN)0)
        return (uintptr_t)EFI_INVALID_PARAMETER;

    *bytes_written = 0;
    amount = (UINTN)length;
    status = uefi_call_wrapper(file->Write, 3, file, &amount,
                               (VOID *)(UINTN)buffer);
    *bytes_written = (size_t)amount;
    return (uintptr_t)status;
}

static uintptr_t ns_efi_flush(void *context, void *handle) {
    EFI_FILE_PROTOCOL *file = (EFI_FILE_PROTOCOL *)handle;
    (void)context;
    if (file == 0)
        return (uintptr_t)EFI_INVALID_PARAMETER;
    return (uintptr_t)uefi_call_wrapper(file->Flush, 1, file);
}

static uintptr_t ns_efi_close(void *context, void *handle) {
    EFI_FILE_PROTOCOL *file = (EFI_FILE_PROTOCOL *)handle;
    (void)context;
    if (file == 0)
        return (uintptr_t)EFI_INVALID_PARAMETER;
    return (uintptr_t)uefi_call_wrapper(file->Close, 1, file);
}

const ns_storage_ops *ns_gnu_efi_storage_ops(void) {
    static const ns_storage_ops ops = {
        ns_efi_open_read,
        ns_efi_open_write_truncate,
        ns_efi_read,
        ns_efi_write,
        ns_efi_flush,
        ns_efi_close
    };
    return &ops;
}
