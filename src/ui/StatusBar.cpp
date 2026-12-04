#include "StatusBar.hpp"
#include "BarButton.hpp"

#include "../info/Details.hpp"
#include "../info/Readable.hpp"

#include <chrono>
#include <format>
#include <numbers>
#include <ranges>
#include <vector>

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/Timer.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double HEIGHT  = 32;
constexpr double PADDING = 4;
constexpr size_t GAP     = 6;

constexpr auto   MESSAGE_TIME = std::chrono::seconds{2};

// an "i" in a circle
static void drawDetails(cairo_t* cairo) {
    cairo_set_line_width(cairo, 0.09);
    cairo_arc(cairo, 0.5, 0.5, 0.45, 0, 2 * std::numbers::pi);
    cairo_stroke(cairo);

    cairo_arc(cairo, 0.5, 0.28, 0.07, 0, 2 * std::numbers::pi);
    cairo_fill(cairo);

    cairo_rectangle(cairo, 0.455, 0.42, 0.09, 0.34);
    cairo_fill(cairo);
}

std::string UI::statusText(std::string_view name, size_t index, size_t count, const std::optional<Info::SDetails>& details, const std::optional<Vector2D>& pixelSize, double zoom) {
    std::vector<std::string> parts = {std::string{name}};

    if (count > 1)
        parts.emplace_back(std::format("{}/{}", index + 1, count));

    if (pixelSize)
        parts.emplace_back(Info::readableDimensions(*pixelSize));

    if (details && !details->mimeType.empty())
        parts.emplace_back(Info::readableFormat(details->mimeType));

    if (details)
        parts.emplace_back(Info::readableSize(details->size));

    if (pixelSize)
        parts.emplace_back(Info::readableZoom(zoom));

    return parts | std::views::join_with(std::string_view{" · "}) | std::ranges::to<std::string>();
}

CStatusBar::CStatusBar(SP<IBackend> backend, std::function<void()>&& onDetails) : m_backend(backend) {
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

    m_message = CTextBuilder::begin()
                    ->markup(false)
                    ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
                    ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1, 1}})
                    ->noEllipsize(true)
                    ->async(false)
                    ->commence();
    m_message->setVisible(false);

    m_detailsButton = makeUnique<CBarButton>(backend, HEIGHT - (PADDING * 2), CBarButton::withTextColor(backend, drawDetails), std::move(onDetails));

    // pushes the button to the end
    const auto SPACER = CNullBuilder::begin()->commence();
    SPACER->setGrow(true);

    m_layout->addChild(m_text);
    m_layout->addChild(SPACER);
    m_layout->addChild(m_message);
    m_layout->addChild(m_detailsButton->element());
    m_background->addChild(m_layout);
}

CStatusBar::~CStatusBar() {
    if (m_messageTimer)
        m_messageTimer->cancel();
}

SP<IElement> CStatusBar::element() const {
    return m_background;
}

void CStatusBar::setDetailsShown(bool shown) {
    m_detailsButton->setSelected(shown);
}

void CStatusBar::setText(std::string&& text) {
    // it's set a lot while dragging, and it's a new texture every time
    if (text == m_shown)
        return;

    m_shown = std::move(text);
    m_text->setText(std::string{m_shown});
}

void CStatusBar::showMessage(std::string&& message) {
    // e.g. a key pressed again, it'd be shown twice in a row
    if (!m_messages.empty() && m_messages.back() == message)
        return;

    m_messages.emplace_back(std::move(message));

    // the rest wait for the one that's shown
    if (m_messages.size() == 1)
        showFirstMessage();
}

void CStatusBar::showFirstMessage() {
    m_message->setText(std::string{m_messages.front()});
    m_message->setVisible(true);

    m_messageTimer = m_backend->addTimer(MESSAGE_TIME, [this] {
        m_messages.pop_front();

        if (m_messages.empty())
            m_message->setVisible(false);
        else
            showFirstMessage();
    });
}
