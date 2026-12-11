#include "info/Color.hpp"
#include "helpers/Memory.hpp"

#include <gtest/gtest.h>

#include <sstream>

using namespace Info;

constexpr std::string_view SIGNATURE = "\x89PNG\r\n\x1A\n";

static void                appendU32(std::string& out, uint32_t value) {
    out += sc<char>(value >> 24);
    out += sc<char>(value >> 16);
    out += sc<char>(value >> 8);
    out += sc<char>(value);
}

// with a zeroed CRC, nothing checks it
static std::string chunk(std::string_view type, const std::string& data) {
    std::string out;
    appendU32(out, data.size());
    out += type;
    out += data;
    appendU32(out, 0);
    return out;
}

static std::string ihdr(uint8_t bitDepth, uint8_t colorType) {
    std::string data;
    appendU32(data, 3840);
    appendU32(data, 2160);
    data += sc<char>(bitDepth);
    data += sc<char>(colorType);
    data += std::string(3, '\0');
    return chunk("IHDR", data);
}

static SColor read(const std::string& png) {
    std::istringstream stream{png};
    SColor             color;
    readPngColor(color, stream);
    return color;
}

TEST(Color, bitDepthAndChannels) {
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(16, 2) + chunk("IEND", ""));

    EXPECT_EQ(COLOR.bitDepth, 16);
    EXPECT_EQ(COLOR.channels, "RGB");

    EXPECT_EQ(read(std::string{SIGNATURE} + ihdr(8, 4)).channels, "Gray + alpha");
    EXPECT_EQ(read(std::string{SIGNATURE} + ihdr(8, 42)).channels, "");
}

TEST(Color, hdrChunks) {
    std::string mdcv(16, '\0');
    appendU32(mdcv, 10'000'000);
    appendU32(mdcv, 50);

    std::string clli;
    appendU32(clli, 4'000'000);
    appendU32(clli, 1'000'000);

    const auto COLOR = read(std::string{SIGNATURE} + ihdr(16, 2) + chunk("cICP", std::string{"\x09\x10\x00\x00", 4}) + chunk("mDCv", mdcv) + chunk("cLLi", clli));

    ASSERT_TRUE(COLOR.cicp);
    EXPECT_EQ(COLOR.cicp->primaries, 9);
    EXPECT_EQ(COLOR.cicp->transfer, 16);
    EXPECT_FALSE(COLOR.cicp->fullRange);

    ASSERT_TRUE(COLOR.mastering);
    EXPECT_DOUBLE_EQ(COLOR.mastering->min, 0.005);
    EXPECT_DOUBLE_EQ(COLOR.mastering->max, 1000);

    ASSERT_TRUE(COLOR.lightLevel);
    EXPECT_DOUBLE_EQ(COLOR.lightLevel->maxCll, 400);
    EXPECT_DOUBLE_EQ(COLOR.lightLevel->maxFall, 100);
}

// past the pixels, which can be a lot to go through
TEST(Color, stopsAtThePixels) {
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(8, 6) + chunk("IDAT", std::string(100, '\0')) + chunk("cICP", std::string{"\x09\x10\x00\x01", 4}));

    EXPECT_EQ(COLOR.bitDepth, 8);
    EXPECT_FALSE(COLOR.cicp);
}

TEST(Color, skipsWhatItDoesntWant) {
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(8, 6) + chunk("tEXt", std::string(1000, 'a')) + chunk("cICP", std::string{"\x01\x0D\x00\x01", 4}));

    ASSERT_TRUE(COLOR.cicp);
    EXPECT_EQ(COLOR.cicp->transfer, 13);
}

TEST(Color, brokenFiles) {
    EXPECT_FALSE(read("").bitDepth);
    EXPECT_FALSE(read("not a png at all").bitDepth);
    EXPECT_FALSE(read(std::string{SIGNATURE} + ihdr(16, 2).substr(0, 12)).bitDepth);

    // the wrong size
    EXPECT_FALSE(read(std::string{SIGNATURE} + chunk("cICP", "\x09\x10")).cicp);
}
