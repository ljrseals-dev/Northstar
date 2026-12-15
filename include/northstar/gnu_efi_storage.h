#ifndef NORTHSTAR_GNU_EFI_STORAGE_H
#define NORTHSTAR_GNU_EFI_STORAGE_H

#include "northstar/efi_storage.h"

/*
 * GNU-EFI 4.x binding for the callback seam in efi_storage.h.
 *
 * Pass an already-open EFI_FILE_PROTOCOL root directory as the context
 * argument to ns_marker_store_update(). Paths are ASCII UEFI paths rooted
 * at that directory (for example, "\\EFI\\NORTHSTAR\\marker-a").
 *
 * This adapter does not choose a volume, create parent directories, or
 * select marker paths. The caller must run it before ExitBootServices.
 */
const ns_storage_ops *ns_gnu_efi_storage_ops(void);

#endif
