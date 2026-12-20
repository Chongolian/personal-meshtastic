#pragma once

#if defined(HELTEC_MESH_NODE_T114) && defined(MODERN_HOME)
#include "UIRenderer.h"
#include "NavigationWheel.h"
#include "graphics/ScreenFonts.h"
#include "graphics/TFTColorRegions.h"
#include "graphics/TFTPalette.h"

namespace graphics::ModernViews
{
using TFTPalette::rgb565;
constexpr uint16_t background = rgb565(10, 16, 29);
constexpr uint16_t panel = rgb565(16, 26, 43);
constexpr uint16_t mint = rgb565(151, 244, 196);
constexpr uint16_t secondary = rgb565(181, 201, 219);
constexpr uint16_t amber = rgb565(255, 203, 91);
constexpr uint16_t divider = rgb565(48, 68, 87);
constexpr uint16_t white = rgb565(245, 248, 252);

inline bool enabled(OLEDDisplay *display)
{
    return display->getWidth() == 240 && display->getHeight() == 135;
}

struct Page {
    OLEDDisplay *display;
    int x;
    int y;

    void colors(int left, int top, int width, int height, uint16_t foreground, uint16_t bg = background) const
    {
        registerTFTColorRegionDirect(x + left, y + top, width, height, foreground, bg);
    }

    void text(int left, int top, int width, const char *value, const uint8_t *font = ArialMT_Plain_16,
              bool right = false) const
    {
        char clipped[96];
        display->setColor(WHITE);
        display->setTextAlignment(TEXT_ALIGN_LEFT);
        display->setFont(font);
        UIRenderer::truncateStringWithEmotes(display, value, clipped, sizeof(clipped), width);
        int offset = right ? width - UIRenderer::measureStringWithEmotes(display, clipped) : 0;
        UIRenderer::drawStringWithEmotes(display, x + left + offset, y + top, clipped, font[1] + 1, 1, false);
    }

    void header(const char *title, const char *battery) const
    {
        colors(0, 0, 240, 135, white);
        colors(0, 0, 240, 27, white, panel);
        text(7, 0, NavigationWheel::headerX - 10, title, ArialMT_Plain_24);
        text(177, 3, 56, battery, ArialMT_Plain_16, true);
        line(27);
    }

    void line(int top) const
    {
        display->setColor(WHITE);
        display->drawHorizontalLine(x + 7, y + top, 226);
        colors(7, top, 226, 1, divider);
    }

    void label(int left, int top, int width, const char *value, bool right = false) const
    {
        text(left, top, width, value, ArialMT_Plain_16, right);
        colors(left, top, width, 19, mint);
    }

    void reading(int left, int top, int width, const char *caption, const char *value) const
    {
        label(left, top, width, caption);
        text(left, top + 19, width, value, ArialMT_Plain_24);
    }

    void bar(int top, int percent, uint16_t accent) const
    {
        display->setColor(WHITE);
        display->drawRect(x + 7, y + top, 226, 8);
        colors(7, top, 226, 8, divider);
        const int fill = (222 * percent + 50) / 100;
        if (fill > 0) {
            display->fillRect(x + 9, y + top + 2, fill, 4);
            colors(9, top + 2, fill, 4, accent);
        }
    }

