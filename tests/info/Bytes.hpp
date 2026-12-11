#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// files made by hand, for what exiv2 can't write
namespace Bytes {
    constexpr std::string_view PNG_SIGNATURE = "\x89PNG\r\n\x1A\n";

    // big endian
    void appendU32(std::string& out, uint32_t value);

    // with a zeroed CRC, nothing checks it
    std::string pngChunk(std::string_view type, const std::string& data);

    // a blank header, then a table of tags, then the tags
    std::string iccProfile(const std::vector<std::pair<std::string_view, std::string>>& tags);

    // "cicp", for H.273 code points
    std::string              iccCicp(uint8_t primaries, uint8_t transfer, bool fullRange);

    std::span<const uint8_t> span(const std::string& bytes);
}
