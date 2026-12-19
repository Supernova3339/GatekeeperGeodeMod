#include "notify.hpp"

#include <fryy_55.amber/classes/QuickNotification.hpp>

void notify::toast(geode::ZStringView text, geode::NotificationIcon icon, float time) {
    if (auto note = amber::QuickNotification::create(text, icon, time)) { note->show(); }
}
