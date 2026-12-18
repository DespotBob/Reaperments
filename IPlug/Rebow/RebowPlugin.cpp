#include "RebowPlugin.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>

#include "IPlug_include_in_plug_src.h"
#include "IControls.h"
#include "RebowBackgroundControl.h"
#include "RebowBehaviourControl.h"
#include "RebowGraphControl.h"
#include "RebowResolutionControl.h"
#include "RebowUIControl.h"
#include "RebowVelocityBarControl.h"
#include "RebowValueBoxControl.h"
#include "RebowShapeBoxControl.h"
#include "RebowMenuBoxControl.h"

namespace
{
constexpr const char* kParamNames[kNumRebowParams] = {
  "Expression CC",
  "Expression Min",
  "Expression Max",
  "Dynamics CC",
  "Dynamics Min",
  "Dynamics Max",
  "Expression Attack",
  "Expression Decay",
  "Note Length",
  "Dynamics Attack",
  "Dynamics Decay",
  "Expression Retrigger",
  "Expression Blend Time",
  "Expression Blend Shape",
  "Dynamics Retrigger",
  "Dynamics Blend Time",
  "Dynamics Blend Shape",
  "Expression Attack Shape",
  "Expression Decay Shape",
  "Dynamics Attack Shape",
  "Dynamics Decay Shape",
  "Expression Velocity to Attack Shape",
  "Dynamics Velocity to Attack Shape",
  "Expression Velocity to Attack Time",
  "Dynamics Velocity to Attack Time",
  "Resolution",
  "Expression Mute",
  "Expression Solo",
  "Dynamics Mute",
  "Dynamics Solo"
};

}

