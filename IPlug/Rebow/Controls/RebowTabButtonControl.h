#pragma once

#include <algorithm>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "../IRebowColours.h"
#include "../RebowColors.h"
#else
#include "../IRebowColours.h"
#endif

#if IPLUG_EDITOR
namespace Rebow::Controls
{
/** Displays and toggles a page's active state through callbacks. */
class RebowTabButtonControl final : public iplug::igraphics::IControl
{
public:
  RebowTabButtonControl(const iplug::igraphics::IRECT& bounds,
                        const char* label,
                        std::function<bool()> active,
                        std::function<bool()> hovered,
                        std::function<void()> toggle,
                        const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds)
  , mLabel(label)
  , mActive(std::move(active))
  , mHovered(std::move(hovered))
  , mToggle(std::move(toggle))
  , mColours(colours)
  {
    SetIgnoreMouse(false);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds,
                                           float x)
  {
    constexpr float kDesignWidth = 860.0f;
    constexpr float kDesignHeight = 410.0f;
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    return {editorBounds.L + x * scaleX,
            editorBounds.T + 8 * scaleY,
            editorBounds.L + (x + 88) * scaleX,
            editorBounds.T + 32 * scaleY};
  }

  void RestoreState()
  {
    mMouseHovered = false;
    SetDirty(false);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const bool active = mActive();
    const float fontScale = std::min(mRECT.W() / 88.0f, mRECT.H() / 24.0f);
    graphics.FillRect(active ? mColours.Expression() : mColours.Panel(), mRECT);
    graphics.DrawRect(mMouseHovered || mHovered() || active ? mColours.Text() : mColours.Border(), mRECT);
    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale,
                        active ? mColours.Panel() : mColours.Text(),
                        "Roboto-Regular"),
                      mLabel, mRECT);
  }

  void OnMouseDown(float, float, const iplug::igraphics::IMouseMod& mod) override
  {
    if (mod.L && mToggle)
      mToggle();
  }

  void OnMouseOver(float, float, const iplug::igraphics::IMouseMod&) override
  {
    mMouseHovered = true;
    SetDirty(false);
  }

  void OnMouseOut() override
  {
    mMouseHovered = false;
    SetDirty(false);
  }

private:
  const char* mLabel;
  std::function<bool()> mActive;
  std::function<bool()> mHovered;
  std::function<void()> mToggle;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  bool mMouseHovered = false;
};
}
#endif
