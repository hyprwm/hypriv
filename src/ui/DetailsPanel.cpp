#include "DetailsPanel.hpp"
#include "Shorten.hpp"

#include "../info/Details.hpp"
#include "../info/Readable.hpp"

#include <algorithm>
#include <filesystem>
#include <format>

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/ScrollArea.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double WIDTH       = 340;
constexpr double PADDING     = 12;
constexpr double SCROLLBAR   = 12;
constexpr size_t SECTION_GAP = 16;
constexpr size_t ROW_GAP     = 6;
constexpr float  LABEL_ALPHA = 0.6F;

// some are binary blobs, thousands of bytes long
constexpr size_t MAX_VALUE_LINES  = 6;
constexpr size_t MAX_VALUE_LENGTH = 300;

static void      addMetadata(std::vector<UI::SDetailSection>& sections, const Info::SDetails& details) {
    for (const auto& datum : details.metadata) {
        const auto TITLE   = std::format("{} · {}", datum.family, datum.group);
        auto       section = std::ranges::find(sections, TITLE, &UI::SDetailSection::title);

        if (section == sections.end())
            section = sections.insert(sections.end(), UI::SDetailSection{.title = TITLE});

        section->rows.emplace_back(datum.label, datum.value);
    }
}

static void addColor(std::vector<UI::SDetailSection>& sections, const Info::SColor& color) {
    UI::SDetailSection section = {.title = "Color"};

    if (color.bitDepth)
        section.rows.emplace_back("Bit depth", std::format("{}-bit", *color.bitDepth));

    if (!color.channels.empty())
        section.rows.emplace_back("Channels", color.channels);

    if (!color.profile.empty())
        section.rows.emplace_back("Profile", color.profile);

    if (color.cicp) {
        section.rows.emplace_back("Primaries", Info::readablePrimaries(color.cicp->primaries));
        section.rows.emplace_back("Transfer", Info::readableTransfer(color.cicp->transfer));
        section.rows.emplace_back("Range", color.cicp->fullRange ? "Full" : "Limited");
    }

    if (color.mastering)
        section.rows.emplace_back("Mastering luminance", std::format("{} – {}", Info::readableLuminance(color.mastering->min), Info::readableLuminance(color.mastering->max)));

    if (color.lightLevel) {
        section.rows.emplace_back("MaxCLL", Info::readableLuminance(color.lightLevel->maxCll));
        section.rows.emplace_back("MaxFALL", Info::readableLuminance(color.lightLevel->maxFall));
    }

    if (!section.rows.empty())
        sections.emplace_back(std::move(section));
}

std::vector<UI::SDetailSection> UI::detailSections(std::string_view name, const std::optional<Info::SDetails>& details, const std::optional<Vector2D>& pixelSize) {
    SDetailSection file  = {.title = "File", .rows = {{"Name", std::string{name}}}};
    SDetailSection image = {.title = "Image"};

    if (details) {
        file.rows.emplace_back("Folder", details->path.parent_path().string());
        file.rows.emplace_back("Size", Info::readableSize(details->size));
        file.rows.emplace_back("Modified", Info::readableTime(details->modified));

        if (!details->mimeType.empty())
            image.rows.emplace_back("Format", Info::readableFormat(details->mimeType));
    }

    if (pixelSize)
        image.rows.emplace_back("Dimensions", Info::readableDimensions(*pixelSize));

    std::vector<SDetailSection> sections = {std::move(file)};

    if (!image.rows.empty())
        sections.emplace_back(std::move(image));

    if (details) {
        addColor(sections, details->color);
        addMetadata(sections, *details);
    }

    return sections;
}

CDetailsPanel::CDetailsPanel(SP<IBackend> backend) : m_backend(backend) {
    const auto WEAK = m_backend;

    m_background = CRectangleBuilder::begin()
                       ->color([WEAK] { return WEAK->getPalette()->m_colors.base; })
                       ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {WIDTH, 1.0}})
                       ->commence();

    const auto SCROLL = CScrollAreaBuilder::begin()->scrollY(true)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();

    m_layout = CColumnLayoutBuilder::begin()->gap(SECTION_GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1, 1}})->commence();
    m_layout->setMargin(PADDING);

    SCROLL->addChild(m_layout);
    m_background->addChild(SCROLL);
}

SP<IElement> CDetailsPanel::element() const {
    return m_background;
}

void CDetailsPanel::setSections(const std::vector<UI::SDetailSection>& sections) {
    m_layout->clearChildren();

    for (const auto& s : sections) {
        m_layout->addChild(makeSection(s));
    }
}

SP<IElement> CDetailsPanel::makeSection(const UI::SDetailSection& section) {
    const auto WEAK           = m_backend;
    const auto WIDTH_FOR_TEXT = WIDTH - (PADDING * 2) - SCROLLBAR;

    const auto MAKE_TEXT = [&](std::string&& text, CFontSize&& size, colorFn&& color) {
        return CTextBuilder::begin()
            ->text(std::move(text))
            ->fontSize(std::move(size))
            ->color(std::move(color))
            ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1, 1}})
            ->clampSize({WIDTH_FOR_TEXT, 0.0})
            ->markup(false)
            ->noEllipsize(true)
            ->commence();
    };

    const auto TEXT_COLOR  = [WEAK] { return WEAK->getPalette()->m_colors.text; };
    const auto LABEL_COLOR = [WEAK] {
        auto color = WEAK->getPalette()->m_colors.text;
        color.a *= LABEL_ALPHA;
        return color;
    };

    const auto LAYOUT =
        CColumnLayoutBuilder::begin()->gap(ROW_GAP)->align(HT_LAYOUT_ALIGN_START)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1, 1}})->commence();

    LAYOUT->addChild(MAKE_TEXT(std::string{section.title}, CFontSize{CFontSize::HT_FONT_H3}, TEXT_COLOR));

    for (const auto& row : section.rows) {
        const auto ROW = CColumnLayoutBuilder::begin()->align(HT_LAYOUT_ALIGN_START)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_AUTO, {1, 1}})->commence();

        ROW->addChild(MAKE_TEXT(std::string{row.label}, CFontSize{CFontSize::HT_FONT_SMALL}, LABEL_COLOR));
        ROW->addChild(MAKE_TEXT(UI::shorten(row.value, MAX_VALUE_LINES, MAX_VALUE_LENGTH), CFontSize{CFontSize::HT_FONT_TEXT}, TEXT_COLOR));

        LAYOUT->addChild(ROW);
    }

    return LAYOUT;
}
