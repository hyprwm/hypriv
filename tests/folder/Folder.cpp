#include "folder/Folder.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <cstdlib>
#include <fstream>

class CFolderTest : public testing::Test {
  protected:
    void SetUp() override {
        std::string path = (std::filesystem::temp_directory_path() / "hypriv-test-XXXXXX").string();
        ASSERT_TRUE(mkdtemp(path.data()));
        m_directory = path;
    }

    void TearDown() override {
        std::filesystem::remove_all(m_directory);
    }

    // modified at seconds since the epoch
    std::filesystem::path add(std::string_view name, int64_t modified) {
        const auto PATH = m_directory / name;
        std::ofstream{PATH} << "x";
        std::filesystem::last_write_time(PATH, std::chrono::file_clock::from_sys(std::chrono::sys_seconds{std::chrono::seconds{modified}}));
        return PATH;
    }

    std::filesystem::path m_directory;
};

TEST_F(CFolderTest, oldestFirst) {
    const auto B = add("b.png", 100);
    const auto A = add("a.jpg", 300);
    const auto C = add("c.webp", 200);

    CFolder    folder{C};
    EXPECT_EQ(folder.count(), 3);
    EXPECT_EQ(folder.index(), 1);
    EXPECT_EQ(folder.current(), C);

    folder.next();
    EXPECT_EQ(folder.current(), A);

    folder.previous();
    folder.previous();
    EXPECT_EQ(folder.current(), B);
}

TEST_F(CFolderTest, theSameTimeIsByName) {
    const auto B = add("b.png", 100);
    const auto A = add("a.png", 100);

    CFolder    folder{B};
    EXPECT_EQ(folder.index(), 1);

    folder.next();
    EXPECT_EQ(folder.current(), A);
}

TEST_F(CFolderTest, wrapsAround) {
    const auto A = add("a.png", 100);
    const auto B = add("b.png", 200);

    CFolder    folder{B};
    folder.next();
    EXPECT_EQ(folder.current(), A);

    folder.previous();
    EXPECT_EQ(folder.current(), B);
}

TEST_F(CFolderTest, onlyImages) {
    const auto A = add("a.PNG", 100);
    add("notes.txt", 200);
    add("b", 300);
    std::filesystem::create_directory(m_directory / "c.png");

    CFolder folder{A};
    EXPECT_EQ(folder.count(), 1);
    EXPECT_EQ(folder.current(), A);

    folder.next();
    EXPECT_EQ(folder.current(), A);
}

TEST_F(CFolderTest, theImageIsAlwaysThere) {
    add("a.png", 100);
    const auto ODD = add("photo.raw", 200);

    CFolder    folder{ODD};
    EXPECT_EQ(folder.count(), 2);
    EXPECT_EQ(folder.current(), ODD);
}

TEST_F(CFolderTest, pathsAreAbsolute) {
    const auto A = add("a.png", 100);
    const auto B = add("b.png", 200);

    const auto CWD = std::filesystem::current_path();
    std::filesystem::current_path(m_directory);

    CFolder folder{"a.png"};
    std::filesystem::current_path(CWD);

    EXPECT_EQ(folder.current(), A);

    folder.next();
    EXPECT_EQ(folder.current(), B);
}
