#include "Details.hpp"

#include "../helpers/Logger.hpp"

#include <chrono>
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

// what exiv2 knows
static void addImageDetails(SDetails& details) {
    Exiv2::LogMsg::setHandler(logExiv2);

    try {
        const auto IMAGE = Exiv2::ImageFactory::open(details.path.string());
        details.mimeType = IMAGE->mimeType();
    } catch (const Exiv2::Error& e) { g_logger->log(LOG_DEBUG, "exiv2 can't read {}: {}", details.path.string(), e.what()); }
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

    return details;
}
