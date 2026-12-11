#include "ui/DetailsPanel.hpp"
#include "info/Details.hpp"
#include "info/Readable.hpp"

#include <gtest/gtest.h>

using namespace UI;

static std::vector<std::string> titles(const std::vector<SDetailSection>& sections) {
    std::vector<std::string> result;
    for (const auto& s : sections) {
        result.emplace_back(s.title);
    }

    return result;
}

static std::vector<std::string> labels(const SDetailSection& section) {
    std::vector<std::string> result;
    for (const auto& r : section.rows) {
        result.emplace_back(r.label);
    }

    return result;
}

TEST(DetailsPanel, fileAndImage) {
    const Info::SDetails DETAILS  = {.path = "/a/b/c.jpg", .size = 5, .modified = 1'700'000'000, .mimeType = "image/jpeg"};
    const auto           SECTIONS = detailSections("c.jpg", DETAILS, Hyprutils::Math::Vector2D{4000, 3000});

    ASSERT_EQ(titles(SECTIONS), (std::vector<std::string>{"File", "Image"}));

    EXPECT_EQ(labels(SECTIONS[0]), (std::vector<std::string>{"Name", "Folder", "Size", "Modified"}));
    EXPECT_EQ(SECTIONS[0].rows[0].value, "c.jpg");
    EXPECT_EQ(SECTIONS[0].rows[1].value, "/a/b");
    EXPECT_EQ(SECTIONS[0].rows[2].value, "5 B");
    EXPECT_EQ(SECTIONS[0].rows[3].value, Info::readableTime(1'700'000'000));

    EXPECT_EQ(labels(SECTIONS[1]), (std::vector<std::string>{"Format", "Dimensions"}));
    EXPECT_EQ(SECTIONS[1].rows[0].value, "JPEG");
    EXPECT_EQ(SECTIONS[1].rows[1].value, "4000 × 3000");
}

TEST(DetailsPanel, onlyWhatsKnown) {
    const auto SECTIONS = detailSections("c.jpg", std::nullopt, std::nullopt);

    ASSERT_EQ(titles(SECTIONS), (std::vector<std::string>{"File"}));
    EXPECT_EQ(labels(SECTIONS[0]), (std::vector<std::string>{"Name"}));
}

TEST(DetailsPanel, metadataIsGrouped) {
    const Info::SDetails DETAILS = {
        .metadata =
            {
                {.family = "Exif", .group = "Image", .label = "Manufacturer", .value = "Hypr"},
                {.family = "Exif", .group = "Photo", .label = "Exposure Time", .value = "1/200 s"},
                {.family = "Exif", .group = "Image", .label = "Model", .value = "Cat"},
                {.family = "Xmp", .group = "dc", .label = "Title", .value = "A cat"},
            },
    };

    const auto SECTIONS = detailSections("c.jpg", DETAILS, std::nullopt);

    ASSERT_EQ(titles(SECTIONS), (std::vector<std::string>{"File", "Exif · Image", "Exif · Photo", "Xmp · dc"}));
    EXPECT_EQ(labels(SECTIONS[1]), (std::vector<std::string>{"Manufacturer", "Model"}));
    EXPECT_EQ(SECTIONS[1].rows[1].value, "Cat");
}

TEST(DetailsPanel, color) {
    const Info::SDetails DETAILS = {
        .color =
            {
                .bitDepth   = 16,
                .channels   = "RGB",
                .profile    = "Rec. 2100 PQ",
                .cicp       = Info::SCicp{.primaries = 9, .transfer = 16, .fullRange = true},
                .mastering  = Info::SMasteringLuminance{.min = 0.005, .max = 1000},
                .lightLevel = Info::SContentLightLevel{.maxCll = 400, .maxFall = 100},
            },
        .metadata = {{.family = "Exif", .group = "Image", .label = "Manufacturer", .value = "Hypr"}},
    };

    const auto SECTIONS = detailSections("c.png", DETAILS, std::nullopt);

    ASSERT_EQ(titles(SECTIONS), (std::vector<std::string>{"File", "Color", "Exif · Image"}));

    std::vector<std::pair<std::string, std::string>> rows;
    for (const auto& r : SECTIONS[1].rows) {
        rows.emplace_back(r.label, r.value);
    }

    EXPECT_EQ(rows,
              (std::vector<std::pair<std::string, std::string>>{
                  {"Bit depth", "16-bit"},
                  {"Channels", "RGB"},
                  {"Profile", "Rec. 2100 PQ"},
                  {"Primaries", "BT.2020"},
                  {"Transfer", "PQ"},
                  {"Range", "Full"},
                  {"Mastering luminance", "0.005 nits – 1000 nits"},
                  {"MaxCLL", "400 nits"},
                  {"MaxFALL", "100 nits"},
              }));
}

TEST(DetailsPanel, onlyTheColorThatsKnown) {
    const Info::SDetails DETAILS  = {.color = {.bitDepth = 8}};
    const auto           SECTIONS = detailSections("c.png", DETAILS, std::nullopt);

    ASSERT_EQ(titles(SECTIONS), (std::vector<std::string>{"File", "Color"}));
    EXPECT_EQ(labels(SECTIONS[1]), (std::vector<std::string>{"Bit depth"}));
}
