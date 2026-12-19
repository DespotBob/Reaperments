#pragma once

#include <algorithm>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "../IRebowColours.h"
#include "../RebowColors.h"
#include "../RebowPlugin.h"
#else
#include "../IRebowColours.h"
#endif

#if IPLUG_EDITOR
namespace Rebow::Controls
{
/** Toggles a boolean plugin parameter and displays a short label. */
class RebowToggleButtonControl final : public iplug::igraphics::IControl
{
public:
  RebowToggleButtonControl(const iplug::igraphics::IRECT& bounds,
                           int parameter,
                           const char* label,
                           const iplug::igraphics::IColor& color,
                           const IRebowColours<iplug::igraphics::IColor>& colours,
                           std::function<bool()> hovered)
  : IControl(bounds, {parameter})
  , mLabel(label)
  , mColor(color)
  , mColours(colours)
  , mHovered(std::move(hovered))
  {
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
            editorBounds.L + (x + 22) * scaleX,
            editorBounds.T + (y + 22) * scaleY};
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    const int value = static_cast<int>(std::lround(
      param->FromNormalized(GetValue(0))));
    const bool enabled = value != 0;
    const float fontScale = std::min(mRECT.W() / 22.0f, mRECT.H() / 22.0f);

    graphics.FillRect(enabled ? mColor : mColours.Panel(), mRECT);
    graphics.DrawRect(mHovered() || enabled ? mColor : mColours.Border(), mRECT,
                      nullptr, std::max(1.0f, fontScale));
    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale,
                        enabled ? mColours.Panel() : mColours.Text(),
                        "Roboto-Regular"),
                      mLabel, mRECT);
  }

  void OnMouseDown(float, float, const iplug::igraphics::IMouseMod& mod) override
  {
    if (!mod.L)
      return;

    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    const int value = static_cast<int>(std::lround(param->FromNormalized(GetValue(0))));
    GetDelegate()->BeginInformHostOfParamChangeFromUI(GetParamIdx(0));
    SetValueFromUserInput(param->ToNormalized(value == 0 ? 1 : 0), 0);
    GetDelegate()->EndInformHostOfParamChangeFromUI(GetParamIdx(0));
  }

private:
  const char* mLabel;
  iplug::igraphics::IColor mColor;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<bool()> mHovered;
};
}
#endif
