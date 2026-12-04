#pragma once

#include "ScrollSteps.hpp"

#include "../folder/Folder.hpp"
#include "../helpers/Memory.hpp"
#include "../info/Details.hpp"
#include "../view/View.hpp"

#include <optional>
#include <string>
#include <vector>

#include <hyprutils/math/Vector2D.hpp>
#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CContextMenu;
    class CContextMenuItem;
    class CImageElement;
    class CNullElement;
    class CScrollAreaElement;
    class CTextElement;
    class IBackend;
    class IWindow;
    struct SImageLoadEvent;
}

class CArrows;
class CDetailsPanel;
class CStatusBar;

// a window with an image in it
class CViewer {
  public:
    CViewer(SP<Hyprtoolkit::IBackend> backend, const std::string& path);
    ~CViewer();

    CViewer(const CViewer&) = delete;
    CViewer(CViewer&&)      = delete;

    // false if there is no window
    bool open();

    struct {
        // the user wants out
        Hyprutils::Signal::CSignalT<> closed;
    } m_events;

  private:
    // once there's an image to show
    void buildImageUi();
    void initInput();

    // files dropped anywhere on the window are opened
    void initDrops();
    void onDropped(const std::optional<std::string>& uriList);

    // a new folder, from its current image
    void showFolder();

    // the current image of the folder, from the start
    void show();
    // without an image, a message and a way out is all there is
    void showNothing();
    void showNext();
    void showPrevious();

    // on the cursor
    void                                           openMenu();
    std::vector<SP<Hyprtoolkit::CContextMenuItem>> menuItems();

    // it's copied as it is, which needs to know what it is
    bool canCopyImage() const;
    void copyImage();
    void copyPath();

    void onLoaded(const Hyprtoolkit::SImageLoadEvent& event);
    void onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);
    void onMouseMove(const Hyprutils::Math::Vector2D& pos);
    void setDragging(std::optional<Hyprutils::Math::Vector2D> from);

    // up is in
    void zoomBy(int steps, const Hyprutils::Math::Vector2D& pos);

    // between fitting and 100%
    void toggleZoom(const Hyprutils::Math::Vector2D& pos);

    void fit();
    void zoomToOriginal();

    void moveBy(const Hyprutils::Math::Vector2D& delta);

    // of the window
    Hyprutils::Math::Vector2D center() const;

    // shows the image where the view says
    void                                update();
    void                                updateStatus();
    void                                updateDetails();
    void                                setDetailsShown(bool shown);

    WP<Hyprtoolkit::IBackend>           m_backend;
    SP<Hyprtoolkit::IWindow>            m_window;
    SP<Hyprtoolkit::CScrollAreaElement> m_area;
    SP<Hyprtoolkit::CNullElement>       m_frame;
    SP<Hyprtoolkit::CImageElement>      m_image;

    // if it can't be loaded, or there's none
    SP<Hyprtoolkit::CTextElement> m_error;
    UP<CStatusBar>                m_statusBar;
    UP<CDetailsPanel>             m_detailsPanel;
    UP<CArrows>                   m_arrows;
    SP<Hyprtoolkit::CContextMenu> m_menu;

    CFolder                       m_folder;
    std::optional<Info::SDetails> m_details;
    CView                         m_view;
    CScrollSteps                  m_scrollSteps;

    // where the cursor was, while the image is dragged
    std::optional<Hyprutils::Math::Vector2D> m_dragFrom;

    // of the image, once it's loaded
    std::optional<Hyprutils::Math::Vector2D> m_pixelSize;

    // where the image is shown
    Hyprutils::Math::Vector2D m_areaSize;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener key;
    } m_listeners;
};
