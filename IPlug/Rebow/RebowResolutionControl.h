#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "RebowColors.h"
#include "RebowPlugin.h"
#include "RebowUIControl.h"
#else
#include "IRebowColours.h"
#endif
#else
#include "IRebowColours.h"
#endif

#if IPLUG_EDITOR
/** The RESOLUTION slider (label plus track). Attached underneath RebowUIControl so the
 *  behaviour page can paint over it and RebowUIControl keeps handling all input in its
 *  area; it ignores the mouse itself. */
class RebowResolutionControl final : public iplug::igraphics::IControl
{
public:
  // Portion of the RebowUIControl design space (kDesignWidth x kDesignHeight) this
  // control covers: the "RESOLUTION" label at x=0..122 and the slider track at
  // x=130..330, y=376..398.
  static constexpr float kDesignTop = 376.0f;
  static constexpr float kDesignWidth = 330.0f;
  static constexpr float kDesignHeight = 22.0f;

  /** Bounds within the editor for the region of the design space this control covers. */
  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    const float scaleX = std::max(0.01f, editorBounds.W() / RebowUIControl::kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / RebowUIControl::kDesignHeight);
    return {editorBounds.L,
            editorBounds.T + kDesignTop * scaleY,
            editorBounds.L + kDesignWidth * scaleX,
            editorBounds.T + (kDesignTop + kDesignHeight) * scaleY};
  }

  RebowResolutionControl(const iplug::igraphics::IRECT& bounds,
                         const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds, {kResolutionHz})
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  /** Sets the callback reporting whether the mouse is over the slider or dragging it,
   *  so the control can highlight itself like the other widgets. Input stays in
   *  RebowUIControl, which is attached on top of this control. */
  void SetHoverFunc(std::function<bool()> func) { mHoverFunc = std::move(func); }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    mScaleX = std::max(0.01f, mRECT.W() / kDesignWidth);
    mScaleY = std::max(0.01f, mRECT.H() / kDesignHeight);
    mFontScale = std::min(mScaleX, mScaleY);

    constexpr float x = 130;
    constexpr float y = 376;
    constexpr float width = 200;
    constexpr float height = 22;
    constexpr int minimum = 1;
    constexpr int maximum = 20;

    const auto rect = S(x, y, width, height);
    const int value = static_cast<int>(std::lround(
      param->FromNormalized(GetValue(0))));
    const float fraction = static_cast<float>(value - minimum) / (maximum - minimum);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.MutedDark(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "RESOLUTION",
                      S(x - 130, y, 122, height));
    graphics.FillRect(mColours.Panel(), rect);
    graphics.FillRect(mColours.Text().WithOpacity(0.25f),
                      S(x, y, width * fraction, height));
    graphics.FillRect(mColours.Text(),
                      S(x + std::max(0.0f, width * fraction - 2), y, 2, height));
    graphics.DrawRect(mHoverFunc() ? mColours.Text() : mColours.Border(), rect);
    char display[32];
    std::snprintf(display, sizeof(display), "%d Hz", value);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.Text(), "Roboto-Regular"), display, rect);
  }

private:
  // Design-space coordinates match RebowUIControl's; this control's rect starts at
  // kDesignTop, so the y axis is shifted when mapping to pixels.
  iplug::igraphics::IRECT S(float x, float y, float width, float height) const
  {
    return {TX(x), TY(y), TX(x + width), TY(y + height)};
  }

  float TX(float x) const { return mRECT.L + x * mScaleX; }
  float TY(float y) const { return mRECT.T + (y - kDesignTop) * mScaleY; }

  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<bool()> mHoverFunc = [] { return false; };
};
#endif