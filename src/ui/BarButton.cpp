#include "BarButton.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Image.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double MARGIN = 5;

CBarButton::CBarButton(SP<IBackend> backend, double size, SP<ISystemIconDescription> icon, std::function<void()>&& onClick) {
    const auto WEAK = WP<IBackend>{backend};

    m_background = CRectangleBuilder::begin()
                       ->color([this, WEAK] {
                           const auto BASE = WEAK->getPalette()->m_colors.base;
                           return m_hovered ? BASE.brighten(0.11F) : BASE;
                       })
                       ->borderColor([this, WEAK] {
                           const auto& COLORS = WEAK->getPalette()->m_colors;
                           return m_selected ? COLORS.accent : COLORS.alternateBase;
                       })
                       ->borderThickness(1)
                       ->rounding(backend->getPalette()->m_vars.smallRounding)
                       ->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {size, size}})
                       ->commence();

    // nothing shown if the icon theme doesn't have it
    if (icon->exists()) {
        auto image = CImageBuilder::begin()->icon(icon)->fitMode(IMAGE_FIT_MODE_CONTAIN)->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();

        image->setMargin(MARGIN);
        m_background->addChild(image);
    }

    m_background->setReceivesMouse(true);
    m_background->setPointerShape(HT_POINTER_POINTER);

    m_background->setMouseEnter([this](const Vector2D&) {
        m_hovered = true;
        m_background->refreshColors();
    });

    m_background->setMouseLeave([this] {
        m_hovered = false;
        m_background->refreshColors();
    });

    m_background->setMouseButton([onClick = std::move(onClick)](Input::eMouseButton button, bool down) {
        if (button == Input::MOUSE_BUTTON_LEFT && down)
            onClick();
    });
}

SP<IElement> CBarButton::element() const {
    return m_background;
}

void CBarButton::setSelected(bool selected) {
    if (m_selected == selected)
        return;

    m_selected = selected;
    m_background->refreshColors();
}
