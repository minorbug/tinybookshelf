#pragma once

#include <QString>
#include <QColor>

namespace Theme {

// Colors
constexpr const char *Base      = "#1e1e2e";
constexpr const char *Surface   = "#2d2d3d";
constexpr const char *SurfaceHover = "#3d3d4d";
constexpr const char *Accent    = "#e5a649";
constexpr const char *TextPrimary   = "#e0e0e0";
constexpr const char *TextSecondary = "#8888a0";
constexpr const char *Error     = "#d94f4f";

// Font sizes
constexpr int FontSmall   = 10;
constexpr int FontNormal  = 11;
constexpr int FontMedium  = 12;
constexpr int FontLarge   = 16;

QString globalStylesheet();

} // namespace Theme
