#include "Viewer.hpp"
#include "Arrows.hpp"
#include "DetailsPanel.hpp"
#include "StatusBar.hpp"

#include "../clipboard/Clipboard.hpp"
#include "../helpers/Logger.hpp"

#include <hyprtoolkit/core/Backend.hpp>
#include <hyprtoolkit/core/DragAndDrop.hpp>
#include <hyprtoolkit/element/ColumnLayout.hpp>
#include <hyprtoolkit/element/Image.hpp>
#include <hyprtoolkit/element/Null.hpp>
#include <hyprtoolkit/element/Rectangle.hpp>
#include <hyprtoolkit/element/RowLayout.hpp>
#include <hyprtoolkit/element/ScrollArea.hpp>
#include <hyprtoolkit/element/Text.hpp>
#include <hyprtoolkit/palette/Palette.hpp>
#include <hyprtoolkit/system/Icons.hpp>
#include <hyprtoolkit/window/ContextMenu.hpp>
#include <hyprtoolkit/window/Window.hpp>

#include <algorithm>
#include <cmath>
#include <format>

#include <xkbcommon/xkbcommon-keysyms.h>
#include <xkbcommon/xkbcommon.h>

using namespace Hyprtoolkit;
using namespace Hyprutils::Math;

constexpr double ZOOM_PER_STEP = 1.25;
constexpr double MOVE_STEP     = 100;

// files dropped from a file manager
constexpr const char* URI_LIST_MIME = "text/uri-list";

// from the icon theme, nothing if there's no such icon
static SP<CContextMenuItem> menuItem(const SP<ISystemIconFactory>& icons, std::string&& name, const std::string& icon, std::function<void()>&& action) {
    return CContextMenuItemBuilder::begin()
        ->name(std::move(name))
        ->icon(icons->lookupIcon(icon))
        ->onActivated([action = std::move(action)](SP<CContextMenuItem>) { action(); })
        ->commence();
}

CViewer::CViewer(SP<IBackend> backend, const std::string& path) : m_backend(backend), m_folder(path) {
    // the title comes with show()
    m_window = CWindowBuilder::begin()->appClass("hypriv")->preferredSize({1280, 720})->commence();

    if (!m_window)
        return;

    const auto WEAK       = WP<IBackend>{backend};
    const auto BACKGROUND = CRectangleBuilder::begin()
                                ->color([WEAK] { return WEAK->getPalette()->m_colors.background; })
                                ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                                ->commence();

    m_error = CTextBuilder::begin()
                  ->markup(false)
                  ->color([WEAK] { return WEAK->getPalette()->m_colors.text; })
                  ->size({CDynamicSize::HT_SIZE_AUTO, CDynamicSize::HT_SIZE_AUTO, {1, 1}})
                  ->commence();
    m_error->setPositionMode(IElement::HT_POSITION_ABSOLUTE);
    m_error->setPositionFlag(IElement::HT_POSITION_FLAG_CENTER, true);
    m_error->setVisible(false);

    m_listeners.closeRequest = m_window->m_events.closeRequest.listen([this] { m_events.closed.emit(); });

    m_window->m_rootElement->addChild(BACKGROUND);
    m_window->m_rootElement->addChild(m_error);

    initDrops();

    if (path.empty())
        showNothing();
    else
        showFolder();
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

void CViewer::buildImageUi() {
    const auto BACKEND = m_backend.lock();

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

    // the path comes with show()
    m_image = CImageBuilder::begin()
                  ->fitMode(IMAGE_FIT_MODE_STRETCH)
                  ->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})
                  ->onLoaded([this](SP<CImageElement>, const SImageLoadEvent& event) { onLoaded(event); })
                  ->commence();

    m_statusBar    = makeUnique<CStatusBar>(BACKEND, [this] { setDetailsShown(!m_detailsPanel->element()->visible()); });
    m_detailsPanel = makeUnique<CDetailsPanel>(BACKEND);
    m_arrows       = makeUnique<CArrows>(BACKEND, [this] { showPrevious(); }, [this] { showNext(); });
    m_menu         = CContextMenuBuilder::begin()->commence();

    // whatever the details and the status bar don't take, with the arrows over it
    const auto VIEWPORT = CNullBuilder::begin()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_PERCENT, {0.0, 1.0}})->commence();
    VIEWPORT->setGrow(true);
    VIEWPORT->addChild(m_area);
    VIEWPORT->addChild(m_arrows->element());

    const auto CONTENT = CRowLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_ABSOLUTE, {1.0, 0.0}})->commence();
    CONTENT->setGrow(true);
    CONTENT->addChild(VIEWPORT);
    CONTENT->addChild(m_detailsPanel->element());

    const auto LAYOUT = CColumnLayoutBuilder::begin()->size({CDynamicSize::HT_SIZE_PERCENT, CDynamicSize::HT_SIZE_PERCENT, {1, 1}})->commence();
    LAYOUT->addChild(CONTENT);
    LAYOUT->addChild(m_statusBar->element());

    // over the background, under the error
    m_window->m_rootElement->insertChild(LAYOUT, 1);
    m_area->addChild(m_frame);
    m_frame->addChild(m_image);

    initInput();
    setDetailsShown(false);

    // the image is shown in what's left by the rest
    m_area->setRepositioned([this] {
        if (m_area->size() == m_areaSize)
            return;

        m_areaSize = m_area->size();
        m_view.setWindowSize(m_areaSize);
        update();
    });
}

