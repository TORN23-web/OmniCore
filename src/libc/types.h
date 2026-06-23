#pragma once

typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;
typedef signed char        int8_t;
typedef signed short       int16_t;
typedef signed int         int32_t;
typedef signed long long   int64_t;
typedef uint32_t           size_t;
typedef int32_t            ssize_t;
typedef int32_t            ptrdiff_t;

#define nullptr 0
#define NULL 0

#define true  1
#define false 0

typedef uint8_t  bool;

enum : uint32_t {
    SCREEN_WIDTH  = 1024,
    SCREEN_HEIGHT = 768,
    SCREEN_BPP    = 4,
    SCREEN_PITCH  = SCREEN_WIDTH * SCREEN_BPP
};

constexpr uint32_t COLOR(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return (uint32_t(a) << 24) | (uint32_t(b) << 16) | (uint32_t(g) << 8) | uint32_t(r);
}

namespace Color {
    constexpr uint32_t Black       = COLOR(0, 0, 0);
    constexpr uint32_t White       = COLOR(255, 255, 255);
    constexpr uint32_t Red         = COLOR(220, 50, 50);
    constexpr uint32_t Green       = COLOR(50, 200, 80);
    constexpr uint32_t Blue        = COLOR(50, 100, 220);
    constexpr uint32_t Transparent = COLOR(0, 0, 0, 0);

    constexpr uint32_t GlassTint   = COLOR(180, 200, 230, 40);
    constexpr uint32_t GlassBorder = COLOR(255, 255, 255, 60);
    constexpr uint32_t GlassShine  = COLOR(255, 255, 255, 30);

    constexpr uint32_t DesktopBG    = COLOR(15, 15, 25);
    constexpr uint32_t PanelBG      = COLOR(20, 20, 35, 200);
    constexpr uint32_t AccentColor  = COLOR(100, 150, 255);
    constexpr uint32_t TextColor    = COLOR(230, 235, 245);
    constexpr uint32_t TextDim      = COLOR(140, 150, 170);
    constexpr uint32_t WindowTitle  = COLOR(30, 30, 50, 220);
    constexpr uint32_t ButtonHover  = COLOR(100, 150, 255, 50);
    constexpr uint32_t ButtonNormal = COLOR(60, 70, 100, 80);
}
