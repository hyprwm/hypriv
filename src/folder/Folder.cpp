#include "Folder.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

// what hyprgraphics can open
constexpr std::array<std::string_view, 9> EXTENSIONS = {".png", ".jpg", ".jpeg", ".jxl", ".webp", ".avif", ".bmp", ".gif", ".svg"};

// sorts by the time, then the name
using Entry = std::pair<std::filesystem::file_time_type, std::filesystem::path>;

static bool isImage(const std::filesystem::path& path) {
    auto extension = path.extension().string();
    std::ranges::transform(extension, extension.begin(), [](unsigned char c) { return std::tolower(c); });

    return std::ranges::contains(EXTENSIONS, extension);
}

static Entry entryOf(const std::filesystem::path& path) {
    std::error_code error;
    const auto      MODIFIED = std::filesystem::last_write_time(path, error);

    return {error ? std::filesystem::file_time_type{} : MODIFIED, path};
}

CFolder::CFolder(const std::filesystem::path& image) {
    std::error_code error;
    auto            current = std::filesystem::absolute(image, error);
    if (error)
        current = image;

    std::vector<Entry> entries = {entryOf(current)};

    // whatever can't be read is left out, the image is still there
    for (auto it = std::filesystem::directory_iterator{current.parent_path(), error}; !error && it != std::filesystem::directory_iterator{}; it.increment(error)) {
        std::error_code typeError;
        if (it->path().filename() == current.filename() || !isImage(it->path()) || !it->is_regular_file(typeError))
            continue;

        entries.emplace_back(entryOf(it->path()));
    }

    // the same time is common for copied files, hence the name
    std::ranges::sort(entries);

    m_images = entries | std::views::values | std::ranges::to<std::vector>();
    m_index  = std::ranges::find(m_images, current) - m_images.begin();
}

const std::filesystem::path& CFolder::current() const {
    return m_images.at(m_index);
}

void CFolder::next() {
    m_index = (m_index + 1) % m_images.size();
}

void CFolder::previous() {
    m_index = (m_index + m_images.size() - 1) % m_images.size();
}

size_t CFolder::index() const {
    return m_index;
}

size_t CFolder::count() const {
    return m_images.size();
}
