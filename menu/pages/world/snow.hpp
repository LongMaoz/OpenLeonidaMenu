#pragma once

#include "ol/ol.hpp"

/* Two rows of the weather menu. */
extern bool snowyGround;
extern int32_t snowfall;

inline constexpr const char *snowfallNames[] = {"自然", "小", "大", "暴风雪", nullptr};

inline constexpr auto snowyGroundNeeds =
    ol::listOf<menu::addresses::groundCover, menu::addresses::groundCoverSand, menu::addresses::groundCoverSnow,
               menu::addresses::groundCoverTexture, menu::addresses::groundNoiseTexture, menu::values::coverKind,
               menu::values::coverPicture, menu::values::coverSnowSettings, menu::values::coverSnowPasses,
               menu::values::coverCenter, menu::values::coverIsFull, menu::values::coverResource>;

inline constexpr auto snowfallNeeds =
    ol::listOf<menu::addresses::drops, menu::addresses::dropKinds, menu::addresses::dropKindCount,
               menu::addresses::dropsDrawn, menu::addresses::dropsWetness, menu::addresses::snowLevel>;

extern const ol::Feature snowFeature;
