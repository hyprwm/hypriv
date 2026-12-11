#pragma once

#include <cstdint>
#include <iosfwd>
#include <optional>
#include <span>
#include <string>

namespace Info {
    // ITU-T H.273 code points
    struct SCicp {
        uint8_t primaries = 0;
        uint8_t transfer  = 0;
        bool    fullRange = true;
    };

    // in cd/m²
    struct SMasteringLuminance {
        double min = 0;
        double max = 0;
    };

    // in cd/m²
    struct SContentLightLevel {
        double maxCll  = 0;
        double maxFall = 0;
    };

    // how the pixels are stored and meant to be seen. Empty or unset if it's not known
    struct SColor {
        // per channel
        std::optional<uint8_t> bitDepth;

        // e.g. "RGB" or "Gray + alpha"
        std::string channels;

        // the description of the ICC profile, e.g. "Display P3"
        std::string                        profile;

        std::optional<SCicp>               cicp;
        std::optional<SMasteringLuminance> mastering;
        std::optional<SContentLightLevel>  lightLevel;
    };

    // reads up to the pixels, not the whole file
    void readPngColor(SColor& color, std::istream& png);

    void readIccProfile(SColor& color, std::span<const uint8_t> icc);
}