void CViewer::initDrops() {
    const auto ROOT = m_window->m_rootElement;
    ROOT->setReceivesDrops(true);

    ROOT->setDragEnter([](const SDragEvent& event) {
        if (!std::ranges::contains(event.offer->mimeTypes(), URI_LIST_MIME)) {
            event.offer->accept(std::nullopt);
            return;
        }

        event.offer->setActions(HT_DND_ACTION_COPY, HT_DND_ACTION_COPY);
        event.offer->accept(URI_LIST_MIME);
    });

    // the offer is kept until it's read
    ROOT->setDrop([this](const SDragEvent& event) { event.offer->receive(URI_LIST_MIME, [this, offer = event.offer](std::optional<std::string>&& data) { onDropped(data); }); });
}

void CViewer::onDropped(const std::optional<std::string>& uriList) {
    const auto PATHS = uriList ? filePathsFromUriList(*uriList) : std::vector<std::string>{};

    if (PATHS.empty()) {
        g_logger->log(LOG_WARN, "Nothing to open in the drop");

        if (m_statusBar)
            m_statusBar->showMessage("Couldn't open that");
        return;
    }

    // like from the command line, its folder comes with it
    m_folder = CFolder{PATHS.front()};
    showFolder();
}

void CViewer::showFolder() {
    if (!m_area)
        buildImageUi();

    // there's nothing to go to
    m_arrows->element()->setVisible(m_folder.count() > 1);

    show();
}

void CViewer::initInput() {
    m_listeners.key = m_window->m_events.keyboardKey.listen([this](const Input::SKeyboardKeyEvent& event) {
        if (event.down)
            onKey(event);
    });

    m_area->setReceivesMouse(true);

    m_area->setMouseAxis2([this](const Input::SAxisEvent& event) { zoomBy(m_scrollSteps.add(event), m_window->cursorPos()); });

    m_area->setMouseButton2([this](const Input::SMouseButtonEvent& event) {
        // on the press, the menu grabs input with it
        if (event.button == Input::MOUSE_BUTTON_RIGHT && event.down) {
            openMenu();
            return;
        }

        if (event.button != Input::MOUSE_BUTTON_LEFT)
            return;

        if (event.down && event.clickCount == 2)
            toggleZoom(event.local);

        setDragging(event.down ? std::optional{event.local} : std::nullopt);
    });

    m_area->setMouseMove([this](const Vector2D& local) { onMouseMove(local); });

    // the release might never reach us
    m_area->setMouseLeave([this] { setDragging(std::nullopt); });

    setDragging(std::nullopt);
}

