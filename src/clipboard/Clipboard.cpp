#include "Clipboard.hpp"

#include "../helpers/Memory.hpp"

#include <format>
#include <fstream>
#include <iterator>

using namespace Hyprtoolkit;

// RFC 3986, and the slashes between the parts
static bool isUnreserved(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~' || c == '/';
}

std::string Clipboard::fileUri(const std::filesystem::path& path) {
    std::string uri = "file://";

    for (const unsigned char c : path.string()) {
        if (isUnreserved(c))
            uri += sc<char>(c);
        else
            uri += std::format("%{:02X}", c);
    }

    return uri;
}

std::expected<std::vector<SClipboardOffer>, std::string> Clipboard::imageOffers(const std::filesystem::path& path, const std::string& mimeType) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return std::unexpected(std::format("couldn't open {}", path.string()));

    std::vector<uint8_t> bytes{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
    if (file.bad())
        return std::unexpected(std::format("couldn't read {}", path.string()));

    // lines of a uri list end with a CRLF
    const auto                   URI_LIST = fileUri(path) + "\r\n";

    std::vector<SClipboardOffer> offers;
    offers.emplace_back(SClipboardOffer{.mimeType = mimeType, .data = std::move(bytes)});
    offers.emplace_back(SClipboardOffer{.mimeType = "text/uri-list", .data = {URI_LIST.begin(), URI_LIST.end()}});
    return offers;
}
