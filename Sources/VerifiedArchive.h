// SPDX-License-Identifier: MPL-2.0
#ifndef MM_VERIFIED_ARCHIVE_H
#define MM_VERIFIED_ARCHIVE_H
#include "ArchiveInput.h"
#ifdef __cplusplus
extern "C" {
#endif
// Opaque, read-only signed bytes. Does not provide game authentication.
typedef struct MMVerifiedArchive MMVerifiedArchive;
// Public key must be independently pinned by the host, DER PKCS#1 format.
int32_t mm_verified_open(const MMArchiveInput *pair, const uint8_t *key, size_t keySize,
                         MMVerifiedArchive **out);
uint64_t mm_verified_length(const MMVerifiedArchive *stream);
// Shared failure state, including for reads served from a verified cache.
// Zero means no read error observed. It does not confer authorization.
int32_t mm_verified_status(const MMVerifiedArchive *stream);
// Exact reads up to 8 MiB. On error no bytes are delivered. Abort on error.
// A failed I/O or block check invalidates further data reads on this handle,
// including reads through other cursors. A new session must verify again.
int32_t mm_verified_read(const MMVerifiedArchive *stream, uint64_t offset, void *dst, size_t size);
// Call once, only after all readers have stopped.
void mm_verified_release(MMVerifiedArchive *stream);
#ifdef __cplusplus
}
#endif
#endif
