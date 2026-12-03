#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include <string_view>

namespace Info {
    // e.g. "3.4 MB"
    std::string readableSize(uintmax_t bytes);

    // e.g. "45%"
    std::string readableZoom(double zoom);

    // e.g. "JPEG" for "image/jpeg". The mime type if it's not known
    std::string readableFormat(std::string_view mimeType);

    // e.g. "2023-05-06 07:08", in the local time
    std::string readableTime(std::time_t time);
}
