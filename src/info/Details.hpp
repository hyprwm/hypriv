#pragma once

#include <cstdint>
#include <ctime>
#include <expected>
#include <filesystem>
#include <string>

namespace Info {
    // about an image file
    struct SDetails {
        // absolute
        std::filesystem::path path;

        uintmax_t             size     = 0;
        std::time_t           modified = 0;

        // e.g. "image/jpeg". Empty if it's not known
        std::string mimeType;
    };

    std::expected<SDetails, std::string> readDetails(const std::filesystem::path& path);
}
