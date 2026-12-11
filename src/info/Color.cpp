#include "Color.hpp"

#include "../helpers/Memory.hpp"

#include <array>
#include <istream>
#include <span>
#include <string_view>
#include <vector>

using namespace Info;

constexpr std::array<uint8_t, 8> PNG_SIGNATURE = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

// the ones we want are all tiny
constexpr uint32_t MAX_WANTED_CHUNK = 32;

constexpr size_t   PNG_CRC_SIZE       = 4;
constexpr double   PNG_LUMINANCE_UNIT = 0.0001;

// big endian, like everything in PNG
static uint32_t readU32(std::span<const uint8_t> bytes, size_t offset) {
    return (sc<uint32_t>(bytes[offset]) << 24) | (sc<uint32_t>(bytes[offset + 1]) << 16) | (sc<uint32_t>(bytes[offset + 2]) << 8) | bytes[offset + 3];
}

static std::string pngChannels(uint8_t colorType) {
    switch (colorType) {
        case 0: return "Gray";
        case 2: return "RGB";
        case 3: return "Indexed";
        case 4: return "Gray + alpha";
        case 6: return "RGBA";
        default: return "";
    }
}

static void readPngChunk(SColor& color, std::string_view type, std::span<const uint8_t> data) {
    if (type == "IHDR" && data.size() == 13) {
        color.bitDepth = data[8];
        color.channels = pngChannels(data[9]);
    }

    if (type == "cICP" && data.size() == 4)
        color.cicp = SCicp{.primaries = data[0], .transfer = data[1], .fullRange = data[3] != 0};

    // after the chromaticities of the primaries and the white point
    if (type == "mDCv" && data.size() == 24)
        color.mastering = SMasteringLuminance{.min = readU32(data, 20) * PNG_LUMINANCE_UNIT, .max = readU32(data, 16) * PNG_LUMINANCE_UNIT};

    if (type == "cLLi" && data.size() == 8)
        color.lightLevel = SContentLightLevel{.maxCll = readU32(data, 0) * PNG_LUMINANCE_UNIT, .maxFall = readU32(data, 4) * PNG_LUMINANCE_UNIT};
}

void Info::readPngColor(SColor& color, std::istream& png) {
    std::array<uint8_t, 8> signature = {};
    if (!png.read(rc<char*>(signature.data()), signature.size()) || signature != PNG_SIGNATURE)
        return;

    // length and type
    std::array<uint8_t, 8> header = {};
    std::vector<uint8_t>   data;

    while (png.read(rc<char*>(header.data()), header.size())) {
        const auto LENGTH = readU32(header, 0);
        const auto TYPE   = std::string_view{rc<const char*>(header.data()) + 4, 4};

        // all of the color chunks come before the pixels
        if (TYPE == "IDAT" || TYPE == "IEND")
            return;

        if (LENGTH > MAX_WANTED_CHUNK) {
            png.seekg(LENGTH + PNG_CRC_SIZE, std::ios::cur);
            continue;
        }

        data.resize(LENGTH);
        if (!png.read(rc<char*>(data.data()), LENGTH))
            return;

        png.seekg(PNG_CRC_SIZE, std::ios::cur);

        readPngChunk(color, TYPE, data);
    }
}