void CViewer::show() {
    const auto& PATH = m_folder.current();
    const auto  NAME = PATH.filename().string();

    m_details.reset();
    if (auto details = Info::readDetails(PATH))
        m_details = std::move(*details);
    else
        g_logger->log(LOG_WARN, "Couldn't read the details of {}: {}", PATH.string(), details.error());

    // like at the start, until it's loaded
    m_pixelSize.reset();
    m_scrollSteps = {};
    m_view.fit();
    setDragging(std::nullopt);
    m_frame->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, {0, 0}})->commence();

    m_window->setTitle(NAME);
    m_error->rebuild()->text(std::format("Couldn't open {}", NAME))->commence();
    m_error->setVisible(false);

    m_image->rebuild()->path(PATH.string())->commence();

    updateStatus();
    updateDetails();
}

void CViewer::showNothing() {
    m_window->setTitle("hypriv");
    m_error->rebuild()->text("Drop an image here")->commence();
    m_error->setVisible(true);

    m_listeners.key = m_window->m_events.keyboardKey.listen([this](const Input::SKeyboardKeyEvent& event) {
        const auto KEY = xkb_keysym_to_lower(event.xkbKeysym);
        if (event.down && (KEY == XKB_KEY_Escape || KEY == XKB_KEY_q))
            m_events.closed.emit();
    });
}

void CViewer::showNext() {
    m_folder.next();
    show();
}

void CViewer::showPrevious() {
    m_folder.previous();
    show();
}

void CViewer::openMenu() {
    m_menu->rebuild()->items(menuItems())->commence();
    m_menu->open(m_window, m_window->cursorPos());
}

std::vector<SP<CContextMenuItem>> CViewer::menuItems() {
    const auto                        ICONS = m_backend->systemIcons();
    std::vector<SP<CContextMenuItem>> items;

    if (canCopyImage())
        items.emplace_back(menuItem(ICONS, "Copy image", "edit-copy", [this] { copyImage(); }));

    items.emplace_back(menuItem(ICONS, "Copy path", "edit-copy", [this] { copyPath(); }));

    items.emplace_back(CContextMenuItem::separator());
    items.emplace_back(menuItem(ICONS, "Zoom in", "zoom-in", [this] { zoomBy(1, center()); }));
    items.emplace_back(menuItem(ICONS, "Zoom out", "zoom-out", [this] { zoomBy(-1, center()); }));
    items.emplace_back(menuItem(ICONS, "Fit", "zoom-fit-best", [this] { fit(); }));
    items.emplace_back(menuItem(ICONS, "Original size", "zoom-original", [this] { zoomToOriginal(); }));

    if (m_folder.count() > 1) {
        items.emplace_back(CContextMenuItem::separator());
        items.emplace_back(menuItem(ICONS, "Previous", "go-previous", [this] { showPrevious(); }));
        items.emplace_back(menuItem(ICONS, "Next", "go-next", [this] { showNext(); }));
    }

    const bool DETAILS_SHOWN = m_detailsPanel->element()->visible();
    items.emplace_back(CContextMenuItem::separator());
    items.emplace_back(menuItem(ICONS, DETAILS_SHOWN ? "Hide details" : "Show details", "dialog-information", [this] { setDetailsShown(!m_detailsPanel->element()->visible()); }));

    return items;
}

bool CViewer::canCopyImage() const {
    return m_details && !m_details->mimeType.empty();
}

void CViewer::copyImage() {
    if (!canCopyImage()) {
        m_statusBar->showMessage("Can't copy this image");
        return;
    }

    auto offers = Clipboard::imageOffers(m_folder.current(), m_details->mimeType);
    if (!offers) {
        g_logger->log(LOG_ERR, "Couldn't copy the image: {}", offers.error());
        m_statusBar->showMessage("Couldn't copy the image");
        return;
    }

    m_backend->clipboard()->setData(std::move(*offers));
    m_statusBar->showMessage("Image copied");
}

void CViewer::copyPath() {
    m_backend->clipboard()->setText(m_folder.current().string());
    m_statusBar->showMessage("Path copied");
}

