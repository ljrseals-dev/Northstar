#include <efi.h>
#include <efilib.h>

#include "northstar/gnu_efi_storage.h"

#define NS_EFI_PATH_CAPACITY 256U

_Static_assert(sizeof(EFI_STATUS) == sizeof(uintptr_t),
               "EFI_STATUS must preserve native-width status values");
_Static_assert(sizeof(UINTN) == sizeof(size_t),
               "UINTN and size_t must have matching widths");

static EFI_FILE_PROTOCOL *storage_root(void *context) {
    return (EFI_FILE_PROTOCOL *)context;
}

/*
 * The transaction core currently carries paths as narrow strings. Restrict
 * the binding to ASCII and convert each byte to one CHAR16 code unit. Paths
 * must be absolute within the supplied root and fit the fixed local buffer.
 * This intentionally avoids allocation and locale-dependent conversion.
 */
static EFI_STATUS make_efi_path(const char *path,
                                CHAR16 out[NS_EFI_PATH_CAPACITY]) {
    size_t i;

    if (path == 0 || path[0] != '\\')
        return EFI_INVALID_PARAMETER;

    for (i = 0; i < NS_EFI_PATH_CAPACITY; ++i) {
        unsigned char ch = (unsigned char)path[i];
        if (ch == 0) {
            out[i] = 0;
            return i > 1U ? EFI_SUCCESS : EFI_INVALID_PARAMETER;
        }
        if (ch > 0x7fU || ch == '/')
            return EFI_INVALID_PARAMETER;
        if (i + 1U == NS_EFI_PATH_CAPACITY)
            return EFI_BAD_BUFFER_SIZE;
        out[i] = (CHAR16)ch;
    }

    return EFI_BAD_BUFFER_SIZE;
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
    EFI_FILE_INFO info;
    EFI_STATUS status;
    UINTN info_size = (UINTN)(SIZE_OF_EFI_FILE_INFO + sizeof(CHAR16));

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
     * CREATE does not truncate an existing file. SetInfo(FileSize=0) is
     * required before writing the new fixed-size marker. FileName is empty
     * because the handle already identifies the file being modified.
     */
    info.Size = (UINT64)info_size;
    info.FileSize = 0;
    info.PhysicalSize = 0;
    info.CreateTime.Year = 0;
    info.CreateTime.Month = 0;
    info.CreateTime.Day = 0;
    info.CreateTime.Hour = 0;
    info.CreateTime.Minute = 0;
    info.CreateTime.Second = 0;
    info.CreateTime.Pad1 = 0;
    info.CreateTime.Nanosecond = 0;
    info.CreateTime.TimeZone = 0;
    info.CreateTime.Daylight = 0;
    info.CreateTime.Pad2 = 0;
    info.LastAccessTime = info.CreateTime;
    info.ModificationTime = info.CreateTime;
    info.Attribute = 0;
    info.FileName[0] = 0;

    status = uefi_call_wrapper(file->SetInfo, 4, file, &gEfiFileInfoGuid,
                               info_size, &info);
    if (EFI_ERROR(status)) {
        (void)uefi_call_wrapper(file->Close, 1, file);
        return (uintptr_t)status;
    }

    *handle = file;
    return (uintptr_t)EFI_SUCCESS;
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
