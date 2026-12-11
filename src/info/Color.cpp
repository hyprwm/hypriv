#include "Color.hpp"

#include "../helpers/Memory.hpp"

#include <algorithm>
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

// then the number of tags, and a table of them
constexpr size_t ICC_HEADER_SIZE = 128;
constexpr size_t ICC_ENTRY_SIZE  = 12;

// the type, and 4 reserved bytes
constexpr size_t                 ICC_TAG_HEADER_SIZE = 8;

constexpr std::array<uint8_t, 4> UTF8_LEADS = {0x00, 0xC0, 0xE0, 0xF0};

// big endian, like everything in PNG and ICC
static uint32_t readU32(std::span<const uint8_t> bytes, size_t offset) {
    return (sc<uint32_t>(bytes[offset]) << 24) | (sc<uint32_t>(bytes[offset + 1]) << 16) | (sc<uint32_t>(bytes[offset + 2]) << 8) | bytes[offset + 3];
}

static uint16_t readU16(std::span<const uint8_t> bytes, size_t offset) {
    return (bytes[offset] << 8) | bytes[offset + 1];
}

static std::string_view readType(std::span<const uint8_t> bytes, size_t offset) {
    return {rc<const char*>(bytes.data()) + offset, 4};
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
        const auto TYPE   = readType(header, 4);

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

static void appendUtf8(std::string& out, uint32_t codePoint) {
    const size_t CONTINUATIONS = codePoint < 0x80 ? 0 : codePoint < 0x800 ? 1 : codePoint < 0x10000 ? 2 : 3;

    out += sc<char>(UTF8_LEADS[CONTINUATIONS] | (codePoint >> (6 * CONTINUATIONS)));

    for (size_t i = CONTINUATIONS; i > 0; --i) {
        out += sc<char>(0x80 | ((codePoint >> (6 * (i - 1))) & 0x3F));
    }
}

// big endian UTF-16
static std::string fromUtf16(std::span<const uint8_t> bytes) {
    std::string out;

    for (size_t i = 0; i + 1 < bytes.size(); i += 2) {
        uint32_t codePoint = readU16(bytes, i);

        // the high half of a surrogate pair
        if (codePoint >= 0xD800 && codePoint < 0xDC00 && i + 3 < bytes.size()) {
            codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (readU16(bytes, i + 2) - 0xDC00);
            i += 2;
        }

        appendUtf8(out, codePoint);
    }

    return out;
}

// v4 has a list of translations, v2 plain ASCII
static std::string iccDescription(std::span<const uint8_t> tag) {
    std::string description;

    if (readType(tag, 0) == "mluc" && tag.size() >= 28 && readU32(tag, 8) > 0) {
        const auto LENGTH = readU32(tag, 20);
        const auto OFFSET = readU32(tag, 24);

        if (OFFSET <= tag.size() && LENGTH <= tag.size() - OFFSET)
            description = fromUtf16(tag.subspan(OFFSET, LENGTH));
    }

    if (readType(tag, 0) == "desc" && tag.size() >= 12) {
        const auto LENGTH = readU32(tag, 8);

        if (LENGTH <= tag.size() - 12)
            description = std::string{rc<const char*>(tag.data()) + 12, LENGTH};
    }

    // they're often null-terminated
    description.resize(std::min(description.find('\0'), description.size()));

    return description;
}

static void readIccTag(SColor& color, std::string_view signature, std::span<const uint8_t> tag) {
    if (tag.size() < ICC_TAG_HEADER_SIZE)
        return;

    if (signature == "desc")
        color.profile = iccDescription(tag);

    // RGB doesn't use the matrix coefficients
    if (signature == "cicp" && readType(tag, 0) == "cicp" && tag.size() >= 12)
        color.cicp = SCicp{.primaries = tag[8], .transfer = tag[9], .fullRange = tag[11] != 0};
}

void Info::readIccProfile(SColor& color, std::span<const uint8_t> icc) {
    if (icc.size() < ICC_HEADER_SIZE + 4)
        return;

    const auto COUNT = readU32(icc, ICC_HEADER_SIZE);

    for (size_t i = 0; i < COUNT; ++i) {
        const auto ENTRY = ICC_HEADER_SIZE + 4 + (i * ICC_ENTRY_SIZE);
        if (ENTRY + ICC_ENTRY_SIZE > icc.size())
            return;

        const auto OFFSET = readU32(icc, ENTRY + 4);
        const auto SIZE   = readU32(icc, ENTRY + 8);

        if (OFFSET > icc.size() || SIZE > icc.size() - OFFSET)
            continue;

        readIccTag(color, readType(icc, ENTRY), icc.subspan(OFFSET, SIZE));
    }
}
