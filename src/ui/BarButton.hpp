#pragma once

#include "../helpers/Memory.hpp"

#include <functional>

namespace Hyprtoolkit {
    class CRectangleElement;
    class IBackend;
    class IElement;
    class ISystemIconDescription;
}

// a small square with an icon on it
class CBarButton {
  public:
    // size is of a side
    CBarButton(SP<Hyprtoolkit::IBackend> backend, double size, SP<Hyprtoolkit::ISystemIconDescription> icon, std::function<void()>&& onClick);
    ~CBarButton() = default;

    CBarButton(const CBarButton&) = delete;
    CBarButton(CBarButton&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

    void                      setSelected(bool selected);

  private:
    SP<Hyprtoolkit::CRectangleElement> m_background;

    bool                               m_selected = false;
    bool                               m_hovered  = false;
};
