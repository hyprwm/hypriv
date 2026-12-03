#include "View.hpp"

#include <algorithm>

using namespace Hyprutils::Math;

void CView::setImageSize(const Vector2D& size) {
    m_imageSize = size;
    fit();
}

void CView::setWindowSize(const Vector2D& size) {
    m_windowSize = size;

    if (m_fitting)
        fit();
}

void CView::fit() {
    m_zoom    = fitZoom();
    m_center  = m_imageSize / 2;
    m_fitting = true;
}

double CView::zoom() const {
    return m_zoom;
}

CBox CView::box() const {
    return {m_windowSize / 2 - m_center * m_zoom, m_imageSize * m_zoom};
}

double CView::fitZoom() const {
    if (m_imageSize.x <= 0 || m_imageSize.y <= 0)
        return 1;

    return std::min({1.0, m_windowSize.x / m_imageSize.x, m_windowSize.y / m_imageSize.y});
}
