#pragma once

#include "ModernViews.h"
#if defined(HELTEC_MESH_NODE_T114) && defined(MODERN_HOME)
#include "PowerStatus.h"
#include "gps/GeoCoord.h"
#include "gps/RTC.h"
#include "meshUtils.h"

namespace graphics::ModernViews
{
inline void batteryText(char (&text)[12])
{
    if (powerStatus && powerStatus->getHasBattery())
        snprintf(text, sizeof(text), "%u%%%s", static_cast<unsigned>(powerStatus->getBatteryChargePercent()),
                 powerStatus->getIsCharging() ? "+" : "");
    else
        snprintf(text, sizeof(text), "%s", powerStatus && powerStatus->getHasUSB() ? "USB" : "--");
}

inline void ageText(uint32_t lastHeard, char *out, size_t size)
{
    const auto now = getValidTime(RTCQuality::RTCQualityDevice);
    if (!lastHeard || !now || now < lastHeard) {
        snprintf(out, size, "--");
        return;
    }
    const unsigned minutes = (now - lastHeard) / 60;
    if (minutes < 60)
        snprintf(out, size, "%u min ago", minutes);
    else if (minutes < 1440)
        snprintf(out, size, "%u h ago", minutes / 60);
    else
        snprintf(out, size, "%u d ago", minutes / 1440);
}

inline bool peerPosition(const meshtastic_NodeInfoLite *node, char *dist, size_t distSize, char *bearing,
                         size_t bearingSize)
{
    snprintf(dist, distSize, "--");
    snprintf(bearing, bearingSize, "--");
    auto *self = nodeDB->getMeshNode(nodeDB->getNodeNum());
    meshtastic_PositionLite own, peer;
    if (!self || !node || !nodeDB->hasValidPosition(self) || !nodeDB->hasValidPosition(node) ||
        !nodeDB->copyNodePosition(self->num, own) || !nodeDB->copyNodePosition(node->num, peer))
        return false;
    const double lat = DegD(own.latitude_i), lon = DegD(own.longitude_i);
    const double peerLat = DegD(peer.latitude_i), peerLon = DegD(peer.longitude_i);
    const double meters = GeoCoord::latLongToMeter(lat, lon, peerLat, peerLon);
    const bool imperial = config.display.units == meshtastic_Config_DisplayConfig_DisplayUnits_IMPERIAL;
    if (imperial)
        snprintf(dist, distSize, "%.1f mi", meters / 1609.344);
    else if (meters < 1000)
        snprintf(dist, distSize, "%.0f m", meters);
    else
        snprintf(dist, distSize, "%.1f km", meters / 1000.0);
    const double degrees = GeoCoord::bearing(lat, lon, peerLat, peerLon) * RAD_TO_DEG;
    snprintf(bearing, bearingSize, "%03d deg", (static_cast<int>(lround(degrees)) % 360 + 360) % 360);
    return true;
}
} // namespace graphics::ModernViews
#endif
