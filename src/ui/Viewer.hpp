#pragma once

#include "ScrollSteps.hpp"

#include "../helpers/Memory.hpp"
#include "../view/View.hpp"

#include <optional>
#include <string>

#include <hyprutils/math/Vector2D.hpp>
#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    namespace Input {
        struct SKeyboardKeyEvent;
    }

    class CImageElement;
    class CNullElement;
    class CScrollAreaElement;
    class CTextElement;
    class IBackend;
    class IWindow;
    struct SImageLoadEvent;
}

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
    void initInput();
    void onLoaded(const Hyprtoolkit::SImageLoadEvent& event);
    void onKey(const Hyprtoolkit::Input::SKeyboardKeyEvent& event);
    void onMouseMove(const Hyprutils::Math::Vector2D& pos);
    void setDragging(std::optional<Hyprutils::Math::Vector2D> from);

    // up is in
    void zoomBy(int steps, const Hyprutils::Math::Vector2D& pos);

    // between fitting and 100%
    void toggleZoom(const Hyprutils::Math::Vector2D& pos);

    void moveBy(const Hyprutils::Math::Vector2D& delta);

    // of the window
    Hyprutils::Math::Vector2D center() const;

    // shows the image where the view says
    void                                update();

    SP<Hyprtoolkit::IWindow>            m_window;
    SP<Hyprtoolkit::CScrollAreaElement> m_area;
    SP<Hyprtoolkit::CNullElement>       m_frame;
    SP<Hyprtoolkit::CImageElement>      m_image;

    // if it can't be loaded
    SP<Hyprtoolkit::CTextElement> m_error;

    std::string                   m_path;
    CView                         m_view;
    CScrollSteps                  m_scrollSteps;

    // where the cursor was, while the image is dragged
    std::optional<Hyprutils::Math::Vector2D> m_dragFrom;
    bool                                     m_loaded = false;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener key;
        Hyprutils::Signal::CHyprSignalListener resized;
    } m_listeners;
};
