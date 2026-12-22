// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "BootScript.hpp"
#include <atomic>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <string>

namespace mayu {
// Local KAG initialization services. No file logging or host command line.
// One app instance per process for the single-project player.
class KagBootContext {
    using Clock=std::chrono::steady_clock;
    const Clock::time_point start=Clock::now();
    static inline std::atomic_flag locked=ATOMIC_FLAG_INIT;
    bool ownsLock=false;
    std::bitset<bootNames.size()> seen;
public:
    unsigned notices=0, messages=0;
    KagBootContext()=default;
    KagBootContext(const KagBootContext&)=delete;
    KagBootContext& operator=(const KagBootContext&)=delete;
    ~KagBootContext() { if (ownsLock) locked.clear(); }
    bool acquire() {
        if (locked.test_and_set()) return false;
        ownsLock=true;
        return true;
    }
    bool accept(const std::u16string& path) {
        auto i=static_cast<size_t>(kagModule(path));
        if (i>=seen.size() || seen.test(i)) return false;
        seen.set(i);
        return true;
    }
    int64_t ticks() const {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
    }
};
}
