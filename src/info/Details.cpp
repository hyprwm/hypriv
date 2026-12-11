#include "Details.hpp"

#include "../helpers/Logger.hpp"

#include <chrono>
#include <fstream>
#include <string_view>

#include <exiv2/exiv2.hpp>

using namespace Info;

static void logExiv2(int level, const char* message) {
    auto view = std::string_view{message};
    while (view.ends_with('\n')) {
        view.remove_suffix(1);
    }

    g_logger->log(LOG_DEBUG, "exiv2: {}", view);
}

// exif, iptc or xmp. Exif has what some of the others need to be printed
template <typename T>
static void addMetadata(SDetails& details, const T& data, const Exiv2::ExifData& exif) {
    for (const auto& datum : data) {
        details.metadata.emplace_back(SMetadatum{
            .family = datum.familyName(),
            .group  = datum.groupName(),
            .label  = datum.tagLabel().empty() ? datum.tagName() : datum.tagLabel(),
            .value  = datum.print(&exif),
        });
    }
}

// what exiv2 knows
static void addImageDetails(SDetails& details) {
    Exiv2::LogMsg::setHandler(logExiv2);

    try {
        const auto IMAGE = Exiv2::ImageFactory::open(details.path.string());
        details.mimeType = IMAGE->mimeType();

        // it might not be able to, the type is still something
        IMAGE->readMetadata();

        addMetadata(details, IMAGE->exifData(), IMAGE->exifData());
        addMetadata(details, IMAGE->iptcData(), IMAGE->exifData());
        addMetadata(details, IMAGE->xmpData(), IMAGE->exifData());

        if (IMAGE->iccProfileDefined())
            readIccProfile(details.color, {IMAGE->iccProfile().c_data(), IMAGE->iccProfile().size()});
    } catch (const Exiv2::Error& e) { g_logger->log(LOG_DEBUG, "exiv2 can't read {}: {}", details.path.string(), e.what()); }
}

// what exiv2 doesn't know. After the ICC profile, PNG's cICP overrides its own
static void addPngDetails(SDetails& details) {
    if (details.mimeType != "image/png")
        return;

    std::ifstream png{details.path, std::ios::binary};
    readPngColor(details.color, png);
}

std::expected<SDetails, std::string> Info::readDetails(const std::filesystem::path& path) {
    std::error_code error;
    SDetails        details = {.path = std::filesystem::absolute(path, error)};
    if (error)
        return std::unexpected(error.message());

    details.size = std::filesystem::file_size(details.path, error);
    if (error)
        return std::unexpected(error.message());

    const auto MODIFIED = std::filesystem::last_write_time(details.path, error);
    if (error)
        return std::unexpected(error.message());

    details.modified = std::chrono::system_clock::to_time_t(std::chrono::file_clock::to_sys(MODIFIED));

    addImageDetails(details);
    addPngDetails(details);

    return details;
}
