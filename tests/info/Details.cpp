#include "info/Details.hpp"
#include "Bytes.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>

#include <exiv2/exiv2.hpp>

using namespace Info;

class CDetailsTest : public testing::Test {
  protected:
    void SetUp() override {
        std::string path = (std::filesystem::temp_directory_path() / "hypriv-test-XXXXXX").string();
        ASSERT_TRUE(mkdtemp(path.data()));
        m_directory = path;
    }

    void TearDown() override {
        std::filesystem::remove_all(m_directory);
    }

    std::filesystem::path m_directory;
};

TEST_F(CDetailsTest, readsAnImage) {
    const auto PATH = m_directory / "a.jpg";
    Exiv2::ImageFactory::create(Exiv2::ImageType::jpeg, PATH.string());

    const auto MODIFIED = std::chrono::sys_seconds{std::chrono::seconds{1'700'000'000}};
    std::filesystem::last_write_time(PATH, std::chrono::file_clock::from_sys(MODIFIED));

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    EXPECT_EQ(DETAILS->path, PATH);
    EXPECT_EQ(DETAILS->size, std::filesystem::file_size(PATH));
    EXPECT_EQ(DETAILS->modified, 1'700'000'000);
    EXPECT_EQ(DETAILS->mimeType, "image/jpeg");
}

TEST_F(CDetailsTest, readsAllTheMetadata) {
    const auto PATH  = m_directory / "a.jpg";
    const auto IMAGE = Exiv2::ImageFactory::create(Exiv2::ImageType::jpeg, PATH.string());

    IMAGE->exifData()["Exif.Image.Make"]           = "Hypr";
    IMAGE->exifData()["Exif.Photo.ExposureTime"]   = Exiv2::URational{1, 200};
    IMAGE->iptcData()["Iptc.Application2.Caption"] = "A cat";
    IMAGE->xmpData()["Xmp.xmp.CreatorTool"]        = "hypriv";
    IMAGE->writeMetadata();

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    const auto FIND = [&DETAILS](std::string_view family, std::string_view group) {
        return std::ranges::find_if(DETAILS->metadata, [&](const auto& datum) { return datum.family == family && datum.group == group; });
    };

    const auto MAKE = FIND("Exif", "Image");
    ASSERT_NE(MAKE, DETAILS->metadata.end());
    EXPECT_EQ(MAKE->label, "Manufacturer");
    EXPECT_EQ(MAKE->value, "Hypr");

    // printed the way people read it
    const auto EXPOSURE = FIND("Exif", "Photo");
    ASSERT_NE(EXPOSURE, DETAILS->metadata.end());
    EXPECT_EQ(EXPOSURE->value, "1/200 s");

    const auto CAPTION = FIND("Iptc", "Application2");
    ASSERT_NE(CAPTION, DETAILS->metadata.end());
    EXPECT_EQ(CAPTION->value, "A cat");

    const auto TOOL = FIND("Xmp", "xmp");
    ASSERT_NE(TOOL, DETAILS->metadata.end());
    EXPECT_EQ(TOOL->value, "hypriv");
}

TEST_F(CDetailsTest, readsTheColorOfPngs) {
    const auto PATH = m_directory / "a.png";
    Exiv2::ImageFactory::create(Exiv2::ImageType::png, PATH.string());

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    EXPECT_TRUE(DETAILS->color.bitDepth);
    EXPECT_FALSE(DETAILS->color.channels.empty());
}

// with an ICC profile saying it's PQ
static void writePqPng(const std::filesystem::path& path) {
    const auto IMAGE = Exiv2::ImageFactory::create(Exiv2::ImageType::png, path.string());
    const auto ICC   = Bytes::iccProfile({{"cicp", Bytes::iccCicp(9, 16, true)}});

    IMAGE->setIccProfile(Exiv2::DataBuf{Bytes::span(ICC).data(), ICC.size()});
    IMAGE->writeMetadata();
}

TEST_F(CDetailsTest, readsTheColorProfile) {
    const auto PATH = m_directory / "a.png";
    writePqPng(PATH);

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    ASSERT_TRUE(DETAILS->color.cicp);
    EXPECT_EQ(DETAILS->color.cicp->transfer, 16);
}

// the PNG says so
TEST_F(CDetailsTest, pngCicpOverridesTheProfile) {
    const auto PATH = m_directory / "a.png";
    writePqPng(PATH);

    // right after IHDR, with its length, type and CRC
    constexpr size_t IHDR_END = Bytes::PNG_SIGNATURE.size() + 25;

    std::string      png{std::istreambuf_iterator<char>{std::ifstream{PATH, std::ios::binary}.rdbuf()}, {}};
    png.insert(IHDR_END, Bytes::pngChunk("cICP", std::string{"\x01\x0D\x00\x01", 4}));
    std::ofstream{PATH, std::ios::binary} << png;

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    ASSERT_TRUE(DETAILS->color.cicp);
    EXPECT_EQ(DETAILS->color.cicp->transfer, 13);
}

TEST_F(CDetailsTest, pathsAreAbsolute) {
    const auto PATH = m_directory / "a.jpg";
    Exiv2::ImageFactory::create(Exiv2::ImageType::jpeg, PATH.string());

    const auto CWD = std::filesystem::current_path();
    std::filesystem::current_path(m_directory);

    const auto DETAILS = readDetails("a.jpg");
    std::filesystem::current_path(CWD);

    ASSERT_TRUE(DETAILS) << DETAILS.error();
    EXPECT_EQ(DETAILS->path, PATH);
}

TEST_F(CDetailsTest, filesExiv2DoesntKnowHaveNoType) {
    const auto PATH = m_directory / "a.txt";
    std::ofstream{PATH} << "hello";

    const auto DETAILS = readDetails(PATH);
    ASSERT_TRUE(DETAILS) << DETAILS.error();

    EXPECT_EQ(DETAILS->size, 5);
    EXPECT_EQ(DETAILS->mimeType, "");
    EXPECT_TRUE(DETAILS->metadata.empty());
}

TEST_F(CDetailsTest, missingFilesFail) {
    EXPECT_FALSE(readDetails(m_directory / "nope.png"));
}
