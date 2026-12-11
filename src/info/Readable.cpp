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

// ITU-T H.273
constexpr auto PRIMARIES = std::to_array<std::pair<uint8_t, std::string_view>>({
    {1, "BT.709"},
    {4, "BT.470 M"},
    {5, "BT.601 (625 lines)"},
    {6, "BT.601 (525 lines)"},
    {7, "SMPTE 240M"},
    {8, "Generic film"},
    {9, "BT.2020"},
    {10, "CIE XYZ"},
    {11, "DCI-P3"},
    {12, "Display P3"},
    {22, "EBU Tech 3213"},
});

constexpr auto TRANSFERS = std::to_array<std::pair<uint8_t, std::string_view>>({
    {1, "BT.709"},
    {4, "Gamma 2.2"},
    {5, "Gamma 2.8"},
    {6, "BT.601"},
    {7, "SMPTE 240M"},
    {8, "Linear"},
    {9, "Logarithmic (100:1)"},
    {10, "Logarithmic (316:1)"},
    {11, "xvYCC"},
    {12, "BT.1361"},
    {13, "sRGB"},
    {14, "BT.2020 (10-bit)"},
    {15, "BT.2020 (12-bit)"},
    {16, "PQ"},
    {17, "SMPTE 428"},
    {18, "HLG"},
});

template <typename T>
static std::string readableCodePoint(const T& names, uint8_t code) {
    for (const auto& [value, name] : names) {
        if (value == code)
            return std::string{name};
    }

    return std::format("Unknown ({})", code);
}

std::string Info::readableSize(uintmax_t bytes) {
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

std::string Info::readablePrimaries(uint8_t primaries) {
    return readableCodePoint(PRIMARIES, primaries);
}

std::string Info::readableTransfer(uint8_t transfer) {
    return readableCodePoint(TRANSFERS, transfer);
}

std::string Info::readableLuminance(double luminance) {
    return std::format("{:g} nits", luminance);
}
