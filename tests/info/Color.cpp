#include "info/Color.hpp"
#include "helpers/Memory.hpp"
#include "Bytes.hpp"

#include <gtest/gtest.h>

#include <sstream>

using namespace Info;
using Bytes::appendU32;
using Bytes::iccCicp;
using Bytes::iccProfile;
using Bytes::pngChunk;

constexpr auto     SIGNATURE = Bytes::PNG_SIGNATURE;

static std::string ihdr(uint8_t bitDepth, uint8_t colorType) {
    std::string data;
    appendU32(data, 3840);
    appendU32(data, 2160);
    data += sc<char>(bitDepth);
    data += sc<char>(colorType);
    data += std::string(3, '\0');
    return pngChunk("IHDR", data);
}

static SColor read(const std::string& png) {
    std::istringstream stream{png};
    SColor             color;
    readPngColor(color, stream);
    return color;
}

TEST(Color, bitDepthAndChannels) {
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(16, 2) + pngChunk("IEND", ""));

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

    const auto COLOR = read(std::string{SIGNATURE} + ihdr(16, 2) + pngChunk("cICP", std::string{"\x09\x10\x00\x00", 4}) + pngChunk("mDCv", mdcv) + pngChunk("cLLi", clli));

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
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(8, 6) + pngChunk("IDAT", std::string(100, '\0')) + pngChunk("cICP", std::string{"\x09\x10\x00\x01", 4}));

    EXPECT_EQ(COLOR.bitDepth, 8);
    EXPECT_FALSE(COLOR.cicp);
}

TEST(Color, skipsWhatItDoesntWant) {
    const auto COLOR = read(std::string{SIGNATURE} + ihdr(8, 6) + pngChunk("tEXt", std::string(1000, 'a')) + pngChunk("cICP", std::string{"\x01\x0D\x00\x01", 4}));

    ASSERT_TRUE(COLOR.cicp);
    EXPECT_EQ(COLOR.cicp->transfer, 13);
}

TEST(Color, brokenFiles) {
    EXPECT_FALSE(read("").bitDepth);
    EXPECT_FALSE(read("not a png at all").bitDepth);
    EXPECT_FALSE(read(std::string{SIGNATURE} + ihdr(16, 2).substr(0, 12)).bitDepth);

    // the wrong size
    EXPECT_FALSE(read(std::string{SIGNATURE} + pngChunk("cICP", "\x09\x10")).cicp);
}

static SColor readIcc(const std::string& icc) {
    SColor color;
    readIccProfile(color, Bytes::span(icc));
    return color;
}

// big endian UTF-16, each translation pointing to its text
static std::string mluc(std::u16string_view text) {
    std::string tag = std::string{"mluc"} + std::string(4, '\0');
    appendU32(tag, 1);
    appendU32(tag, 12);
    tag += "enUS";
    appendU32(tag, text.size() * 2);
    appendU32(tag, 28);

    for (const auto c : text) {
        tag += sc<char>(c >> 8);
        tag += sc<char>(c);
    }

    return tag;
}

TEST(Color, iccV4) {
    const auto COLOR = readIcc(iccProfile({{"desc", mluc(u"Écran 😺")}, {"cicp", iccCicp(9, 16, true)}}));

    EXPECT_EQ(COLOR.profile, "Écran 😺");

    ASSERT_TRUE(COLOR.cicp);
    EXPECT_EQ(COLOR.cicp->primaries, 9);
    EXPECT_EQ(COLOR.cicp->transfer, 16);
    EXPECT_TRUE(COLOR.cicp->fullRange);
}

TEST(Color, iccV2) {
    std::string desc = std::string{"desc"} + std::string(4, '\0');
    appendU32(desc, 8);
    desc += std::string{"sRGB 2.1\0", 9};

    EXPECT_EQ(readIcc(iccProfile({{"desc", desc}})).profile, "sRGB 2.1");
}

TEST(Color, brokenIccProfiles) {
    EXPECT_EQ(readIcc("").profile, "");

    // the text of the translation is past the tag
    auto desc = mluc(u"Display P3");
    desc.resize(desc.size() - 2);

    // but the rest is still there
    const auto COLOR = readIcc(iccProfile({{"desc", desc}, {"cicp", iccCicp(12, 13, true)}}));
    EXPECT_EQ(COLOR.profile, "");
    EXPECT_TRUE(COLOR.cicp);

    // the tag is past the profile
    auto icc = iccProfile({{"cicp", iccCicp(12, 13, true)}});
    icc.resize(icc.size() - 1);
    EXPECT_FALSE(readIcc(icc).cicp);
}
