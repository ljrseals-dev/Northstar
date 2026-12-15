#ifndef NORTHSTAR_LOADER_POLICY_H
#define NORTHSTAR_LOADER_POLICY_H

#include "northstar/efi_storage.h"
#include "northstar/txn.h"

/*
 * Prepare one boot decision from the two persistent marker copies.
 *
 * For PENDING/PROBATION, the incremented attempt marker is persisted and
 * read-back verified before this function returns the candidate slot.
 * When the attempt limit is already exhausted, ROLLING_BACK is persisted
 * before returning the confirmed active slot.
 *
 * Outputs are written only on NS_OK. This function does not map a slot to a
 * firmware volume or kernel path. COMMITTING retains the existing state
 * machine behavior (candidate selected without another attempt); its
 * crash/fallback policy remains an explicitly open design question.
 */
ns_err ns_loader_prepare_boot(const ns_storage_ops *ops, void *context,
                              const char *path_a, const char *path_b,
                              ns_slot *out_slot, ns_marker *out_marker);

#endif
