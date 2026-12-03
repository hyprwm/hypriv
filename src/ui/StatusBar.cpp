#include "StatusBar.hpp"

#include "../info/Details.hpp"
#include "../info/Readable.hpp"

#include <format>
#include <ranges>
#include <vector>

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double HEIGHT  = 32;
constexpr double PADDING = 6;
constexpr size_t GAP     = 6;

std::string      UI::statusText(std::string_view name, const std::optional<Info::SDetails>& details, const std::optional<Vector2D>& pixelSize, double zoom) {
    std::vector<std::string> parts = {std::string{name}};

    if (pixelSize)
        parts.emplace_back(std::format("{:.0f} × {:.0f}", pixelSize->x, pixelSize->y));

    if (details && !details->mimeType.empty())
        parts.emplace_back(Info::readableFormat(details->mimeType));

    if (details)
        parts.emplace_back(Info::readableSize(details->size));

    if (pixelSize)
        parts.emplace_back(Info::readableZoom(zoom));

    return parts | std::views::join_with(std::string_view{" · "}) | std::ranges::to<std::string>();
}

CStatusBar::CStatusBar(SP<IBackend> backend) {
    const auto WEAK = WP<IBackend>{backend};

    m_background = CRectangleBuilder::begin()
                       ->color([WEAK] { return WEAK->getPalette()->m_colors.base; })
                       ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, HEIGHT}})
                       ->commence();

    m_layout = CRowLayoutBuilder::begin()->gap(GAP)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();
    m_layout->setMargin(PADDING);

    m_text = CTextBuilder::begin()
                 ->markup(false)
                 ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
                 ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1, 1}})
                 ->noEllipsize(true)
                 ->async(false)
                 ->commence();

    m_layout->addChild(m_text);
    m_background->addChild(m_layout);
}

SP<IElement> CStatusBar::element() const {
    return m_background;
}

void CStatusBar::setText(std::string&& text) {
    // it's set a lot while dragging, and it's a new texture every time
    if (text == m_shown)
        return;

    m_shown = std::move(text);
    m_text->setText(std::string{m_shown});
}
