#include "Arrows.hpp"
#include "BarButton.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/system/Icons.hpp>

using namespace Hyprtoolkit;

constexpr double SIZE = 40;
constexpr double GAP  = 12;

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

    const auto ICONS = backend->systemIcons();

    m_previous = makeUnique<CBarButton>(backend, SIZE, ICONS->lookupIcon("go-previous"), std::move(onPrevious));
    m_next     = makeUnique<CBarButton>(backend, SIZE, ICONS->lookupIcon("go-next"), std::move(onNext));

    placeOnEdge(m_previous->element(), IElement::HT_POSITION_FLAG_LEFT, GAP);
    placeOnEdge(m_next->element(), IElement::HT_POSITION_FLAG_RIGHT, -GAP);

    m_overlay->addChild(m_previous->element());
    m_overlay->addChild(m_next->element());
}

CArrows::~CArrows() = default;

SP<IElement> CArrows::element() const {
    return m_overlay;
}
