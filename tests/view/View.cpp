#include "view/View.hpp"

#include <gtest/gtest.h>

using namespace Hyprutils::Math;

class CViewTest : public testing::Test {
  protected:
    void SetUp() override {
        m_view.setWindowSize({1000, 1000});
    }

    void expectBox(const CBox& box) {
        const auto BOX = m_view.box();
        EXPECT_EQ(BOX, box) << BOX.x << " " << BOX.y << " " << BOX.w << " " << BOX.h;
    }

    CView m_view;
};

TEST_F(CViewTest, bigImagesAreScaledDown) {
    m_view.setImageSize({2000, 1000});

    EXPECT_EQ(m_view.zoom(), 0.5);
    expectBox({0, 250, 1000, 500});
}

TEST_F(CViewTest, smallImagesArentScaledUp) {
    m_view.setImageSize({100, 50});

    EXPECT_EQ(m_view.zoom(), 1);
    expectBox({450, 475, 100, 50});
}

TEST_F(CViewTest, fittingFollowsTheWindow) {
    m_view.setImageSize({2000, 1000});
    m_view.setWindowSize({500, 500});

    expectBox({0, 125, 500, 250});
}

TEST_F(CViewTest, zoomKeepsWhatsUnderTheCursor) {
    m_view.setImageSize({2000, 1000});
    m_view.zoomTo(1, {250, 500});

    EXPECT_EQ(m_view.zoom(), 1);
    expectBox({-250, 0, 2000, 1000});
}

TEST_F(CViewTest, zoomIsLimited) {
    m_view.setImageSize({2000, 1000});

    m_view.zoomTo(100, {500, 500});
    EXPECT_EQ(m_view.zoom(), 32);

    m_view.zoomTo(0.01, {500, 500});
    EXPECT_EQ(m_view.zoom(), 0.5);
    expectBox({0, 250, 1000, 500});
}

TEST_F(CViewTest, zoomingStopsAtTheEdges) {
    m_view.setImageSize({2000, 1000});

    // above the image
    m_view.zoomTo(1, {500, 100});
    expectBox({-500, 400, 2000, 1000});

    m_view.fit();

    // so far left of the window, its left edge would be past the middle
    m_view.zoomTo(1, {-500, 500});
    expectBox({500, 0, 2000, 1000});
}

TEST_F(CViewTest, zoomOutlivesSmallerWindows) {
    m_view.setImageSize({2000, 1000});
    m_view.zoomTo(1, {500, 500});
    m_view.setWindowSize({500, 500});

    EXPECT_EQ(m_view.zoom(), 1);
    expectBox({-750, -250, 2000, 1000});
}

TEST_F(CViewTest, fitsAgainOnceTheWindowIsBigEnough) {
    m_view.setImageSize({2000, 1000});
    m_view.zoomTo(1, {500, 500});
    m_view.setWindowSize({3000, 3000});

    expectBox({500, 1000, 2000, 1000});
}

TEST_F(CViewTest, moveFollowsTheCursor) {
    m_view.setImageSize({2000, 1000});
    m_view.zoomTo(1, {500, 500});
    m_view.move({100, 100});

    expectBox({-400, 100, 2000, 1000});
}

TEST_F(CViewTest, moveStopsAtTheEdges) {
    m_view.setImageSize({2000, 1000});
    m_view.zoomTo(1, {500, 500});

    // the edges stop in the middle
    m_view.move({10000, 0});
    expectBox({500, 0, 2000, 1000});

    m_view.move({-10000, 0});
    expectBox({-1500, 0, 2000, 1000});
}

TEST_F(CViewTest, fittingImagesDontMove) {
    m_view.setImageSize({2000, 1000});
    m_view.move({100, 100});

    expectBox({0, 250, 1000, 500});
}

TEST_F(CViewTest, fitsUntilZoomed) {
    m_view.setImageSize({2000, 1000});
    EXPECT_TRUE(m_view.fitting());

    m_view.zoomTo(1, {500, 500});
    EXPECT_FALSE(m_view.fitting());

    m_view.zoomTo(0.01, {500, 500});
    EXPECT_TRUE(m_view.fitting());
}