RebowPlugin::RebowPlugin(const iplug::InstanceInfo& info)
: iplug::Plugin(info, iplug::MakeConfig(kNumRebowParams, 1))
{
#if IPLUG_DSP
  mPendingMidi.reserve(512);
  mInputEvents.reserve(512);
  mOutputEvents.reserve(4096);
#endif

  GetParam(kExpressionCC)->InitInt(kParamNames[kExpressionCC], 11, 0, 127, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kExpressionMin)->InitInt(kParamNames[kExpressionMin], 20, 0, 127, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kExpressionMax)->InitInt(kParamNames[kExpressionMax], 120, 0, 127, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kDynamicsCC)->InitInt(kParamNames[kDynamicsCC], 1, 0, 127, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kDynamicsMin)->InitInt(kParamNames[kDynamicsMin], 20, 0, 127, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kDynamicsMax)->InitInt(kParamNames[kDynamicsMax], 110, 0, 127, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kExpressionAttackMs)->InitInt(kParamNames[kExpressionAttackMs], 350, 1, 60000, "ms", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kExpressionDecayMs)->InitInt(kParamNames[kExpressionDecayMs], 750, 1, 60000, "ms", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kNoteLength)->InitEnum(kParamNames[kNoteLength], 8, {"4 Bars", "3 Bars", "2 Bars", "1/1", "1/2.", "1/2", "1/2T", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16"}, iplug::IParam::kFlagStepped);
  GetParam(kDynamicsAttackMs)->InitInt(kParamNames[kDynamicsAttackMs], 350, 1, 60000, "ms", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kDynamicsDecayMs)->InitInt(kParamNames[kDynamicsDecayMs], 750, 1, 60000, "ms", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kExpressionRetrigger)->InitEnum(kParamNames[kExpressionRetrigger], 0, {"Soft", "Hard", "Ignore", "Legato"}, iplug::IParam::kFlagStepped);
  GetParam(kExpressionBlendTimeMs)->InitInt(kParamNames[kExpressionBlendTimeMs], 300, 1, 5000, "ms", iplug::IParam::kFlagStepped);
  GetParam(kExpressionBlendShape)->InitInt(kParamNames[kExpressionBlendShape], 50, 0, 100, "", iplug::IParam::kFlagStepped);
  GetParam(kDynamicsRetrigger)->InitEnum(kParamNames[kDynamicsRetrigger], 0, {"Soft", "Hard", "Ignore", "Legato"}, iplug::IParam::kFlagStepped);
  GetParam(kDynamicsBlendTimeMs)->InitInt(kParamNames[kDynamicsBlendTimeMs], 300, 1, 5000, "ms", iplug::IParam::kFlagStepped);
  GetParam(kDynamicsBlendShape)->InitInt(kParamNames[kDynamicsBlendShape], 50, 0, 100, "", iplug::IParam::kFlagStepped);
  GetParam(kExpressionAttackShape)->InitInt(kParamNames[kExpressionAttackShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kExpressionDecayShape)->InitInt(kParamNames[kExpressionDecayShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kDynamicsAttackShape)->InitInt(kParamNames[kDynamicsAttackShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kDynamicsDecayShape)->InitInt(kParamNames[kDynamicsDecayShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kExpressionVelocityToAttackShape)->InitInt(kParamNames[kExpressionVelocityToAttackShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kDynamicsVelocityToAttackShape)->InitInt(kParamNames[kDynamicsVelocityToAttackShape], 50, 0, 100, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kExpressionVelocityToAttackTime)->InitInt(kParamNames[kExpressionVelocityToAttackTime], 0, 0, 100, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kDynamicsVelocityToAttackTime)->InitInt(kParamNames[kDynamicsVelocityToAttackTime], 0, 0, 100, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kResolutionHz)->InitInt(kParamNames[kResolutionHz], 10, 1, 20, "Hz", iplug::IParam::kFlagStepped);
  GetParam(kExpressionMute)->InitBool(kParamNames[kExpressionMute], false, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kExpressionSolo)->InitBool(kParamNames[kExpressionSolo], false, "", iplug::IParam::kFlagStepped, "Expression");
  GetParam(kDynamicsMute)->InitBool(kParamNames[kDynamicsMute], false, "", iplug::IParam::kFlagStepped, "Dynamics");
  GetParam(kDynamicsSolo)->InitBool(kParamNames[kDynamicsSolo], false, "", iplug::IParam::kFlagStepped, "Dynamics");

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return iplug::igraphics::MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS,
                                          GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [this](iplug::igraphics::IGraphics* graphics) {
    const auto bounds = graphics->GetBounds();

    if (graphics->NControls())
    {
      if (auto* background = graphics->GetControlWithTag(kCtrlTagRebowBackground))
        background->SetTargetAndDrawRECTs(bounds);
      if (auto* ui = graphics->GetControlWithTag(kCtrlTagRebowUI))
        ui->SetTargetAndDrawRECTs(bounds);
      if (auto* graph = graphics->GetControlWithTag(kCtrlTagRebowGraph))
        graph->SetTargetAndDrawRECTs(RebowGraphControl::BoundsFor(bounds));
      if (auto* resolution = graphics->GetControlWithTag(kCtrlTagRebowResolution))
        resolution->SetTargetAndDrawRECTs(RebowResolutionControl::BoundsFor(bounds));
      if (auto* behaviour = graphics->GetControlWithTag(kCtrlTagRebowBehaviour))
        behaviour->SetTargetAndDrawRECTs(RebowBehaviourControl::BoundsFor(bounds));
      if (auto* expressionTime = graphics->GetControlWithTag(kCtrlTagRebowExpressionTimeBar))
        expressionTime->SetTargetAndDrawRECTs(RebowVelocityBarControl::BoundsFor(bounds, 338, 56, 22));
      if (auto* expressionShape = graphics->GetControlWithTag(kCtrlTagRebowExpressionShapeBar))
        expressionShape->SetTargetAndDrawRECTs(RebowVelocityBarControl::BoundsFor(bounds, 410, 56, 22));
      if (auto* dynamicsTime = graphics->GetControlWithTag(kCtrlTagRebowDynamicsTimeBar))
        dynamicsTime->SetTargetAndDrawRECTs(RebowVelocityBarControl::BoundsFor(bounds, 338, 86, 22));
      if (auto* dynamicsShape = graphics->GetControlWithTag(kCtrlTagRebowDynamicsShapeBar))
        dynamicsShape->SetTargetAndDrawRECTs(RebowVelocityBarControl::BoundsFor(bounds, 410, 86, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionCC))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 156, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionMin))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 218, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionMax))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 280, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionAttackMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 350, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionDecayMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 450, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsCC))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 156, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsMin))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 218, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsMax))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 280, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsAttackMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 350, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsDecayMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 450, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueExpressionBlendTimeMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 772, 56));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowValueDynamicsBlendTimeMs))
        control->SetTargetAndDrawRECTs(RebowValueBoxControl::BoundsFor(bounds, 772, 86));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeExpressionAttack))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 422, 56, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeExpressionDecay))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 512, 56, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeDynamicsAttack))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 422, 86, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeDynamicsDecay))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 512, 86, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeExpressionBlend))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 834, 56, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowShapeDynamicsBlend))
        control->SetTargetAndDrawRECTs(RebowShapeBoxControl::BoundsFor(bounds, 834, 86, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowMenuExpressionRetrigger))
        control->SetTargetAndDrawRECTs(RebowMenuBoxControl::BoundsFor(bounds, 646, 56, 120, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowMenuDynamicsRetrigger))
        control->SetTargetAndDrawRECTs(RebowMenuBoxControl::BoundsFor(bounds, 646, 86, 120, 22));
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowMenuNoteLength))
        control->SetTargetAndDrawRECTs(RebowMenuBoxControl::BoundsFor(bounds, 720, 376, 120, 22));
      if (auto* title = graphics->GetControlWithTag(kCtrlTagRebowTitle))
        title->SetTargetAndDrawRECTs(bounds);
      return;
    }

    graphics->SetLayoutOnResize(true);
    graphics->AttachCornerResizer(iplug::igraphics::EUIResizerMode::Size, true);
    graphics->EnableMouseOver(true);
    
    if (!graphics->LoadFont("Roboto-Regular", "Arial",
                            iplug::igraphics::ETextStyle::Normal))
    {
      graphics->LoadFont("Roboto-Regular", "Segoe UI",
                         iplug::igraphics::ETextStyle::Normal);
    }
    graphics->AttachControl(new RebowBackgroundControl(bounds, mColours),
                            kCtrlTagRebowBackground);
    auto noteLength = [this]() {
      int numerator = 4;
      int denominator = 4;
      GetTimeSig(numerator, denominator);
      return RebowEngine::NoteLengthSeconds(
        static_cast<int>(std::lround(GetParam(kNoteLength)->Value())),
        GetTempo(), numerator, denominator);
    };
    // Attached before the UI control so the curve preview draws underneath it; the UI
    // control's dropdown menus and behaviour page then stay on top of the graph.
    graphics->AttachControl(new RebowGraphControl(RebowGraphControl::BoundsFor(bounds), noteLength,
                                                  [this]() { return mVelocityScaleMode; },
                                                  [this]() { return mVelocityScaleRatio; },
                                                  mColours),
                            kCtrlTagRebowGraph);
    // Attached before the UI control so the slider draws underneath it; the behaviour
    // page then covers it, and the UI control keeps handling all input in its area.
    auto* resolution = new RebowResolutionControl(RebowResolutionControl::BoundsFor(bounds), mColours);
    graphics->AttachControl(resolution, kCtrlTagRebowResolution);
    auto* behaviour = new RebowBehaviourControl(
      RebowBehaviourControl::BoundsFor(bounds),
      [this]() { return mVelocityScaleMode; },
      [this](int mode) { mVelocityScaleMode = mode; },
      [this]() { return mVelocityScaleRatio; },
      [this](int ratio) { mVelocityScaleRatio = ratio; },
      mColours);
    graphics->AttachControl(behaviour, kCtrlTagRebowBehaviour);
    behaviour->SetVisibleChangedFunc([graphics](bool behaviourVisible) {
      static constexpr int kNormalPageTags[] = {
        kCtrlTagRebowResolution,
        kCtrlTagRebowExpressionTimeBar,
        kCtrlTagRebowExpressionShapeBar,
        kCtrlTagRebowDynamicsTimeBar,
        kCtrlTagRebowDynamicsShapeBar,
        kCtrlTagRebowValueExpressionCC,
        kCtrlTagRebowValueExpressionMin,
        kCtrlTagRebowValueExpressionMax,
        kCtrlTagRebowValueExpressionAttackMs,
        kCtrlTagRebowValueExpressionDecayMs,
        kCtrlTagRebowValueDynamicsCC,
        kCtrlTagRebowValueDynamicsMin,
        kCtrlTagRebowValueDynamicsMax,
        kCtrlTagRebowValueDynamicsAttackMs,
        kCtrlTagRebowValueDynamicsDecayMs,
        kCtrlTagRebowValueExpressionBlendTimeMs,
        kCtrlTagRebowValueDynamicsBlendTimeMs,
        kCtrlTagRebowShapeExpressionAttack,
        kCtrlTagRebowShapeExpressionDecay,
        kCtrlTagRebowShapeDynamicsAttack,
        kCtrlTagRebowShapeDynamicsDecay,
        kCtrlTagRebowShapeExpressionBlend,
        kCtrlTagRebowShapeDynamicsBlend,
        kCtrlTagRebowMenuExpressionRetrigger,
        kCtrlTagRebowMenuDynamicsRetrigger,
        kCtrlTagRebowMenuNoteLength
      };
      for (int tag : kNormalPageTags)
      {
        if (auto* control = graphics->GetControlWithTag(tag))
          control->Hide(behaviourVisible);
      }
    });
    auto* expressionTimeBar = new RebowVelocityBarControl(
      RebowVelocityBarControl::BoundsFor(bounds, 338, 56, 22),
      kExpressionVelocityToAttackTime, 22, 0, mColours, true);
    graphics->AttachControl(expressionTimeBar, kCtrlTagRebowExpressionTimeBar);
    auto* expressionShapeBar = new RebowVelocityBarControl(
      RebowVelocityBarControl::BoundsFor(bounds, 410, 56, 22),
      kExpressionVelocityToAttackShape, 22, 50, mColours, true);
    graphics->AttachControl(expressionShapeBar, kCtrlTagRebowExpressionShapeBar);
    auto* dynamicsTimeBar = new RebowVelocityBarControl(
      RebowVelocityBarControl::BoundsFor(bounds, 338, 86, 22),
      kDynamicsVelocityToAttackTime, 22, 0, mColours, false);
    graphics->AttachControl(dynamicsTimeBar, kCtrlTagRebowDynamicsTimeBar);
    auto* dynamicsShapeBar = new RebowVelocityBarControl(
      RebowVelocityBarControl::BoundsFor(bounds, 410, 86, 22),
      kDynamicsVelocityToAttackShape, 22, 50, mColours, false);
    graphics->AttachControl(dynamicsShapeBar, kCtrlTagRebowDynamicsShapeBar);
    auto* ui = new RebowUIControl(bounds, noteLength,
                                  [this]() { return mVelocityScaleMode; },
                                  [this]() { return mVelocityScaleRatio; },
                                  mColours);
    auto attachValue = [&](int tag, int parameter, float x, float y,
                           const iplug::igraphics::IColor& color) {
      auto* control = new RebowValueBoxControl(
        RebowValueBoxControl::BoundsFor(bounds, x, y),
        parameter, color, noteLength,
        [ui, parameter]() { return ui->IsParameterHovered(parameter); },
        mColours);
      graphics->AttachControl(control, tag);
    };
    attachValue(kCtrlTagRebowValueExpressionCC, kExpressionCC, 156, 56, mColours.Expression());
    attachValue(kCtrlTagRebowValueExpressionMin, kExpressionMin, 218, 56, mColours.Expression());
    attachValue(kCtrlTagRebowValueExpressionMax, kExpressionMax, 280, 56, mColours.Expression());
    attachValue(kCtrlTagRebowValueExpressionAttackMs, kExpressionAttackMs, 350, 56, mColours.Expression());
    attachValue(kCtrlTagRebowValueExpressionDecayMs, kExpressionDecayMs, 450, 56, mColours.Expression());
    attachValue(kCtrlTagRebowValueDynamicsCC, kDynamicsCC, 156, 86, mColours.Dynamics());
    attachValue(kCtrlTagRebowValueDynamicsMin, kDynamicsMin, 218, 86, mColours.Dynamics());
    attachValue(kCtrlTagRebowValueDynamicsMax, kDynamicsMax, 280, 86, mColours.Dynamics());
    attachValue(kCtrlTagRebowValueDynamicsAttackMs, kDynamicsAttackMs, 350, 86, mColours.Dynamics());
    attachValue(kCtrlTagRebowValueDynamicsDecayMs, kDynamicsDecayMs, 450, 86, mColours.Dynamics());
    attachValue(kCtrlTagRebowValueExpressionBlendTimeMs, kExpressionBlendTimeMs, 772, 56, mColours.Text());
    attachValue(kCtrlTagRebowValueDynamicsBlendTimeMs, kDynamicsBlendTimeMs, 772, 86, mColours.Text());

    auto attachShape = [&](int tag, int parameter, float x, float y, int mode) {
      auto* control = new RebowShapeBoxControl(
        RebowShapeBoxControl::BoundsFor(bounds, x, y, 22),
        parameter, 22, mode,
        [this]() { return mVelocityScaleMode; },
        [this]() { return mVelocityScaleRatio; },
        [ui, parameter]() { return ui->IsParameterHovered(parameter); },
        mColours);
      graphics->AttachControl(control, tag);
    };
    attachShape(kCtrlTagRebowShapeExpressionAttack, kExpressionAttackShape, 422, 56, 0);
    attachShape(kCtrlTagRebowShapeExpressionDecay, kExpressionDecayShape, 512, 56, 1);
    attachShape(kCtrlTagRebowShapeDynamicsAttack, kDynamicsAttackShape, 422, 86, 0);
    attachShape(kCtrlTagRebowShapeDynamicsDecay, kDynamicsDecayShape, 512, 86, 1);
    attachShape(kCtrlTagRebowShapeExpressionBlend, kExpressionBlendShape, 834, 56, 2);
    attachShape(kCtrlTagRebowShapeDynamicsBlend, kDynamicsBlendShape, 834, 86, 2);

    auto attachMenu = [&](int tag, int parameter, float x, float y,
                          float width, float height, const char* label, bool labelLeft) {
      auto* control = new RebowMenuBoxControl(
        RebowMenuBoxControl::BoundsFor(bounds, x, y, width, height),
        parameter, label, labelLeft,
        [ui, parameter]() { return ui->IsParameterHovered(parameter); },
        mColours);
      graphics->AttachControl(control, tag);
    };
    attachMenu(kCtrlTagRebowMenuExpressionRetrigger, kExpressionRetrigger, 646, 56, 120, 22, "", false);
    attachMenu(kCtrlTagRebowMenuDynamicsRetrigger, kDynamicsRetrigger, 646, 86, 120, 22, "", false);
    attachMenu(kCtrlTagRebowMenuNoteLength, kNoteLength, 720, 376, 120, 22, "NOTE LENGTH", true);

    ui->SetBehaviourControl(behaviour);
    resolution->SetHoverFunc([ui]() { return ui->IsResolutionSliderHovered(); });
    expressionTimeBar->SetHoverFunc([ui]() { return ui->IsParameterHovered(kExpressionVelocityToAttackTime); });
    expressionShapeBar->SetHoverFunc([ui]() { return ui->IsParameterHovered(kExpressionVelocityToAttackShape); });
    dynamicsTimeBar->SetHoverFunc([ui]() { return ui->IsParameterHovered(kDynamicsVelocityToAttackTime); });
    dynamicsShapeBar->SetHoverFunc([ui]() { return ui->IsParameterHovered(kDynamicsVelocityToAttackShape); });
    graphics->AttachControl(ui, kCtrlTagRebowUI);
    // Attached last so the title draws above the other controls.
    graphics->AttachControl(new RebowTitleControl(bounds, mColours), kCtrlTagRebowTitle);
  };
