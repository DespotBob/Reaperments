#pragma once

#include <array>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "RebowColors.h"
#include "RebowPlugin.h"
#else
#include "IRebowColours.h"
#endif

#if IPLUG_EDITOR
class RebowMenuBoxControl final : public iplug::igraphics::IControl
{
public:
  RebowMenuBoxControl(const iplug::igraphics::IRECT& bounds, int parameter,
                      const char* label, bool labelLeft,
                      std::function<bool()> hovered,
                      const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds, {parameter})
  , mParameter(parameter)
  , mLabel(label)
  , mLabelLeft(labelLeft)
  , mHovered(std::move(hovered))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds,
                                           float x, float y, float width, float height)
  {
    constexpr float kDesignWidth = 860.0f;
    constexpr float kDesignHeight = 410.0f;
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    return {editorBounds.L + x * scaleX,
            editorBounds.T + y * scaleY,
            editorBounds.L + (x + width) * scaleX,
            editorBounds.T + (y + height) * scaleY};
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    const float scaleX = std::max(0.01f, mRECT.W() / (mLabelLeft ? 120.0f : 120.0f));
    const float scaleY = std::max(0.01f, mRECT.H() / 22.0f);
    const float fontScale = std::min(scaleX, scaleY);

    if (mLabelLeft)
    {
      graphics.DrawText(iplug::igraphics::IText(
                          11 * fontScale, mColours.MutedDark(), "Roboto-Regular",
                          iplug::igraphics::EAlign::Far),
                        mLabel,
                        {mRECT.L - 130 * scaleX, mRECT.T, mRECT.L - 8 * scaleX, mRECT.B});
    }
    else
    {
      graphics.DrawText(iplug::igraphics::IText(
                          11 * fontScale, mColours.MutedDark(), "Roboto-Regular"),
                        mLabel,
                        {mRECT.L, mRECT.T - 38 * scaleY, mRECT.R, mRECT.T - 22 * scaleY});
    }

    graphics.FillRect(mColours.Panel(), mRECT);
    graphics.DrawRect(mHovered() ? mColours.Text() : mColours.Border(), mRECT);

    const int value = static_cast<int>(std::lround(
      param->FromNormalized(GetValue(0))));
    const char* text = nullptr;
    if (mParameter == kExpressionRetrigger || mParameter == kDynamicsRetrigger)
      text = (std::array<const char*, 4>{"Soft", "Hard", "Ignore", "Legato"})[
        static_cast<std::size_t>(value)];
    else
      text = param->GetDisplayText(value);

    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale, mColours.Text(), "Roboto-Regular",
                        iplug::igraphics::EAlign::Near),
                      text,
                      mRECT.GetPadded(-8).GetReducedFromRight(16));
    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale, mColours.Text(), "Roboto-Regular",
                        iplug::igraphics::EAlign::Center),
                      "v",
                      {mRECT.R - 16 * scaleX, mRECT.T,
                       mRECT.R, mRECT.B});
  }

private:
  int mParameter;
  const char* mLabel;
  bool mLabelLeft;
  std::function<bool()> mHovered;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
};
#endif
