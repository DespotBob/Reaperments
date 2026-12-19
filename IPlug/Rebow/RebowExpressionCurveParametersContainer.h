#pragma once

#include <algorithm>
#include <array>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "IRebowColours.h"
#include "RebowColors.h"
#include "RebowPlugin.h"
#else
#include "IRebowColours.h"
#endif
#include "RebowExpressionCurveHeaderControl.h"
#include "Controls/RebowVelocityBarControl.h"
#include "Controls/RebowValueBoxControl.h"
#include "Controls/RebowShapeBoxControl.h"
#include "Controls/RebowMenuBoxControl.h"
#include "Controls/RebowToggleButtonControl.h"

#if IPLUG_EDITOR
class RebowExpressionCurveParametersContainer final : public iplug::igraphics::IContainerBase
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  RebowExpressionCurveParametersContainer(const iplug::igraphics::IRECT& bounds,
                                        const IRebowColours<iplug::igraphics::IColor>& colours,
                                        std::function<double()> noteLength,
                                        std::function<bool(int)> parameterHovered,
                                        std::function<int()> getVelocityScaleMode,
                                        std::function<int()> getVelocityScaleRatio,
                                        std::function<void(int, const iplug::igraphics::IRECT&)> openDropdown = nullptr)
  : IContainerBase(bounds,
                   [=](iplug::igraphics::IContainerBase* container,
                       const iplug::igraphics::IRECT& containerBounds) {
                     static_cast<RebowExpressionCurveParametersContainer*>(container)
                       ->AttachChildren(containerBounds);
                   })
  , mColours(colours)
  , mNoteLength(std::move(noteLength))
  , mParameterHovered(std::move(parameterHovered))
  , mGetVelocityScaleMode(std::move(getVelocityScaleMode))
  , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
  , mOpenDropdown(std::move(openDropdown))
  {
    SetIgnoreMouse(true);
    mVisible = true;
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    return editorBounds;
  }

  bool IsVisible() const { return mVisible; }

  void RestoreState()
  {
    SetVisible(mVisible);
  }

  void SetVisible(bool visible)
  {
    mVisible = visible;
    Hide(!visible);
    if (mVisibleChanged)
      mVisibleChanged(mVisible);
    SetDirty(false);
  }

  void SetVisibleChangedFunc(std::function<void(bool)> func)
  {
    mVisibleChanged = std::move(func);
  }

  /** Forwards the cursor position so the header control can highlight the hovered column.
   *  The page ignores the mouse, so the UI control relays hover events here. */
  void SetMousePosition(float x, float y)
  {
    if (mHeaderControl != nullptr)
    {
      mHeaderControl->SetMousePosition(x, y);
    }
  }

  void OnAttached() override
  {
    IContainerBase::OnAttached();
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    if (!mVisible)
      return;

    UpdateScale();
    // Column headers, "Expr"/"Dynamics" row labels and the drag hints are drawn by
    // RebowExpressionCurveHeaderControl so they show/hide with this page.
    Text(graphics, "Take-Over", 690, 46, 11, mColours.Muted(),
         iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Blend", 784, 46, 11, mColours.Muted(),
         iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Shape", 829, 46, 11, mColours.Muted(),
         iplug::igraphics::EAlign::Center, true);
  }