#endif
}

#if IPLUG_EDITOR
bool RebowPlugin::OnHostRequestingSupportedViewConfiguration(int width, int height)
{
  return ConstrainEditorResize(width, height);
}

void RebowPlugin::OnHostSelectedViewConfiguration(int width, int height)
{
  if (GetUI())
    GetUI()->Resize(width, height, 1.0f, true);
}
#endif

#if IPLUG_DSP
int RebowPlugin::ReadInt(int parameter) const
{
  return static_cast<int>(std::lround(GetParam(parameter)->Value()));
}

RebowEngine::Parameters RebowPlugin::ReadParameters() const
{
  RebowEngine::Parameters parameters;
  parameters.expressionCC = ReadInt(kExpressionCC);
  parameters.expressionMin = ReadInt(kExpressionMin);
  parameters.expressionMax = ReadInt(kExpressionMax);
  parameters.dynamicsCC = ReadInt(kDynamicsCC);
  parameters.dynamicsMin = ReadInt(kDynamicsMin);
  parameters.dynamicsMax = ReadInt(kDynamicsMax);
  parameters.expressionAttackMs = ReadInt(kExpressionAttackMs);
  parameters.expressionDecayMs = ReadInt(kExpressionDecayMs);
  parameters.noteLength = ReadInt(kNoteLength);
  parameters.dynamicsAttackMs = ReadInt(kDynamicsAttackMs);
  parameters.dynamicsDecayMs = ReadInt(kDynamicsDecayMs);
  parameters.expressionRetrigger = ReadInt(kExpressionRetrigger);
  parameters.expressionBlendTimeMs = ReadInt(kExpressionBlendTimeMs);
  parameters.expressionBlendShape = ReadInt(kExpressionBlendShape);
  parameters.dynamicsRetrigger = ReadInt(kDynamicsRetrigger);
  parameters.dynamicsBlendTimeMs = ReadInt(kDynamicsBlendTimeMs);
  parameters.dynamicsBlendShape = ReadInt(kDynamicsBlendShape);
  parameters.expressionAttackShape = ReadInt(kExpressionAttackShape);
  parameters.expressionDecayShape = ReadInt(kExpressionDecayShape);
  parameters.dynamicsAttackShape = ReadInt(kDynamicsAttackShape);
  parameters.dynamicsDecayShape = ReadInt(kDynamicsDecayShape);
  parameters.expressionVelocityToAttackShape = ReadInt(kExpressionVelocityToAttackShape);
  parameters.dynamicsVelocityToAttackShape = ReadInt(kDynamicsVelocityToAttackShape);
  parameters.expressionVelocityToAttackTime = ReadInt(kExpressionVelocityToAttackTime);
  parameters.dynamicsVelocityToAttackTime = ReadInt(kDynamicsVelocityToAttackTime);
  parameters.resolutionHz = ReadInt(kResolutionHz);
  parameters.expressionMute = ReadInt(kExpressionMute) != 0;
  parameters.expressionSolo = ReadInt(kExpressionSolo) != 0;
  parameters.dynamicsMute = ReadInt(kDynamicsMute) != 0;
  parameters.dynamicsSolo = ReadInt(kDynamicsSolo) != 0;
  parameters.velocityScaleMode = mVelocityScaleMode;
  parameters.velocityScaleRatio = mVelocityScaleRatio;
  return parameters;
}