void CViewer::onLoaded(const SImageLoadEvent& event) {
    // svgs are loaded again at the size they're shown at. The first one is the size
    if (m_pixelSize)
        return;

    if (!event.success) {
        g_logger->log(LOG_ERR, "Couldn't open {}", m_folder.current().string());
        m_error->setVisible(true);
        return;
    }

    m_pixelSize = event.pixelSize;
    updateDetails();

    // at 100%, a pixel of the image is one on the screen
    m_view.setImageSize(event.pixelSize / m_window->scale());
    update();
}

void CViewer::onKey(const Input::SKeyboardKeyEvent& event) {
    // caps lock, too
    switch (xkb_keysym_to_lower(event.xkbKeysym)) {
        case XKB_KEY_plus:
        case XKB_KEY_equal:
        case XKB_KEY_KP_Add: zoomBy(1, center()); break;
        case XKB_KEY_minus:
        case XKB_KEY_KP_Subtract: zoomBy(-1, center()); break;
        case XKB_KEY_0:
        case XKB_KEY_KP_0: fit(); break;
        case XKB_KEY_1:
        case XKB_KEY_KP_1: zoomToOriginal(); break;
        // there's nowhere to move to while it fits
        case XKB_KEY_Left:
            if (m_view.fitting())
                showPrevious();
            else
                moveBy({MOVE_STEP, 0.0});
            break;
        case XKB_KEY_Right:
            if (m_view.fitting())
                showNext();
            else
                moveBy({-MOVE_STEP, 0.0});
            break;
        case XKB_KEY_Up: moveBy({0.0, MOVE_STEP}); break;
        case XKB_KEY_Down: moveBy({0.0, -MOVE_STEP}); break;
        case XKB_KEY_Page_Up: showPrevious(); break;
        case XKB_KEY_Page_Down: showNext(); break;
        case XKB_KEY_i: setDetailsShown(!m_detailsPanel->element()->visible()); break;
        case XKB_KEY_Escape:
            // not right away, the details might be in the way
            if (m_detailsPanel->element()->visible())
                setDetailsShown(false);
            else
                m_events.closed.emit();
            break;
        case XKB_KEY_q: m_events.closed.emit(); break;
        // with shift it's the path, like in a terminal
        case XKB_KEY_c:
            if ((event.modMask & Input::HT_MODIFIER_CTRL_SHIFT) == Input::HT_MODIFIER_CTRL_SHIFT)
                copyPath();
            else if (event.modMask & Input::HT_MODIFIER_CTRL)
                copyImage();
            break;
        default: break;
    }
}

void CViewer::onMouseMove(const Vector2D& pos) {
    if (!m_dragFrom)
        return;

    moveBy(pos - *m_dragFrom);
    m_dragFrom = pos;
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

void CViewer::toggleZoom(const Vector2D& pos) {
    if (m_view.fitting())
        m_view.zoomTo(1, pos);
    else
        m_view.fit();

    update();
}

void CViewer::fit() {
    m_view.fit();
    update();
}

void CViewer::zoomToOriginal() {
    m_view.zoomTo(1, center());
    update();
}

void CViewer::moveBy(const Vector2D& delta) {
    m_view.move(delta);
    update();
}

Vector2D CViewer::center() const {
    return m_areaSize / 2;
}

void CViewer::update() {
    if (!m_pixelSize)
        return;

    const auto BOX = m_view.box();

    m_frame->rebuild()->size({CDynamicSize::HT_SIZE_ABSOLUTE, CDynamicSize::HT_SIZE_ABSOLUTE, BOX.size()})->commence();
    m_frame->setAbsolutePosition(BOX.pos());

    updateStatus();
}

void CViewer::updateStatus() {
    m_statusBar->setText(UI::statusText(m_folder.current().filename().string(), m_folder.index(), m_folder.count(), m_details, m_pixelSize, m_view.zoom()));
}

void CViewer::updateDetails() {
    m_detailsPanel->setSections(UI::detailSections(m_folder.current().filename().string(), m_details, m_pixelSize));
}

void CViewer::setDetailsShown(bool shown) {
    m_detailsPanel->element()->setVisible(shown);
    m_statusBar->setDetailsShown(shown);
}
