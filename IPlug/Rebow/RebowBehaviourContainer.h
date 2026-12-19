#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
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
class RebowBehaviourControl final : public iplug::igraphics::IControl
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  RebowBehaviourControl(const iplug::igraphics::IRECT& bounds,
                        std::function<int()> getVelocityScaleMode,
                        std::function<void(int)> setVelocityScaleMode,
                        std::function<int()> getVelocityScaleRatio,
                        std::function<void(int)> setVelocityScaleRatio,
                        const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds)
  , mGetVelocityScaleMode(std::move(getVelocityScaleMode))
  , mSetVelocityScaleMode(std::move(setVelocityScaleMode))
  , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
  , mSetVelocityScaleRatio(std::move(setVelocityScaleRatio))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    return editorBounds;
  }

  bool IsVisible() const { return mVisible; }

  void RestoreState()
  {
    SetVisible(false);
  }

  void SetVisible(bool visible)
  {
    mVisible = visible;
    if (!visible)
      mDropdownOpen = false;
    if (mVisibleChanged)
      mVisibleChanged(mVisible);
    SetDirty(false);
  }

  void SetVisibleChangedFunc(std::function<void(bool)> func)
  {
    mVisibleChanged = std::move(func);
  }

  void SetMousePosition(float x, float y)
  {
    mLastX = x;
    mLastY = y;
  }

  bool HandleMouseDown(float x, float y)
  {
    if (!mVisible)
      return false;

    UpdateScale();
    mLastX = x;
    mLastY = y;

    if (Hit(S(250, 150, 180, 30), x, y))
    {
      mDropdownOpen = !mDropdownOpen;
      SetDirty(false);
      return true;
    }

    if (mDropdownOpen)
    {
      for (int item = 0; item < 3; ++item)
      {
        if (Hit(S(250, 180 + item * 30, 180, 30), x, y))
        {
          mSetVelocityScaleMode(item);
          mDropdownOpen = false;
          SetDirty(false);
          return true;
        }
      }
      mDropdownOpen = false;
    }

    if (Hit(S(450, 150, 300, 30), x, y))
    {
      const int ratio = std::clamp(
        static_cast<int>(std::lround((x - mOffsetX - 450 * mScaleX) *
                                     400 / (300 * mScaleX))),
        0, 400);
      mSetVelocityScaleRatio(ratio);
      mRatioDragging = true;
      SetDirty(false);
      return true;
    }

    return false;
  }

  bool HandleMouseDrag(float x, float y)
  {
    if (!mVisible || !mRatioDragging)
      return false;

    const int ratio = std::clamp(
      static_cast<int>(std::lround((x - mOffsetX - 450 * mScaleX) *
                                   400 / (300 * mScaleX))),
      0, 400);
    mSetVelocityScaleRatio(ratio);
    SetDirty(false);
    return true;
  }

  void HandleMouseUp()
  {
    mRatioDragging = false;
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();

    if (!mVisible)
      return;

    graphics.FillRect(mColours.Background(), mRECT);
    DrawPage(graphics);
  }

private:
  void UpdateScale()
  {
    mScaleX = std::max(0.01f, mRECT.W() / kDesignWidth);
    mScaleY = std::max(0.01f, mRECT.H() / kDesignHeight);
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

  void Text(iplug::igraphics::IGraphics& graphics, const char* string,
            float x, float y, float size, const iplug::igraphics::IColor& color,
            iplug::igraphics::EAlign align, bool bold = false) const
  {
    const float lineHeight = size + 4.0f;
    const auto text = iplug::igraphics::IText(size * mFontScale, color, "Roboto-Regular", align,
                                               iplug::igraphics::EVAlign::Middle)
      .WithFont("Roboto-Regular");
    graphics.DrawText(text, string,
                      S(x, y - lineHeight * 0.5f,
                        align == iplug::igraphics::EAlign::Center ? 1 : 800 - x,
                        lineHeight));
  }

  void DrawPage(iplug::igraphics::IGraphics& graphics)
  {
    Text(graphics, "BEHAVIOUR", 12, 62, 14, mColours.Text(),
         iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Velocity Scaling", 12, 166, 11, mColours.MutedDark(),
         iplug::igraphics::EAlign::Near, true);

    static constexpr std::array<const char*, 3> modeNames{"Factor", "Log", "Exp"};
    const int mode = std::clamp(mGetVelocityScaleMode(), 0, 2);
    const int ratio = mGetVelocityScaleRatio();

    const auto modeRect = S(250, 150, 180, 30);
    graphics.FillRect(mColours.Panel(), modeRect);
    graphics.DrawRect(Hit(modeRect, mLastX, mLastY) ? mColours.Text() : mColours.Border(), modeRect);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.Text(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near),
                      modeNames[mode], modeRect.GetPadded(-8));
    Text(graphics, "Scaling", 250, 138, 10, mColours.Muted(),
         iplug::igraphics::EAlign::Near, true);

    if (mDropdownOpen)
    {
      for (int item = 0; item < 3; ++item)
      {
        const auto row = S(250, 180 + item * 30, 180, 30);
        if (item == mode || Hit(row, mLastX, mLastY))
          graphics.FillRect(mColours.Grid(), row);
        graphics.DrawRect(mColours.Border(), row);
        graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.Text(), "Roboto-Regular",
                                                   iplug::igraphics::EAlign::Near),
                          modeNames[item], row.GetPadded(-8));
      }
    }

    const auto ratioRect = S(450, 150, 300, 30);
    const float fraction = std::clamp(ratio / 400.0f, 0.0f, 1.0f);
    graphics.FillRect(mColours.Panel(), ratioRect);
    graphics.FillRect(mColours.Expression().WithOpacity(0.35f),
                      S(450, 150, 300 * fraction, 30));
    graphics.FillRect(mColours.Expression(),
                      S(450 + 300 * fraction - 2, 150, 4, 30));
    graphics.DrawRect(Hit(ratioRect, mLastX, mLastY) ? mColours.Text() : mColours.Border(), ratioRect);
    char ratioText[32];
    std::snprintf(ratioText, sizeof(ratioText), "Ratio %d%%", ratio);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, mColours.Text(), "Roboto-Regular"),
                      ratioText, ratioRect);
    Text(graphics, "Ratio", 450, 138, 10, mColours.Muted(),
         iplug::igraphics::EAlign::Near, true);
  }

  std::function<int()> mGetVelocityScaleMode;
  std::function<void(int)> mSetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  std::function<void(int)> mSetVelocityScaleRatio;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<void(bool)> mVisibleChanged;
  bool mVisible = false;
  bool mDropdownOpen = false;
  bool mRatioDragging = false;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
};
#endif