void RebowPlugin::ProcessMidiMsg(const iplug::IMidiMsg& message)
{
  mPendingMidi.push_back(message);
}

void RebowPlugin::ProcessSysEx(const iplug::ISysEx& message)
{
  SendSysEx(message);
}

void RebowPlugin::ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int nFrames)
{
  mInputEvents.clear();
  for (const iplug::IMidiMsg& message : mPendingMidi)
    mInputEvents.push_back({message.mOffset, message.mStatus, message.mData1, message.mData2});

  int numerator = 4;
  int denominator = 4;
  GetTimeSig(numerator, denominator);
  mEngine.ProcessBlock(ReadParameters(), GetTempo(), numerator, denominator,
                       GetSampleRate(), nFrames, mInputEvents, mOutputEvents);

  for (const RebowEngine::MidiEvent& event : mOutputEvents)
    SendMidiMsg(iplug::IMidiMsg(event.offset, event.status, event.data1, event.data2));

  mPendingMidi.clear();

  const int channels = NOutChansConnected();
  for (int channel = 0; channel < channels; ++channel)
    std::fill_n(outputs[channel], nFrames, static_cast<iplug::sample>(0));

  mSamplesSinceDisplayUpdate += nFrames;
  if (mSamplesSinceDisplayUpdate >= static_cast<int>(GetSampleRate() / 30.0))
  {
    mSamplesSinceDisplayUpdate = 0;
    iplug::ISenderData<1, RebowDisplayData> packet(kCtrlTagRebowUI, 1, 0);
    const RebowEngine::DisplayState state = mEngine.GetDisplayState();
    for (std::size_t channel = 0; channel < state.size(); ++channel)
    {
      packet.vals[0].active[channel] = state[channel].active;
      packet.vals[0].age[channel] = static_cast<float>(state[channel].age);
      packet.vals[0].expressionActive[channel] = state[channel].expressionActive;
      packet.vals[0].dynamicsActive[channel] = state[channel].dynamicsActive;
      packet.vals[0].expressionAge[channel] = static_cast<float>(state[channel].expressionAge);
      packet.vals[0].dynamicsAge[channel] = static_cast<float>(state[channel].dynamicsAge);
      packet.vals[0].expression[channel] = static_cast<float>(state[channel].expression);
      packet.vals[0].dynamics[channel] = static_cast<float>(state[channel].dynamics);
      packet.vals[0].expressionVelocity[channel] = static_cast<float>(state[channel].expressionVelocity);
      packet.vals[0].dynamicsVelocity[channel] = static_cast<float>(state[channel].dynamicsVelocity);
      packet.vals[0].expressionBlend[channel] = state[channel].expressionBlend;
      packet.vals[0].dynamicsBlend[channel] = state[channel].dynamicsBlend;
      packet.vals[0].expressionBlendValue[channel] = static_cast<float>(state[channel].expressionBlendValue);
      packet.vals[0].dynamicsBlendValue[channel] = static_cast<float>(state[channel].dynamicsBlendValue);
    }
    packet.vals[0].lastNoteChannel = mEngine.GetLastNoteChannel();
    mDisplaySender.PushData(packet);
  }
}

void RebowPlugin::OnIdle()
{
  mDisplaySender.TransmitDataToControlsWithTags(*this, {
    kCtrlTagRebowUI, kCtrlTagRebowGraph,
    kCtrlTagRebowShapeExpressionAttack,
    kCtrlTagRebowShapeDynamicsAttack
  });
}

void RebowPlugin::OnReset()
{
  mEngine.Reset();
  mPendingMidi.clear();
  mSamplesSinceDisplayUpdate = 0;
}
#endif
