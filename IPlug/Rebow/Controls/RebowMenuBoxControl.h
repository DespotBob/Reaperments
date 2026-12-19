#pragma once

#include <array>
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
/** Displays an enum parameter or callback-backed value and opens a selectable list. */
class RebowMenuBoxControl final : public iplug::igraphics::IControl
{
public:
  /** When getValue is supplied the box renders a value from a callback instead of a plugin
   *  parameter (e.g. host state such as the behaviour page velocity scale mode) and owns its
   *  popup list: getItemText maps an item index to its display string and onSelect selects an
   *  item. designWidth/designHeight override the default 120x22 design box used for font
   *  scaling. All of these are optional and default to the original parameter-driven
   *  behaviour, where RebowUIControl draws the popup. */
  RebowMenuBoxControl(const iplug::igraphics::IRECT& bounds, int parameter,
                      const char* label, bool labelLeft,
                      std::function<bool()> hovered,
                      const IRebowColours<iplug::igraphics::IColor>& colours,
                      std::function<void(int, const iplug::igraphics::IRECT&)> openDropdown = nullptr,
                      std::function<int()> getValue = nullptr,
                      std::function<const char*(int)> getItemText = nullptr,
                      std::function<void(int)> onSelect = nullptr,
                      float designWidth = 120.0f, float designHeight = 22.0f,
                      float popupRowHeight = 24.0f, int popupItemCount = 0,
                      bool externallyManagedPopup = false)
  : IControl(bounds, parameter == -1 ? std::initializer_list<int>{}
                                     : std::initializer_list<int>{parameter})
  , mParameter(parameter)
  , mButtonRECT(bounds)
  , mLabel(label)
  , mLabelLeft(labelLeft)
  , mHovered(std::move(hovered))
  , mColours(colours)
  , mOpenDropdown(std::move(openDropdown))
  , mGetValue(std::move(getValue))
  , mGetItemText(std::move(getItemText))
  , mOnSelect(std::move(onSelect))
  , mDesignWidth(designWidth)
  , mDesignHeight(designHeight)
  , mPopupRowHeight(popupRowHeight)
  , mPopupItemCount(popupItemCount)
  , mExternallyManagedPopup(externallyManagedPopup)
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

  /** Mouse position in the host page's coordinates, used to highlight the popup row under
   *  the cursor. Only needed for the callback-driven popup mode. */
  void SetMousePosition(float x, float y) { mLastX = x; mLastY = y; }

  void Close() { mPopupOpen = false; }
  bool IsOpen() const { return mPopupOpen; }
  void DrawPopupOverlay(iplug::igraphics::IGraphics& graphics)
  {
    if (mPopupOpen)
      DrawPopup(graphics);
  }

  /** Raw mouse-down in host page coordinates (the behaviour page forwards input manually).
   *  Toggles the popup when the button is clicked. Returns true when consumed. */
  bool HandleMouseDown(float x, float y)
  {
    SetMousePosition(x, y);
    if (!mButtonRECT.Contains(x, y))
      return false;

    mPopupOpen = !mPopupOpen;
    SetDirty(false);
    return true;
  }

  /** Raw mouse-down routed to the popup list; call when the button click did not consume
   *  the event while the popup is open. Selects the clicked item and closes. Returns true
   *  when consumed. */
  bool HandlePopupMouseDown(float x, float y)
  {
    if (!mPopupOpen || !mGetValue)
      return false;

    SetMousePosition(x, y);
    const float rowHeight = PopupRowHeight();
    for (int item = 0; item < mPopupItemCount; ++item)
    {
      const iplug::igraphics::IRECT itemRect{
        mButtonRECT.L, mButtonRECT.B + item * rowHeight,
        mButtonRECT.R, mButtonRECT.B + (item + 1) * rowHeight};
      if (x >= itemRect.L && x < itemRect.R && y >= itemRect.T && y < itemRect.B)
      {
        if (mOnSelect)
          mOnSelect(item);
        mPopupOpen = false;
        SetDirty(false);
        return true;
      }
    }

    // Any click outside the list closes it.
    mPopupOpen = false;
    SetDirty(false);
    return true;
  }

  /** Raw mouse-move in host page coordinates; used to highlight the hovered popup row. */
  void HandleMouseDrag(float x, float y)
  {
    SetMousePosition(x, y);
    if (mPopupOpen)
      SetDirty(false);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    if (!mGetValue)
    {
      const auto* param = GetParam(0);
      if (param == nullptr)
        return;

      DrawButton(graphics);
      return;
    }

    DrawButton(graphics);
    if (mPopupOpen && !mExternallyManagedPopup)
      DrawPopup(graphics);
  }

  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override
  {
    if (!mod.L)
      return;

    if (!mButtonRECT.Contains(x, y))
      return;

    if (mGetValue)
    {
      mPopupOpen = !mPopupOpen;
      SetDirty(false);
      return;
    }

    const auto* param = GetParam(0);
    if (param == nullptr)
      return;

    if (mOpenDropdown)
      mOpenDropdown(mParameter, mButtonRECT);
    SetDirty(false);
  }

  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod&) override
  {
    SetDirty(false);
  }

  void OnMouseOut() override
  {
    SetDirty(false);
  }

  void OnResize() override
  {
    mButtonRECT = mRECT;
  }

