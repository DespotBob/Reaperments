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
    SetIgnoreMouse(false);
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

    if (mOpen)
      DrawDropdown(graphics);
  }

  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override
  {
    if (!mod.L)
      return;

    if (mOpen)
    {
      const auto* param = GetParam(0);
      if (param != nullptr)
      {
        for (int item = 0; item < param->NDisplayTexts(); ++item)
        {
          if (DropdownItemRect(item).Contains(x, y))
          {
            GetDelegate()->BeginInformHostOfParamChangeFromUI(GetParamIdx(0));
            SetValueFromUserInput(param->ToNormalized(static_cast<double>(item)), 0);
            GetDelegate()->EndInformHostOfParamChangeFromUI(GetParamIdx(0));
            mOpen = false;
            SetTargetRECT(mRECT);
            SetDirty(false);
            return;
          }
        }
      }
      mOpen = false;
      SetTargetRECT(mRECT);
      SetDirty(false);
      return;
    }

    if (mRECT.Contains(x, y))
    {
      mOpen = true;
      const auto dropdown = DropdownBounds();
      SetTargetRECT(dropdown);
      SetDirty(false);
    }
  }

  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod&) override
  {
    mLastX = x;
    mLastY = y;
    SetDirty(false);
  }

  void OnMouseOut() override
  {
    mLastX = -1.0f;
    mLastY = -1.0f;
    SetDirty(false);
  }

  bool IsOpen() const { return mOpen; }

  bool IsHit(float x, float y) const override
  {
    return mOpen ? DropdownBounds().Contains(x, y) : mRECT.Contains(x, y);
  }

private:
  iplug::igraphics::IRECT DropdownBounds() const
  {
    const int count = CountDisplayTexts();
    if (count == 0)
      return mRECT;
    const float scaleY = std::max(0.01f, mRECT.H() / 22.0f);
    const float rowHeight = 24.0f * scaleY;
    const float top = mParameter == kNoteLength
      ? mRECT.T - rowHeight * count
      : mRECT.T;
    const float bottom = mParameter == kNoteLength
      ? mRECT.B
      : mRECT.B + rowHeight * count;
    return {mRECT.L, top, mRECT.R, bottom};
  }

  iplug::igraphics::IRECT DropdownItemRect(int item) const
  {
    const float rowHeight = 24.0f;
    const float menuWidth = mRECT.W();
    const float scaleY = std::max(0.01f, mRECT.H() / 22.0f);
    const float menuY = mParameter == kNoteLength
      ? mRECT.T - rowHeight * scaleY * CountDisplayTexts()
      : mRECT.B;
    return {mRECT.L,
            menuY + item * rowHeight * scaleY,
            mRECT.L + menuWidth,
            menuY + (item + 1) * rowHeight * scaleY};
  }

  int CountDisplayTexts() const
  {
    const auto* param = GetParam(0);
    return param == nullptr ? 0 : param->NDisplayTexts();
  }

  void DrawDropdown(iplug::igraphics::IGraphics& graphics)
  {
    const int count = CountDisplayTexts();
    if (count == 0)
      return;

    const auto* param = GetParam(0);
    const int selected = static_cast<int>(std::lround(
      param->FromNormalized(GetValue(0))));
    const float scaleY = std::max(0.01f, mRECT.H() / 22.0f);
    const float rowHeight = 24.0f * scaleY;
    const auto first = DropdownItemRect(0);
    const auto menuBounds = iplug::igraphics::IRECT{
      first.L, first.T, first.R, first.T + rowHeight * count};

    graphics.FillRect(mColours.Panel(), menuBounds);
    graphics.DrawRect(mColours.Border(), menuBounds);

    for (int item = 0; item < count; ++item)
    {
      const auto row = DropdownItemRect(item).GetPadded(-1.0f);
      if (item == selected || row.Contains(mLastX, mLastY))
        graphics.FillRect(mColours.Grid(), row);
      graphics.DrawText(iplug::igraphics::IText(
                          11 * std::min(mRECT.W() / 120.0f, scaleY),
                          mColours.Text(), "Roboto-Regular",
                          iplug::igraphics::EAlign::Near),
                        param->GetDisplayText(item),
                        row.GetPadded(-6.0f));
    }
  }

private:
  int mParameter;
  const char* mLabel;
  bool mLabelLeft;
  std::function<bool()> mHovered;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  bool mOpen = false;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
};
#endif