    void centered(int top, const char *value, const uint8_t *font) const
    {
        display->setFont(font);
        const int width = UIRenderer::measureStringWithEmotes(display, value);
        if (width <= 226)
            text((240 - width) / 2, top, width, value, font);
        else
            text(7, top, 226, value, font);
    }
};

inline void messageCard(OLEDDisplay *display, int x, int y, int width, int height, bool outgoing)
{
    registerTFTColorRegionDirect(x, y, width, height, white, panel);
    const int edge = outgoing ? x + width - 1 : x;
    display->drawVerticalLine(edge, y, height);
    registerTFTColorRegionDirect(edge, y, 1, height, mint, panel);
}

inline void peers(const Page &page, bool location, const char *battery)
{
    page.header(location ? "Node List" : "Nodes", battery);
    page.label(7, 29, 133, location ? "DISTANCE" : "LAST HEARD");
    page.label(145, 29, 88, location ? "BEARING" : "SNR", true);
}

inline void peerRow(const Page &page, int index, bool location, const char *name, const char *detail,
                    const char *right, const char *rightDetail)
{
    const int row = 47 + index * 36;
    page.text(7, row, location ? 88 : 143, name);
    if (location)
        page.text(96, row + 3, 68, detail);
    else
        page.text(9, row + 16, 128, detail, ArialMT_Plain_16);
    page.text(location ? 168 : 151, row + 2, location ? 65 : 82, right, ArialMT_Plain_16, true);
    if (!location) {
        page.text(151, row + 16, 82, rightDetail, ArialMT_Plain_16, true);
        page.colors(7, row + 17, 226, 16, secondary);
    }
    if (index == 0)
        page.line(81);
}

inline void gps(const Page &page, const char *battery, const char *status, const char *satellites, const char *altitude,
                const char *heading)
{
    page.header("GPS", battery);
    page.label(7, 29, 134, "STATUS");
    page.label(151, 29, 82, "SATS");
    page.text(7, 45, 140, status, ArialMT_Plain_24);
    page.text(151, 45, 82, satellites, ArialMT_Plain_24);
    page.line(74);
    page.label(7, 76, 115, "ALTITUDE");
    page.label(133, 76, 100, "HEADING");
    page.text(7, 92, 115, altitude, ArialMT_Plain_24);
    page.text(133, 92, 100, heading, ArialMT_Plain_24);
}

inline void radio(const Page &page, const char *battery, const char *region, const char *preset, const char *frequency,
                  int utilization, bool transmit)
{
    page.header("LoRa", battery);
    page.reading(7, 29, 65, "REGION", region);
    page.reading(76, 29, 157, "PRESET", preset);
    page.line(76);
    char status[20];
    snprintf(status, sizeof(status), "%d%%", utilization);
    page.label(7, 78, 153, transmit ? "CHANNEL USE" : "TX DISABLED");
    if (transmit) {
        page.text(161, 78, 72, status, ArialMT_Plain_16, true);
        page.bar(99, utilization, utilization >= 60 ? amber : mint);
    }
    page.text(7, 111, 226, frequency);
}

inline void system(const Page &page, const char *battery, const char *version, const char *uptime, const char *connection,
                   int heapPercent)
{
    page.header("System", battery);
    page.label(7, 29, 153, "HEAP USED");
    char percentage[12];
    snprintf(percentage, sizeof(percentage), "%d%%", heapPercent);
    page.text(160, 29, 73, percentage, ArialMT_Plain_16, true);
    page.bar(52, heapPercent, heapPercent >= 80 ? amber : mint);
    page.line(64);
    page.label(7, 67, 136, "FIRMWARE");
    page.text(7, 87, 138, version);
    page.reading(149, 67, 84, "UPTIME", uptime);
    page.text(7, 110, 226, connection);
}

inline void favorite(const Page &page, const char *battery, const char *name, const char *heard, const char *snr,
                     const char *distance)
{
    page.header("Favorite", battery);
    page.text(7, 31, 226, name, ArialMT_Plain_24);
    page.text(7, 57, 226, heard);
    page.line(78);
    page.reading(7, 81, 111, "SNR", snr);
    page.reading(131, 81, 102, "DISTANCE", distance);
}

inline void clock(const Page &page, const char *battery, const char *time, const char *date)
{
    page.header("Clock", battery);
    const uint8_t *font = ArialMT_Plain_24;
    page.display->setFont(font);
    const int width = page.display->getStringWidth(time);
    const int scale = width <= 113 ? 2 : 1;
    const int rasterHeight = (font[1] + 7) / 8;
    int cursor = page.x + (240 - width * scale) / 2;
    for (const char *c = time; *c; ++c) {
        const int index = static_cast<unsigned char>(*c) - font[2];
        if (index < 0 || index >= font[3])
            continue;
        const uint8_t *entry = font + 4 + index * 4;
        const unsigned offset = (entry[0] << 8) | entry[1];
        if (offset != 0xffff) {
            const uint8_t *glyph = font + 4 + font[3] * 4 + offset;
            for (int i = 0; i < entry[2]; ++i) {
                for (int bit = 0; bit < 8; ++bit) {
                    if (glyph[i] & (1 << bit))
                        page.display->fillRect(cursor + (i / rasterHeight) * scale,
                                               page.y + 33 + ((i % rasterHeight) * 8 + bit) * scale, scale, scale);
                }
            }
        }
        cursor += entry[3] * scale;
    }
    page.centered(96, date, ArialMT_Plain_16);
}

} // namespace graphics::ModernViews
#endif
