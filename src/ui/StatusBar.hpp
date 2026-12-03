#pragma once

#include "../helpers/Memory.hpp"

#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include <hyprutils/math/Vector2D.hpp>

namespace Hyprtoolkit {
    class CRectangleElement;
    class CRowLayoutElement;
    class CTextElement;
    class IBackend;
    class IElement;
}

namespace Info {
    struct SDetails;
}

namespace UI {
    // e.g. "a.jpg · 4000 × 3000 · JPEG · 3.4 MB · 45%". The size and the zoom are only there once it's loaded
    std::string statusText(std::string_view name, const std::optional<Info::SDetails>& details, const std::optional<Hyprutils::Math::Vector2D>& pixelSize, double zoom);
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

  private:
    SP<Hyprtoolkit::CRectangleElement> m_background;
    SP<Hyprtoolkit::CRowLayoutElement> m_layout;
    SP<Hyprtoolkit::CTextElement>      m_text;
    UP<CBarButton>                     m_detailsButton;

    std::string                        m_shown;
};
