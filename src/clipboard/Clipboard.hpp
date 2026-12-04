#pragma once

#include <expected>
#include <filesystem>
#include <string>
#include <vector>

#include <hyprtoolkit/core/BackendServices.hpp>

namespace Clipboard {
    // e.g. file:///a%20b.png
    std::string fileUri(const std::filesystem::path& path);

    // the file as it is, and where it is for file managers
    std::expected<std::vector<Hyprtoolkit::SClipboardOffer>, std::string> imageOffers(const std::filesystem::path& path, const std::string& mimeType);
}
