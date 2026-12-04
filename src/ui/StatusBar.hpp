#pragma once

#include "../helpers/Memory.hpp"

#include <cstddef>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include <hyprutils/math/Vector2D.hpp>

namespace Hyprtoolkit {
    class CRectangleElement;
    class CRowLayoutElement;
    class CTextElement;
    class CTimer;
    class IBackend;
    class IElement;
}

namespace Info {
    struct SDetails;
}

namespace UI {
    // e.g. "a.jpg · 3/42 · 4000 × 3000 · JPEG · 3.4 MB · 45%". The position is only there if there's more than one, the size and the zoom once it's loaded
    std::string statusText(std::string_view name, size_t index, size_t count, const std::optional<Info::SDetails>& details,
                           const std::optional<Hyprutils::Math::Vector2D>& pixelSize, double zoom);
}

class CBarButton;

// along the bottom of the window
class CStatusBar {
  public:
    CStatusBar(SP<Hyprtoolkit::IBackend> backend, std::function<void()>&& onDetails);
    ~CStatusBar();

    SP<Hyprtoolkit::IElement> element() const;
    void                      setText(std::string&& text);
    void                      setDetailsShown(bool shown);

    // on the right for a bit, after the ones before it
    void showMessage(std::string&& message);

  private:
    void                               showFirstMessage();

    WP<Hyprtoolkit::IBackend>          m_backend;
    SP<Hyprtoolkit::CRectangleElement> m_background;
    SP<Hyprtoolkit::CRowLayoutElement> m_layout;
    SP<Hyprtoolkit::CTextElement>      m_text;
    SP<Hyprtoolkit::CTextElement>      m_message;
    UP<CBarButton>                     m_detailsButton;

    std::string                        m_shown;

    // the first one is shown
    std::deque<std::string>  m_messages;
    ASP<Hyprtoolkit::CTimer> m_messageTimer;
};
