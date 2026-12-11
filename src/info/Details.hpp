#pragma once

#include "Color.hpp"

#include <cstdint>
#include <ctime>
#include <expected>
#include <filesystem>
#include <string>
#include <vector>

namespace Info {
    // e.g. EXIF
    struct SMetadatum {
        // e.g. "Exif", "Iptc" or "Xmp"
        std::string family;

        // e.g. "Photo" or "GPSInfo"
        std::string group;

        std::string label;

        // e.g. "1/200 s". Can be long
        std::string value;
    };

    // about an image file
    struct SDetails {
        // absolute
        std::filesystem::path path;

        uintmax_t             size     = 0;
        std::time_t           modified = 0;

        // e.g. "image/jpeg". Empty if it's not known
        std::string mimeType;

        SColor      color;

        // all there is, in the order of the file
        std::vector<SMetadatum> metadata;
    };

    std::expected<SDetails, std::string> readDetails(const std::filesystem::path& path);
}
