#pragma once

#if defined(HELTEC_MESH_NODE_T114) && defined(MODERN_HOME)
#include "graphics/TFTColorRegions.h"
#include "graphics/TFTPalette.h"
#include <OLEDDisplay.h>

namespace graphics::NavigationWheel
{
constexpr int width = 43;
constexpr int height = 22;
constexpr int headerX = 138;
constexpr uint32_t spinMs = 240;
constexpr uint32_t visibleMs = 900;

struct State {
    int current = -1;
    int count = 0;
    int direction = 0;
    uint32_t changedAt = 0;

    void select(int frame, int total, uint32_t now)
    {
        if (frame == current && total == count)
            return;
        direction = 0;
        if (current >= 0 && total == count && total > 1) {
            const int forward = (frame - current + total) % total;
            direction = forward <= total / 2 ? 1 : -1;
        }
        current = frame;
        count = total;
        changedAt = now;
    }

    uint32_t elapsed(uint32_t now) const { return now - changedAt; }
    bool visible(uint32_t now, bool persistent = false) const
    {
        return count > 1 && (persistent || elapsed(now) < visibleMs);
    }
    bool spinning(uint32_t now) const { return direction != 0 && elapsed(now) < spinMs; }
};

inline void draw(OLEDDisplay *display, int x, int y, const State &state, uint32_t now,
                 const uint8_t *const *icons, bool persistent = false)
{
    using namespace TFTPalette;
    constexpr uint16_t background = rgb565(16, 26, 43);
    constexpr uint16_t outline = rgb565(87, 124, 146);
    constexpr uint16_t inactive = rgb565(174, 194, 207);
    constexpr uint16_t selected = rgb565(151, 244, 196);
    if (!state.visible(now, persistent))
        return;

    display->setColor(BLACK);
    display->fillRect(x, y, width, height);
    display->setColor(WHITE);
    registerTFTColorRegionDirect(x, y, width, height, outline, background);
    display->drawLine(x + 3, y + 15, x + 11, y + 19);
    display->drawHorizontalLine(x + 11, y + 19, 21);
    display->drawLine(x + 31, y + 19, x + 39, y + 15);

    constexpr int slotX[] = {1, 9, 21, 33, 41};
    constexpr int slotY[] = {14, 11, 8, 11, 14};
    constexpr int slotSize[] = {4, 7, 10, 7, 4};
    const int elapsed = state.spinning(now) ? static_cast<int>(state.elapsed(now)) : spinMs;
    const int oldWeight = spinMs - elapsed;
    // For two pages the previous and next icons would name the same page.
    const int first = state.count == 2 && state.direction < 0 ? 0 : -1;
    const int last = state.count == 2 ? first + 1 : 1;
    for (int offset = first - (state.count > 3 && oldWeight && state.direction > 0 ? 1 : 0);
         offset <= last + (state.count > 3 && oldWeight && state.direction < 0 ? 1 : 0); ++offset) {
        const int end = offset + 2;
        const int start = end + (oldWeight ? state.direction : 0);
        const auto blend = [oldWeight, elapsed](int from, int to) {
            return (from * oldWeight + to * elapsed + spinMs / 2) / spinMs;
        };
        const int size = blend(slotSize[start], slotSize[end]);
        const int left = blend(slotX[start], slotX[end]) - size / 2;
        const int top = blend(slotY[start], slotY[end]) - size / 2;
        if (left < 0 || left + size > width)
            continue;
        const auto *icon = icons[(state.current + offset + state.count) % state.count];
        if (!icon)
            continue;
        const bool focus = offset == 0 && elapsed >= static_cast<int>(spinMs / 2);
        if (focus) {
            const int chipX = x + left - 1;
            const int chipY = y + top - 1;
            display->drawRect(chipX, chipY, size + 2, size + 2);
            registerTFTColorRegionDirect(chipX, chipY, size + 2, size + 2, selected, background);
        } else {
            registerTFTColorRegionDirect(x + left, y + top, size, size, inactive, background);
        }
        for (int column = 0; column < size; ++column) {
            const int bit = column * 8 / size;
            for (int row = 0; row < size; ++row) {
                if (pgm_read_byte(icon + row * 8 / size) & (1u << bit))
                    display->setPixel(x + left + column, y + top + row);
            }
        }
    }
}
} // namespace graphics::NavigationWheel
#endif
