#include "Viewer.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/element/Image.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/ScrollArea.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/window/Window.hpp>

#include <cmath>
#include <filesystem>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double ZOOM_PER_STEP = 1.25;

CViewer::CViewer(SP<IBackend> backend, const std::string& path) {
    m_window = CWindowBuilder::begin()->appTitle(std::filesystem::path{path}.filename().string())->appClass("hypriv")->preferredSize({1280, 720})->commence();

    if (!m_window)
        return;

    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([weak = WP<IBackend>{backend}] { return weak->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    // only clips: a zoomed in image is bigger than the window, and it'd be squished into it otherwise
    m_area = CScrollAreaBuilder::begin()
                 ->scrollX(true)
                 ->scrollY(true)
                 ->blockUserScroll(true)
                 ->showScrollbar(false)
                 ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                 ->commence();

    // where the image is. Not the image itself, resizing that would reload it. Empty until it's loaded
    m_frame = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {0, 0}})->commence();
    m_frame->setPositionMode(IElement::HT_POSITION_ABSOLUTE);

    m_image = CImageBuilder::begin()
                  ->path(std::string{path})
                  ->fitMode(IMAGE_FIT_MODE_STRETCH)
                  ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                  ->onLoaded([this](SP<CImageElement>, const SImageLoadEvent& event) { onLoaded(event); })
                  ->commence();

    m_window->m_rootElement->addChild(BACKGROUND);
    m_window->m_rootElement->addChild(m_area);
    m_area->addChild(m_frame);
    m_frame->addChild(m_image);

    initInput();

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });
    m_listeners.resized      = m_window->m_events.resized.listen([this](const Vector2D& size) {
        m_view.setWindowSize(size);
        update();
    });
}

CViewer::~CViewer() {
    if (m_window)
        m_window->close();
}

bool CViewer::open() {
    if (!m_window)
        return false;

    m_window->open();
    return true;
}

void CViewer::initInput() {
    m_area->setReceivesMouse(true);

    m_area->setMouseAxis2([this](const Input::SAxisEvent& event) { zoomBy(m_scrollSteps.add(event), m_window->cursorPos()); });

    m_area->setMouseButton2([this](const Input::SMouseButtonEvent& event) {
        if (event.button != Input::MOUSE_BUTTON_LEFT)
            return;

        setDragging(event.down ? std::optional{event.local} : std::nullopt);
    });

    m_area->setMouseMove([this](const Vector2D& local) { onMouseMove(local); });

    // the release might never reach us
    m_area->setMouseLeave([this] { setDragging(std::nullopt); });

    setDragging(std::nullopt);
}

void CViewer::onLoaded(const SImageLoadEvent& event) {
    // svgs are loaded again at the size they're shown at. The first one is the size
    if (!event.success || m_loaded)
        return;

    m_loaded = true;

    // at 100%, a pixel of the image is one on the screen
    m_view.setImageSize(event.pixelSize / m_window->scale());
    update();
}

void CViewer::onMouseMove(const Vector2D& pos) {
    if (!m_dragFrom)
        return;

    m_view.move(pos - *m_dragFrom);
    m_dragFrom = pos;

    update();
}

void CViewer::setDragging(std::optional<Vector2D> from) {
    m_dragFrom = from;
    m_area->setPointerShape(from ? HT_POINTER_GRABBING : HT_POINTER_GRAB);
}

void CViewer::zoomBy(int steps, const Vector2D& pos) {
    if (steps == 0)
        return;

    m_view.zoomTo(m_view.zoom() * std::pow(ZOOM_PER_STEP, steps), pos);
    update();
}

void CViewer::update() {
    if (!m_loaded)
        return;

    const auto BOX = m_view.box();

    m_frame->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, BOX.size()})->commence();
    m_frame->setAbsolutePosition(BOX.pos());
}
