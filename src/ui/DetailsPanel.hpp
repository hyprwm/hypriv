#pragma once

#include "../helpers/Memory.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <hyprutils/math/Vector2D.hpp>

namespace Hyprtoolkit {
    class CColumnLayoutElement;
    class CRectangleElement;
    class IBackend;
    class IElement;
}

namespace Info {
    struct SDetails;
}

namespace UI {
    struct SDetailRow {
        std::string label;
        std::string value;
    };

    struct SDetailSection {
        std::string             title;
        std::vector<SDetailRow> rows;
    };

    // the file, the image, its color, then a section for each group of metadata, in the order they first appear in. Only what's known
    std::vector<SDetailSection> detailSections(std::string_view name, const std::optional<Info::SDetails>& details, const std::optional<Hyprutils::Math::Vector2D>& pixelSize);
}

// on the side of the window, with everything about the image
class CDetailsPanel {
  public:
    CDetailsPanel(SP<Hyprtoolkit::IBackend> backend);
    ~CDetailsPanel() = default;

    CDetailsPanel(const CDetailsPanel&) = delete;
    CDetailsPanel(CDetailsPanel&&)      = delete;

    SP<Hyprtoolkit::IElement> element() const;
    void                      setSections(const std::vector<UI::SDetailSection>& sections);

  private:
    SP<Hyprtoolkit::IElement>             makeSection(const UI::SDetailSection& section);

    WP<Hyprtoolkit::IBackend>             m_backend;
    SP<Hyprtoolkit::CRectangleElement>    m_background;
    SP<Hyprtoolkit::CColumnLayoutElement> m_layout;
};
