#include "Arrows.hpp"
#include "BarButton.hpp"

#include <hyprtoolkit/element/Null.hpp>

using namespace Hyprtoolkit;

constexpr double SIZE = 40;
constexpr double GAP  = 12;

// a chevron pointing right
static void drawNext(cairo_t* cairo) {
    cairo_set_line_width(cairo, 0.12);
    cairo_set_line_cap(cairo, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cairo, CAIRO_LINE_JOIN_ROUND);

    cairo_move_to(cairo, 0.38, 0.2);
    cairo_line_to(cairo, 0.68, 0.5);
    cairo_line_to(cairo, 0.38, 0.8);
    cairo_stroke(cairo);
}

static void drawPrevious(cairo_t* cairo) {
    cairo_translate(cairo, 1, 0);
    cairo_scale(cairo, -1, 1);
    drawNext(cairo);
}

// in the middle of an edge
static void placeOnEdge(const SP<IElement>& element, IElement::ePositionFlag edge, double offset) {
    element->setPositionMode(IElement::HT_POSITION_ABSOLUTE);
    element->setPositionFlag(edge, true);
    element->setPositionFlag(IElement::HT_POSITION_FLAG_VCENTER, true);
    element->setAbsolutePosition({offset, 0.0});
}

CArrows::CArrows(SP<IBackend> backend, std::function<void()>&& onPrevious, std::function<void()>&& onNext) {
    // only holds the buttons, the mouse goes through it
    m_overlay = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();
    m_overlay->setPositionMode(IElement::HT_POSITION_ABSOLUTE);

    m_previous = makeUnique<CBarButton>(backend, SIZE, CBarButton::withTextColor(backend, drawPrevious), std::move(onPrevious));
    m_next     = makeUnique<CBarButton>(backend, SIZE, CBarButton::withTextColor(backend, drawNext), std::move(onNext));

    placeOnEdge(m_previous->element(), IElement::HT_POSITION_FLAG_LEFT, GAP);
    placeOnEdge(m_next->element(), IElement::HT_POSITION_FLAG_RIGHT, -GAP);

    m_overlay->addChild(m_previous->element());
    m_overlay->addChild(m_next->element());
}

CArrows::~CArrows() = default;

SP<IElement> CArrows::element() const {
    return m_overlay;
}
