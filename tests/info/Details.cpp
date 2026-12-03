#include "info/Details.hpp"

#include <gtest/gtest.h>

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
}

TEST_F(CDetailsTest, missingFilesFail) {
    EXPECT_FALSE(readDetails(m_directory / "nope.png"));
}
