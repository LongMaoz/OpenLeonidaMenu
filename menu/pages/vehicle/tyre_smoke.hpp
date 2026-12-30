#pragma once

#include "ol/ol.hpp"

/* Colours what the tyres of the player's vehicle throw up: smoke, but dust and spray too. */
namespace tyreSmoke {

extern int32_t color;

inline constexpr const char *colorNames[] = {
    "自然", "红色", "橙色", "黄色", "绿色", "青色", "蓝色", "紫色", "粉色", "黑色", "彩虹", nullptr,
};

/* noColor for "Natural" and "Rainbow". */
uint32_t sampleOf(const ol::Item &choice);

inline constexpr auto needed = ol::listOf<menu::addresses::effects, menu::addresses::effectsByOwner,
                                          menu::values::effectColor, ol::natives::lastVehicle>;

} // namespace tyreSmoke

extern const ol::Feature tyreSmokeFeature;
