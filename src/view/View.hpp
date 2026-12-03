#pragma once

#include <hyprutils/math/Box.hpp>
#include <hyprutils/math/Vector2D.hpp>

// where an image is in a window. Everything is logical, the size of the image at 100%, too
class CView {
  public:
    CView()  = default;
    ~CView() = default;

    // a new image fits into the window
    void setImageSize(const Hyprutils::Math::Vector2D& size);
    void setWindowSize(const Hyprutils::Math::Vector2D& size);

    // as big as fits into the window, but not bigger than 100%. Follows the window from now on
    void fit();

    // keeps what's at pos where it is. Not smaller than fitting
    void zoomTo(double zoom, const Hyprutils::Math::Vector2D& pos);

    // as far as it can, by delta in the window
    void   move(const Hyprutils::Math::Vector2D& delta);

    double zoom() const;
    bool   fitting() const;

    // where the image is in the window
    Hyprutils::Math::CBox box() const;

  private:
    double fitZoom() const;

    // the image can't leave the window, and it's in the middle of it if it fits
    void                      clamp();

    Hyprutils::Math::Vector2D m_imageSize;
    Hyprutils::Math::Vector2D m_windowSize;

    // the point of the image in the middle of the window, at 100%
    Hyprutils::Math::Vector2D m_center;

    double                    m_zoom    = 1;
    bool                      m_fitting = true;
};
