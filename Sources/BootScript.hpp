// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <array>
#include <string_view>
#include <type_traits>

namespace mayu {
// Closed list of standard text dependencies in KAG3 3.32. This is not a
// general "execute by filename" interface. Startup and init remain distinct.
enum class BootScript {
    startup, systemInitialize, config, utils, kagLayer, historyLayer, bgm, se,
    movie, conductor, animationLayer, graphicLayer, messageLayer, menus,
    defaultMover, mainWindow, updateConfig, count
};
inline constexpr std::array bootNames{
    u"startup.tjs",u"system/initialize.tjs",u"system/config.tjs",
    u"system/utils.tjs",u"system/kaglayer.tjs",u"system/historylayer.tjs",
    u"system/bgm.tjs",u"system/se.tjs",u"system/movie.tjs",u"system/conductor.tjs",
    u"system/animationlayer.tjs",u"system/graphiclayer.tjs",u"system/messagelayer.tjs",
    u"system/menus.tjs",u"system/defaultmover.tjs",u"system/mainwindow.tjs",
    u"system/updateconfig.tjs"
};
static_assert(bootNames.size()==static_cast<size_t>(BootScript::count));
inline constexpr const char16_t *bootName(BootScript member) {
    auto i=static_cast<size_t>(member);
    return i<bootNames.size() ? bootNames[i] : nullptr;
}
inline constexpr BootScript kagModule(std::u16string_view path) {
    for (size_t i=static_cast<size_t>(BootScript::config); i<bootNames.size(); ++i)
        if (path==bootNames[i]) return static_cast<BootScript>(i);
    return BootScript::count;
}
// Explicit compile-time opt-in by the linked host, independent of any script.
template<class T,class=void> struct KagEnabled : std::false_type {};
template<class T> struct KagEnabled<T,std::void_t<decltype(T::enableKagModules)>>
    : std::bool_constant<T::enableKagModules> {};
}