private:
  void AttachChildren(const iplug::igraphics::IRECT& bounds)
  {
    mHeaderControl = new RebowExpressionCurveHeaderControl(bounds, mColours);
    AddChildControl(mHeaderControl, kCtrlTagRebowExpressionCurveHeader);

    AddChildControl(new Rebow::Controls::RebowToggleButtonControl(
                      Rebow::Controls::RebowToggleButtonControl::BoundsFor(bounds, 100, 56),
                      kExpressionMute, "M", mColours.Expression(), mColours,
                      [this]() { return mParameterHovered(kExpressionMute); }),
                    kCtrlTagRebowExpressionMute);
    AddChildControl(new Rebow::Controls::RebowToggleButtonControl(
                      Rebow::Controls::RebowToggleButtonControl::BoundsFor(bounds, 128, 56),
                      kExpressionSolo, "S", mColours.Expression(), mColours,
                      [this]() { return mParameterHovered(kExpressionSolo); }),
                    kCtrlTagRebowExpressionSolo);

    AddChildControl(new Rebow::Controls::RebowVelocityBarControl(
                      Rebow::Controls::RebowVelocityBarControl::BoundsFor(bounds, 338, 56, 22),
                      kExpressionVelocityToAttackTime, 22, 0, mColours, true),
                    kCtrlTagRebowExpressionTimeBar);

    AddChildControl(new Rebow::Controls::RebowVelocityBarControl(
                      Rebow::Controls::RebowVelocityBarControl::BoundsFor(bounds, 410, 56, 22),
                      kExpressionVelocityToAttackShape, 22, 50, mColours, true),
                    kCtrlTagRebowExpressionShapeBar);

    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 156, 56),
                      kExpressionCC, mColours.Expression(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionCC); }, mColours),
                    kCtrlTagRebowValueExpressionCC);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 218, 56),
                      kExpressionMin, mColours.Expression(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionMin); }, mColours),
                    kCtrlTagRebowValueExpressionMin);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 280, 56),
                      kExpressionMax, mColours.Expression(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionMax); }, mColours),
                    kCtrlTagRebowValueExpressionMax);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 350, 56),
                      kExpressionAttackMs, mColours.Expression(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionAttackMs); }, mColours),
                    kCtrlTagRebowValueExpressionAttackMs);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 450, 56),
                      kExpressionDecayMs, mColours.Expression(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionDecayMs); }, mColours),
                    kCtrlTagRebowValueExpressionDecayMs);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 772, 56),
                      kExpressionBlendTimeMs, mColours.Text(), mNoteLength,
                      [this]() { return mParameterHovered(kExpressionBlendTimeMs); }, mColours),
                    kCtrlTagRebowValueExpressionBlendTimeMs);

    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 422, 56, 22),
                      kExpressionAttackShape, 22, 0,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kExpressionAttackShape); }, mColours),
                    kCtrlTagRebowShapeExpressionAttack);
    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 512, 56, 22),
                      kExpressionDecayShape, 22, 1,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kExpressionDecayShape); }, mColours),
                    kCtrlTagRebowShapeExpressionDecay);
    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 834, 56, 22),
                      kExpressionBlendShape, 22, 2,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kExpressionBlendShape); }, mColours),
                    kCtrlTagRebowShapeExpressionBlend);

    AddChildControl(new Rebow::Controls::RebowMenuBoxControl(
                      Rebow::Controls::RebowMenuBoxControl::BoundsFor(bounds, 646, 56, 120, 22),
                      kExpressionRetrigger, "", false,
                      [this]() { return mParameterHovered(kExpressionRetrigger); }, mColours,
                      mOpenDropdown),
                    kCtrlTagRebowMenuExpressionRetrigger);

    AddChildControl(new Rebow::Controls::RebowVelocityBarControl(
                      Rebow::Controls::RebowVelocityBarControl::BoundsFor(bounds, 338, 86, 22),
                      kDynamicsVelocityToAttackTime, 22, 0, mColours, false),
                    kCtrlTagRebowDynamicsTimeBar);
    AddChildControl(new Rebow::Controls::RebowVelocityBarControl(
                      Rebow::Controls::RebowVelocityBarControl::BoundsFor(bounds, 410, 86, 22),
                      kDynamicsVelocityToAttackShape, 22, 50, mColours, false),
                    kCtrlTagRebowDynamicsShapeBar);

    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 156, 86),
                      kDynamicsCC, mColours.Dynamics(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsCC); }, mColours),
                    kCtrlTagRebowValueDynamicsCC);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 218, 86),
                      kDynamicsMin, mColours.Dynamics(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsMin); }, mColours),
                    kCtrlTagRebowValueDynamicsMin);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 280, 86),
                      kDynamicsMax, mColours.Dynamics(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsMax); }, mColours),
                    kCtrlTagRebowValueDynamicsMax);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 350, 86),
                      kDynamicsAttackMs, mColours.Dynamics(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsAttackMs); }, mColours),
                    kCtrlTagRebowValueDynamicsAttackMs);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 450, 86),
                      kDynamicsDecayMs, mColours.Dynamics(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsDecayMs); }, mColours),
                    kCtrlTagRebowValueDynamicsDecayMs);
    AddChildControl(new Rebow::Controls::RebowValueBoxControl(
                      Rebow::Controls::RebowValueBoxControl::BoundsFor(bounds, 772, 86),
                      kDynamicsBlendTimeMs, mColours.Text(), mNoteLength,
                      [this]() { return mParameterHovered(kDynamicsBlendTimeMs); }, mColours),
                    kCtrlTagRebowValueDynamicsBlendTimeMs);

    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 422, 86, 22),
                      kDynamicsAttackShape, 22, 0,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kDynamicsAttackShape); }, mColours),
                    kCtrlTagRebowShapeDynamicsAttack);
    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 512, 86, 22),
                      kDynamicsDecayShape, 22, 1,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kDynamicsDecayShape); }, mColours),
                    kCtrlTagRebowShapeDynamicsDecay);
    AddChildControl(new Rebow::Controls::RebowShapeBoxControl(
                      Rebow::Controls::RebowShapeBoxControl::BoundsFor(bounds, 834, 86, 22),
                      kDynamicsBlendShape, 22, 2,
                      mGetVelocityScaleMode, mGetVelocityScaleRatio,
                      [this]() { return mParameterHovered(kDynamicsBlendShape); }, mColours),
                    kCtrlTagRebowShapeDynamicsBlend);

    AddChildControl(new Rebow::Controls::RebowMenuBoxControl(
                      Rebow::Controls::RebowMenuBoxControl::BoundsFor(bounds, 646, 86, 120, 22),
                      kDynamicsRetrigger, "", false,
                      [this]() { return mParameterHovered(kDynamicsRetrigger); }, mColours,
                      mOpenDropdown),
                    kCtrlTagRebowMenuDynamicsRetrigger);
    AddChildControl(new Rebow::Controls::RebowToggleButtonControl(
                      Rebow::Controls::RebowToggleButtonControl::BoundsFor(bounds, 100, 86),
                      kDynamicsMute, "M", mColours.Dynamics(), mColours,
                      [this]() { return mParameterHovered(kDynamicsMute); }),
                    kCtrlTagRebowDynamicsMute);
    AddChildControl(new Rebow::Controls::RebowToggleButtonControl(
                      Rebow::Controls::RebowToggleButtonControl::BoundsFor(bounds, 128, 86),
                      kDynamicsSolo, "S", mColours.Dynamics(), mColours,
                      [this]() { return mParameterHovered(kDynamicsSolo); }),
                    kCtrlTagRebowDynamicsSolo);
  }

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
    auto text = iplug::igraphics::IText(size * mFontScale, color, "Roboto-Regular",
                                         align, iplug::igraphics::EVAlign::Middle);
    if (bold)
      text = text.WithFont("Roboto-Regular");
    graphics.DrawText(text, string,
                      S(x, y - lineHeight * 0.5f,
                        align == iplug::igraphics::EAlign::Center ? 1 : 800 - x,
                        lineHeight));
  }

  void OnResize() override
  {
    UpdateScale();
    ForAllChildrenFunc([this](int, iplug::igraphics::IControl* child) {
      if (child == nullptr)
        return;

      const int tag = child->GetTag();
      if (tag == kCtrlTagRebowExpressionCurveHeader)
        child->SetTargetAndDrawRECTs(RebowExpressionCurveHeaderControl::BoundsFor(mRECT));
      else if (tag == kCtrlTagRebowExpressionMute)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowToggleButtonControl::BoundsFor(mRECT, 100, 56));
      else if (tag == kCtrlTagRebowExpressionSolo)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowToggleButtonControl::BoundsFor(mRECT, 128, 56));
      else if (tag == kCtrlTagRebowDynamicsMute)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowToggleButtonControl::BoundsFor(mRECT, 100, 86));
      else if (tag == kCtrlTagRebowDynamicsSolo)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowToggleButtonControl::BoundsFor(mRECT, 128, 86));
      else if (tag == kCtrlTagRebowExpressionTimeBar)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowVelocityBarControl::BoundsFor(mRECT, 338, 56, 22));
      else if (tag == kCtrlTagRebowExpressionShapeBar)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowVelocityBarControl::BoundsFor(mRECT, 410, 56, 22));
      else if (tag == kCtrlTagRebowValueExpressionCC)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 156, 56));
      else if (tag == kCtrlTagRebowValueExpressionMin)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 218, 56));
      else if (tag == kCtrlTagRebowValueExpressionMax)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 280, 56));
      else if (tag == kCtrlTagRebowValueExpressionAttackMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 350, 56));
      else if (tag == kCtrlTagRebowValueExpressionDecayMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 450, 56));
      else if (tag == kCtrlTagRebowValueExpressionBlendTimeMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 772, 56));
      else if (tag == kCtrlTagRebowShapeExpressionAttack)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 422, 56, 22));
      else if (tag == kCtrlTagRebowShapeExpressionDecay)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 512, 56, 22));
      else if (tag == kCtrlTagRebowShapeExpressionBlend)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 834, 56, 22));
      else if (tag == kCtrlTagRebowMenuExpressionRetrigger)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowMenuBoxControl::BoundsFor(mRECT, 646, 56, 120, 22));
      else if (tag == kCtrlTagRebowDynamicsTimeBar)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowVelocityBarControl::BoundsFor(mRECT, 338, 86, 22));
      else if (tag == kCtrlTagRebowDynamicsShapeBar)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowVelocityBarControl::BoundsFor(mRECT, 410, 86, 22));
      else if (tag == kCtrlTagRebowValueDynamicsCC)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 156, 86));
      else if (tag == kCtrlTagRebowValueDynamicsMin)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 218, 86));
      else if (tag == kCtrlTagRebowValueDynamicsMax)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 280, 86));
      else if (tag == kCtrlTagRebowValueDynamicsAttackMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 350, 86));
      else if (tag == kCtrlTagRebowValueDynamicsDecayMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 450, 86));
      else if (tag == kCtrlTagRebowValueDynamicsBlendTimeMs)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowValueBoxControl::BoundsFor(mRECT, 772, 86));
      else if (tag == kCtrlTagRebowShapeDynamicsAttack)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 422, 86, 22));
      else if (tag == kCtrlTagRebowShapeDynamicsDecay)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 512, 86, 22));
      else if (tag == kCtrlTagRebowShapeDynamicsBlend)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowShapeBoxControl::BoundsFor(mRECT, 834, 86, 22));
      else if (tag == kCtrlTagRebowMenuDynamicsRetrigger)
        child->SetTargetAndDrawRECTs(Rebow::Controls::RebowMenuBoxControl::BoundsFor(mRECT, 646, 86, 120, 22));
    });
  }

  bool mVisible = false;
  RebowExpressionCurveHeaderControl* mHeaderControl = nullptr;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  std::function<void(bool)> mVisibleChanged;
  std::function<double()> mNoteLength;
  std::function<bool(int)> mParameterHovered;
  std::function<int()> mGetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  std::function<void(int, const iplug::igraphics::IRECT&)> mOpenDropdown;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
};
#endif
