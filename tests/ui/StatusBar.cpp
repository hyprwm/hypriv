#include "ui/StatusBar.hpp"
#include "info/Details.hpp"

#include <gtest/gtest.h>

using namespace UI;

TEST(StatusBar, everything) {
    const Info::SDetails DETAILS = {.size = 3'400'000, .mimeType = "image/jpeg"};

    EXPECT_EQ(statusText("a.jpg", 2, 42, DETAILS, Hyprutils::Math::Vector2D{4000, 3000}, 0.45), "a.jpg · 3/42 · 4000 × 3000 · JPEG · 3.4 MB · 45%");
}

TEST(StatusBar, onlyWhatsKnown) {
    EXPECT_EQ(statusText("a.jpg", 0, 1, std::nullopt, std::nullopt, 1), "a.jpg");
    EXPECT_EQ(statusText("a.jpg", 0, 1, Info::SDetails{.size = 5}, std::nullopt, 1), "a.jpg · 5 B");
}
