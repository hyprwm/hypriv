#pragma once

#include "../helpers/Memory.hpp"

#include <functional>

namespace Hyprtoolkit {
    class CNullElement;
    class IBackend;
    class IElement;
}

class CBarButton;

// buttons for the previous and the next image, on the edges of what they're put over
class CArrows {
  public:
    CArrows(SP<Hyprtoolkit::IBackend> backend, std::function<void()>&& onPrevious, std::function<void()>&& onNext);
    ~CArrows();

    CArrows(const CArrows&) = delete;
    CArrows(CArrows&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;

  private:
    SP<Hyprtoolkit::CNullElement> m_overlay;
    UP<CBarButton>                m_previous;
    UP<CBarButton>                m_next;
};
