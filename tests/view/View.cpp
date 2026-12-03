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
