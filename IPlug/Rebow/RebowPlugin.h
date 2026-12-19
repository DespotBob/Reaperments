#pragma once

#include <array>
#include <vector>

#include "IPlug_include_in_plug_hdr.h"
#include "ISender.h"
#include "RebowColors.h"
#include "RebowEngine.h"

enum ERebowParams
{
  kExpressionCC = 0,
  kExpressionMin,
  kExpressionMax,
  kDynamicsCC,
  kDynamicsMin,
  kDynamicsMax,
  kExpressionAttackMs,
  kExpressionDecayMs,
  kNoteLength,
  kDynamicsAttackMs,
  kDynamicsDecayMs,
  kExpressionRetrigger,
  kExpressionBlendTimeMs,
  kExpressionBlendShape,
  kDynamicsRetrigger,
  kDynamicsBlendTimeMs,
  kDynamicsBlendShape,
  kExpressionAttackShape,
  kExpressionDecayShape,
  kDynamicsAttackShape,
  kDynamicsDecayShape,
  kExpressionVelocityToAttackShape,
  kDynamicsVelocityToAttackShape,
  kExpressionVelocityToAttackTime,
  kDynamicsVelocityToAttackTime,
  kResolutionHz,
  kExpressionMute,
  kExpressionSolo,
  kDynamicsMute,
  kDynamicsSolo,
  kNumRebowParams
};

struct RebowDisplayData
{
  std::array<unsigned char, 16> active{};
  std::array<unsigned char, 16> expressionActive{};
  std::array<unsigned char, 16> dynamicsActive{};
  std::array<float, 16> age{};
  std::array<float, 16> expressionAge{};
  std::array<float, 16> dynamicsAge{};
  std::array<float, 16> expression{};
  std::array<float, 16> dynamics{};
  std::array<float, 16> expressionVelocity{};
  std::array<float, 16> dynamicsVelocity{};
  std::array<unsigned char, 16> expressionBlend{};
  std::array<unsigned char, 16> dynamicsBlend{};
  std::array<float, 16> expressionBlendValue{};
  std::array<float, 16> dynamicsBlendValue{};
  int lastNoteChannel = -1;
};

enum ERebowControlTags
{
  kCtrlTagRebowUI = 0,
  kCtrlTagRebowTitle,
  kCtrlTagRebowGraph,
  kCtrlTagRebowResolution,
  kCtrlTagRebowBehaviour,
  kCtrlTagRebowBackground,
  kCtrlTagRebowExpressionCurveParameters,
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
  kCtrlTagRebowMenuNoteLength,
  kCtrlTagRebowExpressionMute,
  kCtrlTagRebowExpressionSolo,
  kCtrlTagRebowDynamicsMute,
  kCtrlTagRebowDynamicsSolo,
  kCtrlTagRebowExpressionCurveHeader,
  kCtrlTagRebowExpressionTab,
  kCtrlTagRebowBehaviourTab,
  kCtrlTagRebowVelocityScaleDropdown,
  kCtrlTagRebowVelocityScaleRatio
};

class RebowPlugin final : public iplug::Plugin
{
public:
  RebowPlugin(const iplug::InstanceInfo& info);

#if IPLUG_EDITOR
  void SetVelocityScaleMode(int mode) { mVelocityScaleMode = mode; }
  void SetVelocityScaleRatio(int ratio) { mVelocityScaleRatio = ratio; }
  int GetVelocityScaleMode() const { return mVelocityScaleMode; }
  int GetVelocityScaleRatio() const { return mVelocityScaleRatio; }
#endif

#if IPLUG_EDITOR
  bool OnHostRequestingSupportedViewConfiguration(int width, int height) override;
  void OnHostSelectedViewConfiguration(int width, int height) override;
#endif

#if IPLUG_DSP
  void ProcessBlock(iplug::sample** inputs, iplug::sample** outputs, int nFrames) override;
  void ProcessMidiMsg(const iplug::IMidiMsg& message) override;
  void ProcessSysEx(const iplug::ISysEx& message) override;
  void OnIdle() override;
  void OnReset() override;

private:
  int ReadInt(int parameter) const;
  RebowEngine::Parameters ReadParameters() const;

  int mVelocityScaleMode = 0;
  int mVelocityScaleRatio = 100;

  RebowEngine mEngine;
  std::vector<iplug::IMidiMsg> mPendingMidi;
  std::vector<RebowEngine::MidiEvent> mInputEvents;
  std::vector<RebowEngine::MidiEvent> mOutputEvents;
  iplug::ISender<1, 16, RebowDisplayData> mDisplaySender;
  int mSamplesSinceDisplayUpdate = 0;
#endif

#if IPLUG_EDITOR
private:
  RebowColours mColours;
#endif
};
