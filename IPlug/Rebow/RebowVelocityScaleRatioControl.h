#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#else
#include "IRebowColours.h"
#endif
#include "IRebowColours.h"

#if IPLUG_EDITOR
/** The "Ratio" slider on the behaviour page: click or drag anywhere along the bar to
 *  set the velocity scale ratio (0..400%). Drawn in page design coordinates;
 *  RebowBehaviourContainer forwards mouse events because the page sits underneath
 *  RebowUIControl, which captures all input. */
class RebowVelocityScaleRatioControl final : public iplug::igraphics::IControl
{
public:
  static constexpr float kDesignX = 450.0f;
  static constexpr float kDesignY = 150.0f;
  static constexpr float kDesignWidth = 300.0f;
  static constexpr float kDesignHeight = 30.0f;
  static constexpr int kMaxRatio = 400;

  RebowVelocityScaleRatioControl(const iplug::igraphics::IRECT& bounds,
                                 std::function<int()> getRatio,
                                 std::function<void(int)> setRatio,
                                 const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds)
  , mGetRatio(std::move(getRatio))
  , mSetRatio(std::move(setRatio))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  void SetMousePosition(float x, float y) { mLastX = x; mLastY = y; }
  void EndDrag() { mDragging = false; }
  bool IsDragging() const { return mDragging; }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();

    const int ratio = mGetRatio();
    const auto barRect = S(kDesignX, kDesignY, kDesignWidth, kDesignHeight);
    const float fraction = std::clamp(ratio / static_cast<float>(kMaxRatio), 0.0f, 1.0f);
    graphics.FillRect(mColours.Panel(), barRect);
    graphics.FillRect(mColours.Expression().WithOpacity(0.35f),
                      S(kDesignX, kDesignY, kDesignWidth * fraction, kDesignHeight));
    graphics.FillRect(mColours.Expression(),
                      S(kDesignX + kDesignWidth * fraction - 2, kDesignY, 4, kDesignHeight));
    graphics.DrawRect(Hit(barRect, mLastX, mLastY) ? mColours.Text() : mColours.Border(),
                      barRect);
    char ratioText[32];
    std::snprintf(ratioText, sizeof(ratioText), "Ratio %d%%", ratio);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.Text(), "Roboto-Regular"),
                      ratioText, barRect);
  }

  bool HandleMouseDown(float x, float y)
  {
    UpdateScale();

    if (!Hit(S(kDesignX, kDesignY, kDesignWidth, kDesignHeight), x, y))
      return false;

    mSetRatio(RatioFor(x));
    mDragging = true;
    return true;
  }

  bool HandleMouseDrag(float x, float y)
  {
    UpdateScale();

    if (!mDragging)
      return false;

    mSetRatio(RatioFor(x));
    return true;
  }

private:
  static constexpr float kPageWidth = 860.0f;
  static constexpr float kPageHeight = 410.0f;

  void UpdateScale()
  {
    mScaleX = std::max(0.01f, mRECT.W() / kPageWidth);
    mScaleY = std::max(0.01f, mRECT.H() / kPageHeight);
    mFontScale = std::min(mScaleX, mScaleY);
    mOffsetX = mRECT.L;
    mOffsetY = mRECT.T;
  }

  iplug::igraphics::IRECT S(float x, float y, float width, float height) const
  {
    return {mOffsetX + x * mScaleX, mOffsetY + y * mScaleY,
            mOffsetX + (x + width) * mScaleX,
            mOffsetY + (y + height) * mScaleY};
  }

  static bool Hit(const iplug::igraphics::IRECT& rect, float x, float y)
  {
    return x >= rect.L && x < rect.R && y >= rect.T && y < rect.B;
  }

  int RatioFor(float x) const
  {
    return std::clamp(static_cast<int>(std::lround((x - mOffsetX - kDesignX * mScaleX) *
                                                   kMaxRatio / (kDesignWidth * mScaleX))),
                      0, kMaxRatio);
  }

  std::function<int()> mGetRatio;
  std::function<void(int)> mSetRatio;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  bool mDragging = false;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
};
#endif