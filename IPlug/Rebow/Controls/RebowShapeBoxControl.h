#pragma once

#include <algorithm>
#include <cmath>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "ISender.h"
#include "../RebowColors.h"
#include "../RebowOutputParameters.h"
#include "../RebowPlugin.h"
#else
#include "../IRebowColours.h"
#include "../RebowOutputParameters.h"
#endif

#if IPLUG_EDITOR
namespace Rebow::Controls
{
/** Previews an envelope shape, including the velocity-adjusted attack when applicable. */
class RebowShapeBoxControl final : public iplug::igraphics::IControl
{
public:
  RebowShapeBoxControl(const iplug::igraphics::IRECT& bounds, int parameter,
                       float size, int mode,
                       std::function<int()> getVelocityScaleMode,
                       std::function<int()> getVelocityScaleRatio,
                       std::function<bool()> hovered,
                       const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds, {
      kExpressionCC, kExpressionMin, kExpressionMax, kDynamicsCC, kDynamicsMin, kDynamicsMax,
      kExpressionAttackMs, kExpressionDecayMs, kNoteLength, kDynamicsAttackMs, kDynamicsDecayMs,
      kExpressionRetrigger, kExpressionBlendTimeMs, kExpressionBlendShape,
      kDynamicsRetrigger, kDynamicsBlendTimeMs, kDynamicsBlendShape,
      kExpressionAttackShape, kExpressionDecayShape,
      kDynamicsAttackShape, kDynamicsDecayShape, kExpressionVelocityToAttackShape,
      kDynamicsVelocityToAttackShape, kExpressionVelocityToAttackTime,
      kDynamicsVelocityToAttackTime, kResolutionHz, kExpressionMute, kExpressionSolo,
      kDynamicsMute, kDynamicsSolo
    })
  , mParameter(parameter)
  , mSize(size)
  , mMode(mode)
  , mGetVelocityScaleMode(std::move(getVelocityScaleMode))
  , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
  , mHovered(std::move(hovered))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds,
                                           float x, float y, float size)
  {
    constexpr float kDesignWidth = 860.0f;
    constexpr float kDesignHeight = 410.0f;
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    return {editorBounds.L + x * scaleX,
            editorBounds.T + y * scaleY,
            editorBounds.L + (x + size) * scaleX,
            editorBounds.T + (y + size) * scaleY};
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const float scaleX = std::max(0.01f, mRECT.W() / mSize);
    const float scaleY = std::max(0.01f, mRECT.H() / mSize);
    const float fontScale = std::min(scaleX, scaleY);

    graphics.FillRect(mColours.Panel(), mRECT);
    graphics.DrawRect(mHovered() ? mColours.Text() : mColours.Border(), mRECT,
                      nullptr, std::max(1.0f, fontScale));

    const float gridY = mMode == 1 ? mRECT.T : mRECT.B;
    graphics.DrawLine(mColours.Grid(),
                      mRECT.L, gridY, mRECT.R,
                      mMode == 1 ? mRECT.B : mRECT.T,
                      nullptr, std::max(1.0f, fontScale));

    int appliedShape = 0;
    bool hasAppliedShape = false;
    const bool expressionAttack = mParameter == kExpressionAttackShape;
    const bool dynamicsAttack = mParameter == kDynamicsAttackShape;

    if (expressionAttack || dynamicsAttack)
    {
      const int channel = mDisplayData.lastNoteChannel;
      if (channel >= 0 && channel < 16)
      {
        const std::size_t index = static_cast<std::size_t>(channel);
        const double velocity = expressionAttack
          ? mDisplayData.expressionVelocity[index]
          : mDisplayData.dynamicsVelocity[index];
        const int baseShape = Raw(mParameter);
        const int velocityShape = Raw(expressionAttack
          ? kExpressionVelocityToAttackShape
          : kDynamicsVelocityToAttackShape);
        RebowOutputParameters spec = Output(expressionAttack);
        spec.attackShape = baseShape;
        spec.velocityToAttackShape = velocityShape;
        appliedShape = static_cast<int>(std::lround(spec.EffectiveAttackShape(velocity)));
        hasAppliedShape = appliedShape != baseShape;
      }
    }

    for (int point = 0; point < 24; ++point)
    {
      const double a = point / 24.0;
      const double b = (point + 1) / 24.0;
      const double yA = ShapeValue(a);
      const double yB = ShapeValue(b);
      const double drawA = mMode == 1 ? 1.0 - (1.0 - yA) : 1.0 - yA;
      const double drawB = mMode == 1 ? 1.0 - (1.0 - yB) : 1.0 - yB;

      if (hasAppliedShape)
      {
        const double power = std::pow(4.0, (appliedShape - 50.0) / 50.0);
        const double smoothA = a * a * (3.0 - 2.0 * a);
        const double smoothB = b * b * (3.0 - 2.0 * b);
        const double appliedA = 1.0 - std::pow(smoothA, power);
        const double appliedB = 1.0 - std::pow(smoothB, power);
        const float left = mRECT.L + mSize * scaleX * static_cast<float>(a);
        const float right = mRECT.L + mSize * scaleX * static_cast<float>(b);
        const float top = mRECT.T + mSize * scaleY * std::min(static_cast<float>(drawA),
                                                              static_cast<float>(appliedA));
        const float bottom = mRECT.T + mSize * scaleY * std::max(static_cast<float>(drawA),
                                                                 static_cast<float>(appliedA));
        const float bottomB = mRECT.T + mSize * scaleY * std::max(static_cast<float>(drawB),
                                                                   static_cast<float>(appliedB));
        if (std::abs(bottom - top) > 0.1f)
          graphics.FillRect(expressionAttack ? mColours.Expression().WithOpacity(0.55f)
                                             : mColours.Dynamics().WithOpacity(0.55f),
                            {left, top, right, std::max(bottom, bottomB)});
        graphics.DrawLine(expressionAttack ? mColours.Expression() : mColours.Dynamics(),
                          left, mRECT.T + mSize * scaleY * static_cast<float>(appliedA),
                          right, mRECT.T + mSize * scaleY * static_cast<float>(appliedB),
                          nullptr, std::max(1.0f, fontScale));
      }

      graphics.DrawLine(mColours.Text(),
                        mRECT.L + mSize * scaleX * static_cast<float>(a),
                        mRECT.T + mSize * scaleY * static_cast<float>(drawA),
                        mRECT.L + mSize * scaleX * static_cast<float>(b),
                        mRECT.T + mSize * scaleY * static_cast<float>(drawB),
                        nullptr, std::max(1.0f, fontScale));
    }
  }