private:
  float PopupRowHeight() const
  {
    return mPopupRowHeight * std::max(0.01f, mButtonRECT.W() / mDesignWidth);
  }

  void DrawButton(iplug::igraphics::IGraphics& graphics)
  {
    const float scaleX = std::max(0.01f, mButtonRECT.W() / mDesignWidth);
    const float scaleY = std::max(0.01f, mButtonRECT.H() / mDesignHeight);
    const float fontScale = std::min(scaleX, scaleY);

    if (mLabel[0] != '\0')
    {
      if (mLabelLeft)
      {
        graphics.DrawText(iplug::igraphics::IText(
                            11 * fontScale, mColours.MutedDark(), "Roboto-Regular",
                            iplug::igraphics::EAlign::Far),
                          mLabel,
                          {mButtonRECT.L - 130 * scaleX, mButtonRECT.T,
                           mButtonRECT.L - 8 * scaleX, mButtonRECT.B});
      }
      else
      {
        graphics.DrawText(iplug::igraphics::IText(
                            11 * fontScale, mColours.MutedDark(), "Roboto-Regular"),
                          mLabel,
                          {mButtonRECT.L, mButtonRECT.T - 38 * scaleY,
                           mButtonRECT.R, mButtonRECT.T - 22 * scaleY});
      }
    }

    graphics.FillRect(mColours.Panel(), mButtonRECT);
    graphics.DrawRect(mHovered() ? mColours.Text() : mColours.Border(), mButtonRECT);

    const char* text = nullptr;
    if (mGetValue)
    {
      if (mGetItemText)
        text = mGetItemText(mGetValue());
    }
    else
    {
      const auto* param = GetParam(0);
      const int value = static_cast<int>(std::lround(param->FromNormalized(GetValue(0))));
      if (mParameter == kExpressionRetrigger || mParameter == kDynamicsRetrigger)
        text = (std::array<const char*, 4>{"Soft", "Hard", "Ignore", "Legato"})[
          static_cast<std::size_t>(value)];
      else
        text = param->GetDisplayText(value);
    }

    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale, mColours.Text(), "Roboto-Regular",
                        iplug::igraphics::EAlign::Near),
                      text,
                        mButtonRECT.GetPadded(-8).GetReducedFromRight(16));
    graphics.DrawText(iplug::igraphics::IText(
                        11 * fontScale, mColours.Text(), "Roboto-Regular",
                        iplug::igraphics::EAlign::Center),
                      "v",
                        {mButtonRECT.R - 16 * scaleX, mButtonRECT.T,
                         mButtonRECT.R, mButtonRECT.B});
  }

  /** Callback-driven popup list drawn directly below the button, styled like the
   *  RebowUIControl dropdown. Item selection happens via HandlePopupMouseDown. */
  void DrawPopup(iplug::igraphics::IGraphics& graphics)
  {
    const float rowHeight = PopupRowHeight();
    const float fontScale = std::min(std::max(0.01f, mButtonRECT.W() / mDesignWidth),
                                     std::max(0.01f, mButtonRECT.H() / mDesignHeight));
    const auto menuBounds = iplug::igraphics::IRECT{
      mButtonRECT.L, mButtonRECT.B,
      mButtonRECT.R, mButtonRECT.B + rowHeight * mPopupItemCount};
    graphics.FillRect(mColours.Panel(), menuBounds);
    graphics.DrawRect(mColours.Border(), menuBounds);

    const int selected = mGetValue();
    for (int item = 0; item < mPopupItemCount; ++item)
    {
      const auto itemRect = iplug::igraphics::IRECT{
        menuBounds.L, menuBounds.T + item * rowHeight,
        menuBounds.R, menuBounds.T + (item + 1) * rowHeight};
      const auto row = itemRect.GetPadded(-1.0f);
      if (item == selected ||
          (mLastX >= itemRect.L && mLastX < itemRect.R &&
           mLastY >= itemRect.T && mLastY < itemRect.B))
        graphics.FillRect(mColours.Grid(), row);
      graphics.DrawText(iplug::igraphics::IText(
                          11 * fontScale, mColours.Text(), "Roboto-Regular",
                          iplug::igraphics::EAlign::Near),
                        mGetItemText(item),
                        row.GetPadded(-6.0f));
    }
  }

  int mParameter;
  iplug::igraphics::IRECT mButtonRECT;
  const char* mLabel;
  bool mLabelLeft;
  std::function<bool()> mHovered;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<void(int, const iplug::igraphics::IRECT&)> mOpenDropdown;
  std::function<int()> mGetValue;
  std::function<const char*(int)> mGetItemText;
  std::function<void(int)> mOnSelect;
  float mDesignWidth = 120.0f;
  float mDesignHeight = 22.0f;
  float mPopupRowHeight = 24.0f;
  int mPopupItemCount = 0;
  bool mExternallyManagedPopup = false;
  bool mPopupOpen = false;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
};
}
#endif