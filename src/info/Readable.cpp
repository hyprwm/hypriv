#include "Readable.hpp"

#include <array>
#include <format>
#include <utility>

constexpr std::array SIZE_UNITS = {"B", "kB", "MB", "GB", "TB"};

constexpr auto       FORMATS = std::to_array<std::pair<std::string_view, std::string_view>>({
    {"image/jpeg", "JPEG"},
    {"image/png", "PNG"},
    {"image/webp", "WebP"},
    {"image/gif", "GIF"},
    {"image/avif", "AVIF"},
    {"image/jxl", "JPEG XL"},
    {"image/bmp", "BMP"},
    {"image/x-ms-bmp", "BMP"},
    {"image/tiff", "TIFF"},
    {"image/heif", "HEIF"},
    {"image/svg+xml", "SVG"},
});

std::string          Info::readableSize(uintmax_t bytes) {
    if (bytes < 1000)
        return std::format("{} B", bytes);

    double value = bytes;
    size_t unit  = 0;

    // not 999.95, that'd be "1000.0"
    while (value >= 999.95 && unit + 1 < SIZE_UNITS.size()) {
        value /= 1000;
        ++unit;
    }

    return std::format("{:.1f} {}", value, SIZE_UNITS[unit]);
}

std::string Info::readableDimensions(const Hyprutils::Math::Vector2D& size) {
    return std::format("{:.0f} × {:.0f}", size.x, size.y);
}

std::string Info::readableZoom(double zoom) {
    return std::format("{:.0f}%", zoom * 100);
}

std::string Info::readableFormat(std::string_view mimeType) {
    for (const auto& [mime, name] : FORMATS) {
        if (mime == mimeType)
            return std::string{name};
    }

    return std::string{mimeType};
}

std::string Info::readableTime(std::time_t time) {
    std::tm local = {};
    localtime_r(&time, &local);

    // not std::chrono, it throws if there is no timezone database
    std::string result(32, '\0');
    result.resize(std::strftime(result.data(), result.size(), "%Y-%m-%d %H:%M", &local));

    return result;
}