  void OnMsgFromDelegate(int msgTag, int dataSize, const void* data) override
  {
    if (msgTag != iplug::ISender<1, 16, RebowDisplayData>::kUpdateMessage)
      return;

    iplug::IByteStream stream(data, dataSize);
    iplug::ISenderData<1, RebowDisplayData> packet;
    stream.Get(&packet, 0);
    mDisplayData = packet.vals[0];
    SetDirty(false);
  }

private:
  int Raw(int parameter) const
  {
    return static_cast<int>(std::lround(GetParam(parameter)->FromNormalized(GetValue(parameter))));
  }

  double ShapeValue(double unit) const
  {
    const int value = Raw(mParameter);
    const double power = std::pow(4.0, (value - 50.0) / 50.0);
    if (mParameter == kExpressionBlendShape || mParameter == kDynamicsBlendShape)
      return std::pow(unit, power);
    const double smooth = unit * unit * (3.0 - 2.0 * unit);
    return std::pow(smooth, power);
  }

  RebowOutputParameters Output(bool expression) const
  {
    const auto raw = [this](int parameter) { return Raw(parameter); };
    RebowOutputParameters output{
      raw(expression ? kExpressionCC : kDynamicsCC),
      raw(expression ? kExpressionMin : kDynamicsMin),
      raw(expression ? kExpressionMax : kDynamicsMax),
      raw(expression ? kExpressionAttackMs : kDynamicsAttackMs),
      raw(expression ? kExpressionDecayMs : kDynamicsDecayMs),
      raw(expression ? kExpressionAttackShape : kDynamicsAttackShape),
      raw(expression ? kExpressionDecayShape : kDynamicsDecayShape),
      raw(expression ? kExpressionVelocityToAttackShape : kDynamicsVelocityToAttackShape),
      raw(expression ? kExpressionVelocityToAttackTime : kDynamicsVelocityToAttackTime),
      raw(expression ? kExpressionRetrigger : kDynamicsRetrigger),
      raw(expression ? kExpressionBlendTimeMs : kDynamicsBlendTimeMs),
      raw(expression ? kExpressionBlendShape : kDynamicsBlendShape)
    };
    output.velocityScaleMode = mGetVelocityScaleMode();
    output.velocityScaleRatio = mGetVelocityScaleRatio();
    return output;
  }

  int mParameter;
  float mSize;
  int mMode;
  std::function<int()> mGetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  std::function<bool()> mHovered;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  RebowDisplayData mDisplayData;
};
}
#endif
