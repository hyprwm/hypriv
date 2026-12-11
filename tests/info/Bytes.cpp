#include "Bytes.hpp"

#include "helpers/Memory.hpp"

constexpr size_t ICC_HEADER_SIZE = 128;
constexpr size_t ICC_ENTRY_SIZE  = 12;

void             Bytes::appendU32(std::string& out, uint32_t value) {
    out += sc<char>(value >> 24);
    out += sc<char>(value >> 16);
    out += sc<char>(value >> 8);
    out += sc<char>(value);
}

std::string Bytes::pngChunk(std::string_view type, const std::string& data) {
    std::string out;
    appendU32(out, data.size());
    out += type;
    out += data;
    appendU32(out, 0);
    return out;
}

std::string Bytes::iccProfile(const std::vector<std::pair<std::string_view, std::string>>& tags) {
    std::string table;
    std::string data;
    appendU32(table, tags.size());

    const auto FIRST_TAG = ICC_HEADER_SIZE + 4 + (tags.size() * ICC_ENTRY_SIZE);

    for (const auto& [signature, tag] : tags) {
        table += signature;
        appendU32(table, FIRST_TAG + data.size());
        appendU32(table, tag.size());
        data += tag;
    }

    // starts with its size, exiv2 checks it
    std::string header;
    appendU32(header, ICC_HEADER_SIZE + table.size() + data.size());
    header.resize(ICC_HEADER_SIZE);

    return header + table + data;
}

std::string Bytes::iccCicp(uint8_t primaries, uint8_t transfer, bool fullRange) {
    return std::string{"cicp"} + std::string(4, '\0') + sc<char>(primaries) + sc<char>(transfer) + '\0' + sc<char>(fullRange);
}

std::span<const uint8_t> Bytes::span(const std::string& bytes) {
    return {rc<const uint8_t*>(bytes.data()), bytes.size()};
}
