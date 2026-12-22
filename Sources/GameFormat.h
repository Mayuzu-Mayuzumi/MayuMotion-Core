// SPDX-License-Identifier: MPL-2.0
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
// Pass only regular, nonempty filenames from one directory.
unsigned mm_format_marker(const char *basename);
const char *mm_format_candidates(unsigned markers);
#ifdef __cplusplus
}
#endif
