#include "RebowPlugin.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>

#include "IPlug_include_in_plug_src.h"
#include "IControls.h"
#include "RebowBackgroundControl.h"
#include "RebowExpressionCurveParametersContainer.h"
#include "RebowBehaviourContainer.h"
#include "RebowGraphControl.h"
#include "RebowResolutionControl.h"
#include "RebowUIControl.h"
#include "Controls/RebowVelocityBarControl.h"
#include "Controls/RebowValueBoxControl.h"
#include "Controls/RebowShapeBoxControl.h"
#include "Controls/RebowMenuBoxControl.h"
#include "Controls/RebowToggleButtonControl.h"
#include "Controls/RebowTabButtonControl.h"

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
      {
        if (auto* typed = dynamic_cast<RebowBehaviourContainer*>(behaviour))
        {
          typed->SetTargetAndDrawRECTs(RebowBehaviourContainer::BoundsFor(bounds));
          typed->RestoreState();
        }
      }
      if (auto* behaviourTab = graphics->GetControlWithTag(kCtrlTagRebowBehaviourTab))
      {
        behaviourTab->SetTargetAndDrawRECTs(Rebow::Controls::RebowTabButtonControl::BoundsFor(bounds, 760));
        if (auto* typed = dynamic_cast<Rebow::Controls::RebowTabButtonControl*>(behaviourTab))
          typed->RestoreState();
      }
      if (auto* expressionTab = graphics->GetControlWithTag(kCtrlTagRebowExpressionTab))
      {
        expressionTab->SetTargetAndDrawRECTs(Rebow::Controls::RebowTabButtonControl::BoundsFor(bounds, 664));
        if (auto* typed = dynamic_cast<Rebow::Controls::RebowTabButtonControl*>(expressionTab))
          typed->RestoreState();
      }
      if (auto* expressionParameters =
            graphics->GetControlWithTag(kCtrlTagRebowExpressionCurveParameters))
      {
        expressionParameters->SetTargetAndDrawRECTs(
          RebowExpressionCurveParametersContainer::BoundsFor(bounds));
        if (auto* typed = dynamic_cast<RebowExpressionCurveParametersContainer*>(expressionParameters))
          typed->RestoreState();
        if (auto* behaviour = graphics->GetControlWithTag(kCtrlTagRebowBehaviour))
        {
          if (auto* typed = dynamic_cast<RebowBehaviourContainer*>(behaviour))
            typed->RestoreState();
        }
      }
      if (auto* control = graphics->GetControlWithTag(kCtrlTagRebowMenuNoteLength))
        control->SetTargetAndDrawRECTs(Rebow::Controls::RebowMenuBoxControl::BoundsFor(bounds, 720, 376, 120, 22));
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
    auto* ui = new RebowUIControl(bounds, noteLength,
                                  [this]() { return mVelocityScaleMode; },
                                  [this]() { return mVelocityScaleRatio; },
                                  mColours);
    auto* expressionParameters = new RebowExpressionCurveParametersContainer(
      RebowExpressionCurveParametersContainer::BoundsFor(bounds),
      mColours,
      noteLength,
      [ui](int parameter) { return ui->IsParameterHovered(parameter); },
      [this]() { return mVelocityScaleMode; },
      [this]() { return mVelocityScaleRatio; },
      [ui](int parameter, const iplug::igraphics::IRECT& anchor) {
        ui->OpenDropdown(parameter, anchor);
      });
    graphics->AttachControl(expressionParameters, kCtrlTagRebowExpressionCurveParameters);
    expressionParameters->RestoreState();
    auto* behaviour = new RebowBehaviourContainer(
      RebowBehaviourContainer::BoundsFor(bounds),
      [this]() { return mVelocityScaleMode; },
      [this](int mode) { mVelocityScaleMode = mode; },
      [this]() { return mVelocityScaleRatio; },
      [this](int ratio) { mVelocityScaleRatio = ratio; },
      mColours);
    graphics->AttachControl(behaviour, kCtrlTagRebowBehaviour);
    behaviour->RestoreState();
    behaviour->SetVisibleChangedFunc([expressionParameters](bool behaviourVisible) {
      if (behaviourVisible)
        expressionParameters->Hide(true);
      else if (expressionParameters->IsVisible())
        expressionParameters->Hide(false);
    });
    ui->SetExpressionCurveParametersControl(expressionParameters);


    ui->SetBehaviourControl(behaviour);
    resolution->SetHoverFunc([ui]() { return ui->IsResolutionSliderHovered(); });
    graphics->AttachControl(ui, kCtrlTagRebowUI);
    auto* noteLengthMenu = new Rebow::Controls::RebowMenuBoxControl(
      Rebow::Controls::RebowMenuBoxControl::BoundsFor(bounds, 720, 376, 120, 22),
      kNoteLength, "NOTE LENGTH", true,
      [ui]() { return ui->IsParameterHovered(kNoteLength); },
      mColours,
      [ui](int parameter, const iplug::igraphics::IRECT& anchor) {
        ui->OpenDropdown(parameter, anchor);
      });
    graphics->AttachControl(noteLengthMenu, kCtrlTagRebowMenuNoteLength);
    auto* expressionTab = new Rebow::Controls::RebowTabButtonControl(
      Rebow::Controls::RebowTabButtonControl::BoundsFor(bounds, 664),
      "Expression",
      [expressionParameters]() { return expressionParameters->IsVisible(); },
      []() { return false; },
      [expressionParameters, behaviour]() {
        const bool visible = !expressionParameters->IsVisible();
        expressionParameters->SetVisible(visible);
        if (visible)
          behaviour->SetVisible(false);
      },
      mColours);
    expressionTab->RestoreState();
    graphics->AttachControl(expressionTab, kCtrlTagRebowExpressionTab);
    auto* behaviourTab = new Rebow::Controls::RebowTabButtonControl(
      Rebow::Controls::RebowTabButtonControl::BoundsFor(bounds, 760),
      "Behaviour",
      [behaviour]() { return behaviour->IsVisible(); },
      []() { return false; },
      [behaviour, expressionParameters]() {
        const bool visible = !behaviour->IsVisible();
        behaviour->SetVisible(visible);
        if (visible)
          expressionParameters->SetVisible(false);
      },
      mColours);
    behaviourTab->RestoreState();
    graphics->AttachControl(behaviourTab, kCtrlTagRebowBehaviourTab);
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
