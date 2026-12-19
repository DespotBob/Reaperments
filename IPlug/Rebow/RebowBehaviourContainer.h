#pragma once

#include <algorithm>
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
#include "Controls/RebowMenuBoxControl.h"
#include "RebowVelocityScaleRatioControl.h"

#if IPLUG_EDITOR
/** The Behaviour page. It is an IContainerBase that hosts the page's interactive
 *  controls as child IControls: the velocity scale mode uses the shared
 *  Rebow::Controls::RebowMenuBoxControl (callback-driven popup mode, since the mode is host state rather
 *  than a parameter) and the ratio is a RebowVelocityScaleRatioControl; the static
 *  labels are drawn here. The page ignores the mouse and RebowUIControl forwards input
 *  through HandleMouseDown/HandleMouseDrag/HandleMouseUp and SetMousePosition. */
class RebowBehaviourContainer final : public iplug::igraphics::IContainerBase
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  RebowBehaviourContainer(const iplug::igraphics::IRECT& bounds,
                        std::function<int()> getVelocityScaleMode,
                        std::function<void(int)> setVelocityScaleMode,
                        std::function<int()> getVelocityScaleRatio,
                        std::function<void(int)> setVelocityScaleRatio,
                        const IRebowColours<iplug::igraphics::IColor>& colours)
  : IContainerBase(bounds,
                   [=](iplug::igraphics::IContainerBase* container,
                       const iplug::igraphics::IRECT& containerBounds) {
                     static_cast<RebowBehaviourContainer*>(container)
                       ->AttachChildren(containerBounds);
                   })
  , mGetVelocityScaleMode(std::move(getVelocityScaleMode))
  , mSetVelocityScaleMode(std::move(setVelocityScaleMode))
  , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
  , mSetVelocityScaleRatio(std::move(setVelocityScaleRatio))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
    mDropdown = new Rebow::Controls::RebowMenuBoxControl(
      DropdownBoundsFor(bounds), -1, "", false,
      [this]() { return mDropdown->GetRECT().Contains(mLastX, mLastY); }, mColours,
      nullptr, mGetVelocityScaleMode, GetModeName, mSetVelocityScaleMode,
      180.0f, 30.0f, 30.0f, 3, true);
    mRatio = new RebowVelocityScaleRatioControl(
      bounds, mGetVelocityScaleRatio, mSetVelocityScaleRatio, mColours);
  }

  ~RebowBehaviourContainer() override
  {
    // Once attached the graphics object owns the children; only clean up when they
    // were never added (e.g. in control tests that never attach the page).
    if (!mChildrenAttached)
    {
      delete mDropdown;
      delete mRatio;
    }
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    return editorBounds;
  }

  static const char* GetModeName(int item)
  {
    static constexpr std::array<const char*, 3> kModeNames{"Factor", "Log", "Exp"};
    return kModeNames[item < 0 ? 0 : (item > 2 ? 2 : item)];
  }

  bool IsVisible() const { return mVisible; }

  void DrawPopupOverlay(iplug::igraphics::IGraphics& graphics)
  {
    if (mVisible)
      mDropdown->DrawPopupOverlay(graphics);
  }

  void RestoreState()
  {
    SetVisible(mVisible);
  }

  void SetVisible(bool visible)
  {
    mVisible = visible;
    if (!visible)
      mDropdown->Close();
    // The child widgets draw as top-level controls, so they must be hidden with the
    // page; IContainerBase::Hide propagates to children.
    Hide(!visible);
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
    mDropdown->SetMousePosition(x, y);
    mRatio->SetMousePosition(x, y);
  }

  bool HandleMouseDown(float x, float y)
  {
    if (!mVisible)
      return false;

    if (mDropdown->IsOpen() && mDropdown->HandlePopupMouseDown(x, y))
    {
      SetDirty(false);
      return true;
    }

    if (mDropdown->HandleMouseDown(x, y))
    {
      SetDirty(false);
      return true;
    }

    if (mRatio->HandleMouseDown(x, y))
    {
      SetDirty(false);
      return true;
    }

    return false;
  }

  bool HandleMouseDrag(float x, float y)
  {
    if (!mVisible)
      return false;

    if (mDropdown->IsOpen())
      mDropdown->HandleMouseDrag(x, y);

    if (mRatio->HandleMouseDrag(x, y))
    {
      SetDirty(false);
      return true;
    }

    return false;
  }

  void HandleMouseUp()
  {
    mRatio->EndDrag();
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

  /** Static labels only; the interactive widgets are drawn by the child controls. */
  void DrawPage(iplug::igraphics::IGraphics& graphics)
  {
    Text(graphics, "BEHAVIOUR", 12, 62, 14, mColours.Text(),
         iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Velocity Scaling", 12, 166, 11, mColours.MutedDark(),
         iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Scaling", 250, 138, 10, mColours.Muted(),
         iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Ratio", 450, 138, 10, mColours.Muted(),
         iplug::igraphics::EAlign::Near, true);
  }

  /** The menu box draws its button over its whole rect, so it gets its own design rect
   *  (250,150,180x30) within the page rather than the page bounds. */
  static iplug::igraphics::IRECT DropdownBoundsFor(const iplug::igraphics::IRECT& pageBounds)
  {
    return Rebow::Controls::RebowMenuBoxControl::BoundsFor(pageBounds, 250.0f, 150.0f, 180.0f, 30.0f);
  }

  void AttachChildren(const iplug::igraphics::IRECT& bounds)
  {
    if (mChildrenAttached)
      return;

    mDropdown->SetTargetAndDrawRECTs(DropdownBoundsFor(bounds));
    mRatio->SetTargetAndDrawRECTs(bounds);
    AddChildControl(mDropdown, kCtrlTagRebowVelocityScaleDropdown);
    AddChildControl(mRatio, kCtrlTagRebowVelocityScaleRatio);
    mChildrenAttached = true;
  }

  void OnResize() override
  {
    mDropdown->SetTargetAndDrawRECTs(DropdownBoundsFor(mRECT));
    // The ratio control maps page design coordinates itself, so it shares the container
    // bounds; the default resize split is not wanted here.
    ForAllChildrenFunc([this](int, iplug::igraphics::IControl* child) {
      if (child != mDropdown)
        child->SetTargetRECT(mRECT);
    });
  }

  std::function<int()> mGetVelocityScaleMode;
  std::function<void(int)> mSetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  std::function<void(int)> mSetVelocityScaleRatio;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<void(bool)> mVisibleChanged;
  Rebow::Controls::RebowMenuBoxControl* mDropdown = nullptr;
  RebowVelocityScaleRatioControl* mRatio = nullptr;
  bool mChildrenAttached = false;
  bool mVisible = false;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
};
#endif
