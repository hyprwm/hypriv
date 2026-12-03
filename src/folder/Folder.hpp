#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

// the images next to one, oldest first. Read once
class CFolder {
  public:
    // the image is in it, even if it doesn't look like one
    explicit CFolder(const std::filesystem::path& image);
    ~CFolder() = default;

    // absolute
    const std::filesystem::path& current() const;

    // around at the ends
    void   next();
    void   previous();

    size_t index() const;
    size_t count() const;

  private:
    std::vector<std::filesystem::path> m_images;
    size_t                             m_index = 0;
};
