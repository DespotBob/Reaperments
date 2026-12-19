#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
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
/** Displays a numeric parameter, formatting time parameters in milliseconds. */
class RebowValueBoxControl final : public iplug::igraphics::IControl
{
public:
  RebowValueBoxControl(const iplug::igraphics::IRECT& bounds, int parameter,
                       const iplug::igraphics::IColor& color,
                       std::function<double()> noteLength,
                       std::function<bool()> hovered,
                       const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds, {parameter})
  , mColor(color)
  , mNoteLength(std::move(noteLength))
  , mHovered(std::move(hovered))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds,
                                           float x, float y)
  {
    constexpr float kDesignWidth = 860.0f;
    constexpr float kDesignHeight = 410.0f;
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    return {editorBounds.L + x * scaleX,
            editorBounds.T + y * scaleY,
            editorBounds.L + (x + 56) * scaleX,
            editorBounds.T + (y + 22) * scaleY};
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    const int value = static_cast<int>(std::lround(param->FromNormalized(GetValue(0))));
    graphics.FillRect(mColours.Panel(), mRECT);
    graphics.DrawRect(mHovered() ? mColor : mColor.WithOpacity(0.45f), mRECT,
                      nullptr,
                      std::max(1.0f, std::min(mRECT.W() / 56.0f, mRECT.H() / 22.0f)));

    char text[32];
    if (IsTimeParameter())
      std::snprintf(text, sizeof(text), "%d ms", std::min(value, MaximumTime()));
    else
      std::snprintf(text, sizeof(text), "%d", value);
    graphics.DrawText(iplug::igraphics::IText(
                        11 * std::min(mRECT.W() / 56.0f, mRECT.H() / 22.0f),
                        mColours.Text(), "Roboto-Regular"),
                      text, mRECT);
  }

private:
  bool IsTimeParameter() const
  {
    const int parameter = GetParamIdx(0);
    return parameter == kExpressionAttackMs || parameter == kDynamicsAttackMs ||
      parameter == kExpressionDecayMs || parameter == kDynamicsDecayMs ||
      parameter == kExpressionBlendTimeMs || parameter == kDynamicsBlendTimeMs;
  }

  int MaximumTime() const
  {
    const int parameter = GetParamIdx(0);
    return parameter == kExpressionBlendTimeMs || parameter == kDynamicsBlendTimeMs
      ? 5000 : std::max(1, static_cast<int>(mNoteLength() * 1000.0));
  }

  iplug::igraphics::IColor mColor;
  std::function<double()> mNoteLength;
  std::function<bool()> mHovered;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
};
}
#endif
