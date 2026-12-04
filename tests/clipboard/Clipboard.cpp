#include "clipboard/Clipboard.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <fstream>

TEST(Clipboard, fileUriEscapes) {
    EXPECT_EQ(Clipboard::fileUri("/a/b.png"), "file:///a/b.png");
    EXPECT_EQ(Clipboard::fileUri("/my pics/#1 100%.png"), "file:///my%20pics/%231%20100%25.png");
    EXPECT_EQ(Clipboard::fileUri("/żółw.jpg"), "file:///%C5%BC%C3%B3%C5%82w.jpg");
}

TEST(Clipboard, imageOffers) {
    std::string directory = (std::filesystem::temp_directory_path() / "hypriv-test-XXXXXX").string();
    ASSERT_TRUE(mkdtemp(directory.data()));

    const auto PATH = std::filesystem::path{directory} / "a b.png";
    std::ofstream{PATH, std::ios::binary} << std::string{"\x89PNG\0x", 6};

    const auto OFFERS = Clipboard::imageOffers(PATH, "image/png");
    std::filesystem::remove_all(directory);

    ASSERT_TRUE(OFFERS);
    ASSERT_EQ(OFFERS->size(), 2);

    EXPECT_EQ(OFFERS->at(0).mimeType, "image/png");
    EXPECT_EQ(OFFERS->at(0).data, (std::vector<uint8_t>{0x89, 'P', 'N', 'G', 0, 'x'}));

    const auto URI_LIST = Clipboard::fileUri(PATH) + "\r\n";
    EXPECT_EQ(OFFERS->at(1).mimeType, "text/uri-list");
    EXPECT_EQ(OFFERS->at(1).data, (std::vector<uint8_t>{URI_LIST.begin(), URI_LIST.end()}));
}

TEST(Clipboard, imageOffersOfNothing) {
    EXPECT_FALSE(Clipboard::imageOffers("/nonexistent/a.png", "image/png"));
}
