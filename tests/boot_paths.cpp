// SPDX-License-Identifier: MPL-2.0
#include "BootPaths.hpp"
#include <cassert>
using mayu::BootPaths;
int main() {
    for (auto bad : {u"data.xp3>../x",u"data.xp3>a>b",u"DATA.XP3",u"missing.xp3>x",
                     u"a//b",u"../x",u"x/.",u"/tmp/a",u"C:\\test"}) {
        try { BootPaths p(u"data.xp3",{u"data.xp3",bad}); assert(false); }
        catch (const std::invalid_argument&) {}
    }
    BootPaths p(u"data.xp3",{u"data.xp3",u"data.xp3>system/test.tjs",
                              u"data.xp3>scenario/test.tjs",u"video/test.tjs"});
    auto r=BootPaths::root;
    assert(p.placed(u"test.tjs").empty());
    assert(p.placed(u"SYSTEM\\TEST.TJS")==r+u"data.xp3>system/test.tjs");
    assert(!p.update(u"system",true) && !p.update(u"../",true));
    assert(p.update(u"system/",true) && p.update(u"scenario/",true));
    assert(p.placed(u"test.tjs")==r+u"data.xp3>scenario/test.tjs");
    assert(p.update(r+u"video/",true));
    assert(p.placed(u"test.tjs")==r+u"video/test.tjs");
    assert(p.update(r+u"video/",false));
    assert(p.placed(u"test.tjs")==r+u"data.xp3>scenario/test.tjs");
    assert(p.placed(u"file://./other/test.tjs").empty());
    assert(p.placed(u"../test.tjs").empty());
    assert(p.placed(std::u16string(u"test.tjs\0",9)).empty());
    assert(p.placed(u"file://./project/data.xp3>system/test.tjs")==r+u"data.xp3>system/test.tjs");
}
