#pragma once

#include <Geode/Geode.hpp>

namespace notify {
void toast(geode::ZStringView text, geode::NotificationIcon icon = geode::NotificationIcon::None, float time = 1.f);
}
