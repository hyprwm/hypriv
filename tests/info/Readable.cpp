#include "info/Readable.hpp"

#include <gtest/gtest.h>

#include <ctime>

using namespace Info;

TEST(Readable, size) {
    EXPECT_EQ(readableSize(0), "0 B");
    EXPECT_EQ(readableSize(999), "999 B");
    EXPECT_EQ(readableSize(1000), "1.0 kB");
    EXPECT_EQ(readableSize(3'400'000), "3.4 MB");
    EXPECT_EQ(readableSize(999'960), "1.0 MB");
    EXPECT_EQ(readableSize(1'500'000'000), "1.5 GB");
    EXPECT_EQ(readableSize(2'000'000'000'000'000), "2000.0 TB");
}

TEST(Readable, dimensions) {
    EXPECT_EQ(readableDimensions({4000, 3000}), "4000 × 3000");
}

TEST(Readable, zoom) {
    EXPECT_EQ(readableZoom(0.45), "45%");
    EXPECT_EQ(readableZoom(1), "100%");
    EXPECT_EQ(readableZoom(32), "3200%");
}

TEST(Readable, format) {
    EXPECT_EQ(readableFormat("image/jpeg"), "JPEG");
    EXPECT_EQ(readableFormat("image/x-ms-bmp"), "BMP");
    EXPECT_EQ(readableFormat("image/x-something"), "image/x-something");
    EXPECT_EQ(readableFormat(""), "");
}

// in whatever timezone this is
TEST(Readable, time) {
    std::tm local = {.tm_sec = 9, .tm_min = 8, .tm_hour = 7, .tm_mday = 6, .tm_mon = 4, .tm_year = 123, .tm_isdst = -1};

    EXPECT_EQ(readableTime(std::mktime(&local)), "2023-05-06 07:08");
}

TEST(Readable, codePoints) {
    EXPECT_EQ(readablePrimaries(9), "BT.2020");
    EXPECT_EQ(readablePrimaries(12), "Display P3");
    EXPECT_EQ(readablePrimaries(200), "Unknown (200)");

    EXPECT_EQ(readableTransfer(13), "sRGB");
    EXPECT_EQ(readableTransfer(16), "PQ");
    EXPECT_EQ(readableTransfer(2), "Unknown (2)");
}

TEST(Readable, luminance) {
    EXPECT_EQ(readableLuminance(1000), "1000 nits");
    EXPECT_EQ(readableLuminance(0.005), "0.005 nits");
    EXPECT_EQ(readableLuminance(203.5), "203.5 nits");
}
