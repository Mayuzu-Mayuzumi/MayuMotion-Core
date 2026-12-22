// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <vector>
#include <functional>
#include <zlib.h>
#include "VerifiedArchive.h"
#include "BootScript.hpp"

namespace mayu {
enum class StartupResult {
    ok, invalidSet, inputFailed, missing, ambiguous, unsupported,
    invalidSize, readFailed, checksumMismatch, executionFailed, protectedMember
};

// Optional linked host decision for playback only. The host must confirm
// the edition, original entitlement and standard member format on this
// exact verified mount. No caller-provided files or exported byte streams.
using PlaybackCheck = int (*)(MMVerifiedArchive *const *, size_t, unsigned);

// Called only inside MMSignedSetRuntime::start after original authorization.
// Pass the primary XP3 mount from the live verified scope, never a filename.
// Standard members only. The consumer must use these bytes synchronously,
// never reopen a path. Adler-32 is a format check, not authorization.
template<class Mount, class Consume>
StartupResult readBootScript(BootScript script, Mount& primary, MMVerifiedArchive *const *handles,
                          size_t count, Consume consume, PlaybackCheck playback = nullptr) noexcept {
    using R = StartupResult;
    const auto *target=bootName(script);
    if (!target) return R::unsupported;
    if (!handles || !count) return R::invalidSet;
    auto healthy = [&]() {
        for (size_t i=0; i<count; ++i)
            if (!handles[i] || mm_verified_status(handles[i])) return false;
        return true;
    };
    bool executing = false;
    try {
        if (!healthy()) return R::inputFailed;
        const auto n = primary.GetCount();
        auto index = n;
        for (unsigned i=0; i<n; ++i) {
            if (!(primary.GetName(i) == target)) continue;
            if (index != n) return R::ambiguous;
            index = i;
        }
        if (index == n) return R::missing;
        // XP3 info flags belong to the file, independently of segment compression.
        // Preserve unknown flags as unsupported, even alongside known metadata.
        const auto flags = primary.GetInfoFlags(index);
        constexpr uint32_t protectedBit = uint32_t{1} << 31; // TVP_XP3_FILE_PROTECTED
        if (flags & ~protectedBit) return R::unsupported;
        // Xp3Tool.md distinguishes in-engine playback from extraction.
        // Retain the original flags and the engine's own stream policy.
        if (flags & protectedBit) {
            if (!playback || playback(handles, count, index) != 1)
                return R::protectedMember;
            if (!healthy()) return R::inputFailed;
        }
        const auto length = primary.GetItem(index).OrgSize;
        if (!length || length > 8u*1024*1024) return R::invalidSize;
        const auto expected = primary.GetFileHash(index);
        std::vector<uint8_t> bytes(static_cast<size_t>(length));
        {
            auto raw = primary.CreateStreamByIndex(index);
            std::unique_ptr<std::remove_pointer_t<decltype(raw)>> stream(raw);
            if (!stream || stream->GetSize() != length) return R::invalidSize;
            size_t pos = 0;
            while (pos < bytes.size()) {
                unsigned request = static_cast<unsigned>(std::min<size_t>(65536, bytes.size()-pos));
                auto got = stream->Read(bytes.data()+pos, request);
                if (!got || got > request) return R::readFailed;
                pos += got;
            }
        }
        if (!healthy()) return R::inputFailed;
        if (adler32(1, bytes.data(), static_cast<uInt>(bytes.size())) != expected)
            return R::checksumMismatch;
        executing = true;
        bool ok = consume(static_cast<const uint8_t*>(bytes.data()), bytes.size());
        if (!healthy()) return R::inputFailed;
        return ok ? R::ok : R::executionFailed;
    } catch (...) { return executing ? R::executionFailed : R::readFailed; }
}

template<class Mount, class Consume>
StartupResult readStartup(Mount& primary, MMVerifiedArchive *const *handles,
                          size_t count, Consume consume, PlaybackCheck playback = nullptr) noexcept {
    return readBootScript(BootScript::startup, primary, handles, count,
                          std::ref(consume), playback);
}
}
