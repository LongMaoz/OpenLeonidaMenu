#pragma once

#include "ol/ol.hpp"

/* The minimap as a circle or with square corners. */

enum class MinimapShape : int32_t { Normal, Circle, Square };

inline int32_t minimapShape;
inline constexpr const char *minimapShapeNames[] = {"普通", "圆形", "方形", nullptr};

inline constexpr ol::Item minimapShapeItem =
    ol::Choice("小地图形状", minimapShape, minimapShapeNames)
        .needs(ol::needs<ol::addresses::gfxRelease, menu::addresses::mapPartClass, menu::addresses::mapDrawingClass,
                         menu::values::hudPartParent, menu::values::hudPartBox, menu::values::hudPartChildren,
                         menu::values::mapPartDrawing, menu::values::mapPartInner, menu::values::mapPartIcons,
                         menu::values::mapCorners, menu::values::mapPlayer, menu::values::mapOutline,
                         menu::values::mapEdges, menu::addresses::mapSettings, menu::values::mapTilt,
                         menu::values::mapScale, menu::values::mapPartCloseness, menu::values::mapPartView>)
        .about("角落里的小地图看起来如何");

/* How close the minimap is. The circle takes over from the game's own way to set it. */
inline int32_t minimapZoom;
inline constexpr const char *minimapZoomNames[] = {"普通", "远", "更远", nullptr};
inline constexpr float minimapScales[] = {1.0F, 0.6F, 0.3F};

inline bool isMinimapRound() {
    return static_cast<MinimapShape>(minimapShape) == MinimapShape::Circle && minimapShapeItem.isAvailable();
}

extern const ol::Feature minimapShapeFeature;
