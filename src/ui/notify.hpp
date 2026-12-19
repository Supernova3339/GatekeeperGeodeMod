#pragma once

#include <Geode/Geode.hpp>
#include <fryy_55.amber/classes/QuickNotification.hpp>

namespace notify {
inline void toast(geode::ZStringView text, geode::NotificationIcon icon = geode::NotificationIcon::None, float time = 1.f) {
    if (auto note = amber::QuickNotification::create(text, icon, time)) { note->show(); }
}
}
