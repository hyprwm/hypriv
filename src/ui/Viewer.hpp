#pragma once

#include "../helpers/Memory.hpp"
#include "../view/View.hpp"

#include <string>

#include <hyprutils/signal/Listener.hpp>
#include <hyprutils/signal/Signal.hpp>

namespace Hyprtoolkit {
    class CImageElement;
    class CNullElement;
    class CScrollAreaElement;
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
    void onLoaded(const Hyprtoolkit::SImageLoadEvent& event);

    // shows the image where the view says
    void                                update();

    SP<Hyprtoolkit::IWindow>            m_window;
    SP<Hyprtoolkit::CScrollAreaElement> m_area;
    SP<Hyprtoolkit::CNullElement>       m_frame;
    SP<Hyprtoolkit::CImageElement>      m_image;

    CView                               m_view;
    bool                                m_loaded = false;

    struct {
        Hyprutils::Signal::CHyprSignalListener closeRequest;
        Hyprutils::Signal::CHyprSignalListener resized;
    } m_listeners;
};
