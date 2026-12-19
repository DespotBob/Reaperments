#pragma once

#include <algorithm>
#include <cmath>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "../RebowColors.h"
#include "../RebowPlugin.h"
#else
#include "../IRebowColours.h"
#endif

#if IPLUG_EDITOR
namespace Rebow::Controls
{
/** Displays a velocity-dependent parameter as a bar relative to a neutral value. */
class RebowVelocityBarControl final : public iplug::igraphics::IControl
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  RebowVelocityBarControl(const iplug::igraphics::IRECT& bounds, int parameter,
                          float height, int neutral,
                          const IRebowColours<iplug::igraphics::IColor>& colours,
                          bool expression)
  : IControl(bounds, {parameter})
  , mHeight(height)
  , mNeutral(neutral)
  , mColours(colours)
  , mExpression(expression)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds,
                                           float x, float y, float height)
  {
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    return {editorBounds.L + x * scaleX,
            editorBounds.T + y * scaleY,
            editorBounds.L + (x + 6) * scaleX,
            editorBounds.T + (y + height) * scaleY};
  }

  void SetHoverFunc(std::function<bool()> func) { mHoverFunc = std::move(func); }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    mScaleX = std::max(0.01f, mRECT.W() / 6.0f);
    mScaleY = std::max(0.01f, mRECT.H() / mHeight);

    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    const int value = static_cast<int>(std::lround(
      param->FromNormalized(GetValue(0))));

    if (value == mNeutral)
    {
      graphics.DrawLine(mColours.Muted(),
                        mRECT.L + 3.0f * mScaleX,
                        mRECT.T,
                        mRECT.L + 3.0f * mScaleX,
                        mRECT.B,
                        nullptr,
                        std::max(1.0f, mScaleX));
      return;
    }

    graphics.FillRect(mColours.Panel(), mRECT);
    const float valueY = mHeight * (1.0f - value / 100.0f);
    const float neutralY = mHeight * (1.0f - mNeutral / 100.0f);
    const auto& color = mExpression ? mColours.Expression() : mColours.Dynamics();
    graphics.FillRect(color,
                      {mRECT.L,
                       mRECT.T + std::min(valueY, neutralY) * mScaleY,
                       mRECT.R,
                       mRECT.T + std::max(valueY, neutralY) * mScaleY});
    if (mNeutral > 0)
    {
      const float lineY = mRECT.T + neutralY * mScaleY;
      graphics.DrawLine(color.WithOpacity(0.5f),
                        mRECT.L - mScaleX,
                        lineY,
                        mRECT.R + mScaleX,
                        lineY,
                        nullptr,
                        std::max(1.0f, mScaleX));
    }
    graphics.DrawRect(mHoverFunc() ? mColours.Text() : color.WithOpacity(0.6f), mRECT);
  }

private:
  float mHeight;
  int mNeutral;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  bool mExpression;
  std::function<bool()> mHoverFunc = [] { return false; };
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
};
}
#endif
