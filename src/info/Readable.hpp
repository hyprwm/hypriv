#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>

#include <hyprutils/math/Vector2D.hpp>

namespace Info {
    // e.g. "3.4 MB"
    std::string readableSize(uintmax_t bytes);

    // e.g. "4000 × 3000"
    std::string readableDimensions(const Hyprutils::Math::Vector2D& size);

    // e.g. "45%"
    std::string readableZoom(double zoom);

    // e.g. "JPEG" for "image/jpeg". The mime type if it's not known
    std::string readableFormat(std::string_view mimeType);

    // e.g. "2023-05-06 07:08", in the local time
    std::string readableTime(std::time_t time);

    // e.g. "BT.2020", for an H.273 code point. "Unknown (n)" if it's not known
    std::string readablePrimaries(uint8_t primaries);

    // e.g. "PQ", for an H.273 code point. "Unknown (n)" if it's not known
    std::string readableTransfer(uint8_t transfer);

    // e.g. "1000 nits", from cd/m²
    std::string readableLuminance(double luminance);
}
