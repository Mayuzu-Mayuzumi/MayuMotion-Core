// SPDX-License-Identifier: MPL-2.0
#ifndef MM_ARCHIVE_INPUT_H
#define MM_ARCHIVE_INPUT_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

// Borrowed during a linked runtime's start call. Bytes are untrusted until
// the runtime verifies the original signatures and authentication policy.
typedef struct {
    int fd;
    uint64_t length;
} MMArchiveFile;
typedef struct {
    MMArchiveFile archive, signature;
} MMArchiveInput;

// Borrow a pinned game directory descriptor. The name is a single XP3
// filename selected by the linked host. Opening the pair does not verify it.
int mm_archive_open_at(MMArchiveInput *input, int directory, const char *name);
int mm_archive_open(MMArchiveInput *input, const char *root);
int mm_archive_read(const MMArchiveFile *file, uint64_t offset, void *dst, size_t count);
void mm_archive_close(MMArchiveInput *input);
#ifdef __cplusplus
}
#endif
#endif
