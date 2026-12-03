#include "View.hpp"

#include <algorithm>

using namespace Hyprutils::Math;

constexpr double MAX_ZOOM = 32;

void             CView::setImageSize(const Vector2D& size) {
    m_imageSize = size;
    fit();
}

void CView::setWindowSize(const Vector2D& size) {
    m_windowSize = size;

    if (m_fitting || m_zoom <= fitZoom())
        fit();
    else
        clamp();
}

void CView::fit() {
    m_zoom    = fitZoom();
    m_center  = m_imageSize / 2;
    m_fitting = true;
}

void CView::zoomTo(double zoom, const Vector2D& pos) {
    const auto FROM_CENTER = pos - m_windowSize / 2;
    const auto POINT       = m_center + FROM_CENTER / m_zoom;

    zoom = std::min(zoom, MAX_ZOOM);

    // all the way out, it follows the window again
    if (zoom <= fitZoom()) {
        fit();
        return;
    }

    m_zoom    = zoom;
    m_center  = POINT - FROM_CENTER / m_zoom;
    m_fitting = false;

    clamp();
}

void CView::move(const Vector2D& delta) {
    if (m_fitting)
        return;

    m_center -= delta / m_zoom;
    clamp();
}

double CView::zoom() const {
    return m_zoom;
}

bool CView::fitting() const {
    return m_fitting;
}

CBox CView::box() const {
    return {m_windowSize / 2 - m_center * m_zoom, m_imageSize * m_zoom};
}

double CView::fitZoom() const {
    if (m_imageSize.x <= 0 || m_imageSize.y <= 0)
        return 1;

    return std::min({1.0, m_windowSize.x / m_imageSize.x, m_windowSize.y / m_imageSize.y});
}

void CView::clamp() {
    m_center = m_center.clamp({}, m_imageSize);
}
