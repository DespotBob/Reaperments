#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "RebowColors.h"
#include "RebowPlugin.h"
#include "RebowUIControl.h"
#else
#include "IRebowColours.h"
#endif

#if IPLUG_EDITOR
/** The MIDI CC curve preview. Attached underneath RebowUIControl so dropdown menus and
 *  the behaviour page drawn by the main UI stay on top of it. It ignores the mouse;
 *  RebowUIControl handles all input in its area. */
class RebowGraphControl final : public iplug::igraphics::IControl
{
public:
  // Portion of the RebowUIControl design space (kDesignWidth x kDesignHeight) this
  // control covers, so its internal scaling matches the main UI's.
  static constexpr float kDesignTop = 144.0f;
  static constexpr float kDesignWidth = 840.0f;
  static constexpr float kDesignHeight = 226.0f;

  /** Bounds within the editor for the region of the design space this control covers. */
  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    const float scaleX = std::max(0.01f, editorBounds.W() / RebowUIControl::kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / RebowUIControl::kDesignHeight);
    return {editorBounds.L,
            editorBounds.T + kDesignTop * scaleY,
            editorBounds.L + kDesignWidth * scaleX,
            editorBounds.T + (kDesignTop + kDesignHeight) * scaleY};
  }

  RebowGraphControl(const iplug::igraphics::IRECT& bounds,
                    std::function<double()> noteLength,
                    std::function<int()> getVelocityScaleMode,
                    std::function<int()> getVelocityScaleRatio,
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
  , mNoteLength(std::move(noteLength))
  , mGetVelocityScaleMode(std::move(getVelocityScaleMode))
  , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    mScaleX = std::max(0.01f, mRECT.W() / kDesignWidth);
    mScaleY = std::max(0.01f, mRECT.H() / kDesignHeight);
    mFontScale = std::min(mScaleX, mScaleY);

    constexpr float x = 40;
    constexpr float y = 150;
    constexpr float width = 800;
    constexpr float height = 200;
    const auto bounds = S(x, y, width, height);
    graphics.FillRect(mColours.Panel(), bounds);

    Line(graphics, mColours.Grid(), x, y, x + width, y);
    Line(graphics, mColours.Grid(), x, y + height * 0.5f, x + width, y + height * 0.5f);
    Line(graphics, mColours.Grid(), x, y + height, x + width, y + height);
    DrawRange(graphics, kExpressionMin, kExpressionMax, mColours.Expression().WithOpacity(0.25f));
    DrawRange(graphics, kDynamicsMin, kDynamicsMax, mColours.Dynamics().WithOpacity(0.25f));

    const double length = mNoteLength();
    const int channel = mDisplayData.lastNoteChannel;
    const bool hasNote = channel >= 0 && channel < 16;
    const std::size_t channelIndex = hasNote ? static_cast<std::size_t>(channel) : 0;
    const double expressionVelocity = hasNote ? mDisplayData.expressionVelocity[channelIndex] : 0.0;
    const double dynamicsVelocity = hasNote ? mDisplayData.dynamicsVelocity[channelIndex] : 0.0;
    const bool expressionBlend = hasNote && mDisplayData.expressionBlend[channelIndex];
    const bool dynamicsBlend = hasNote && mDisplayData.dynamicsBlend[channelIndex];
    const double expressionBlendValue = hasNote ? mDisplayData.expressionBlendValue[channelIndex] : 0.0;
    const double dynamicsBlendValue = hasNote ? mDisplayData.dynamicsBlendValue[channelIndex] : 0.0;
    const RebowOutputParameters expression = GraphOutput(true);
    const RebowOutputParameters dynamics = GraphOutput(false);
    const double expressionAttack = expression.EffectiveAttack(expressionVelocity, length) / 1000.0;
    const double dynamicsAttack = dynamics.EffectiveAttack(dynamicsVelocity, length) / 1000.0;
    if (expressionAttack <= length)
      Line(graphics, mColours.Expression().WithOpacity(0.5f), x + width * static_cast<float>(expressionAttack / length),
           y, x + width * static_cast<float>(expressionAttack / length), y + height);
    if (dynamicsAttack <= length)
      Line(graphics, mColours.Dynamics().WithOpacity(0.5f), x + width * static_cast<float>(dynamicsAttack / length),
           y, x + width * static_cast<float>(dynamicsAttack / length), y + height);

    for (int segment = 0; segment < 256; ++segment)
    {
      const double t0 = length * segment / 256.0;
      const double t1 = length * (segment + 1) / 256.0;
      DrawEnvelopeSegment(graphics, mColours.Expression(), expression, expressionVelocity,
                          expressionBlend, expressionBlendValue, length, t0, t1);
      DrawEnvelopeSegment(graphics, mColours.Dynamics(), dynamics, dynamicsVelocity,
                          dynamicsBlend, dynamicsBlendValue, length, t0, t1);
    }

    for (int channel = 0; channel < 16; ++channel)
    {
      if (mDisplayData.expressionActive[static_cast<std::size_t>(channel)])
      {
        const float dotX = x + width * std::clamp(
          mDisplayData.expressionAge[static_cast<std::size_t>(channel)] / static_cast<float>(length), 0.0f, 1.0f);
        const float expressionY = y + height * (1.0f -
          std::clamp(mDisplayData.expression[static_cast<std::size_t>(channel)] / 127.0f, 0.0f, 1.0f));
        graphics.FillCircle(mColours.Text(), TX(dotX), TY(expressionY),
                            std::max(2.0f, 3.0f * mFontScale));
      }
      if (mDisplayData.dynamicsActive[static_cast<std::size_t>(channel)])
      {
        const float dotX = x + width * std::clamp(
          mDisplayData.dynamicsAge[static_cast<std::size_t>(channel)] / static_cast<float>(length), 0.0f, 1.0f);
        const float dynamicsY = y + height * (1.0f -
          std::clamp(mDisplayData.dynamics[static_cast<std::size_t>(channel)] / 127.0f, 0.0f, 1.0f));
        graphics.FillCircle(mColours.Text(), TX(dotX), TY(dynamicsY),
                            std::max(2.0f, 3.0f * mFontScale));
      }
    }

    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, mColours.Muted(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "127",
                      S(5, y - 5, 28, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, mColours.Muted(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "64",
                      S(14, y + height * 0.5f - 5, 19, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, mColours.Muted(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "0",
                      S(22, y + height - 10, 11, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, mColours.Muted(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near), "0.00 s",
                      S(x, y + height + 7, 100, 12));
    char endLabel[32];
    std::snprintf(endLabel, sizeof(endLabel), "%.2f s", length);
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, mColours.Muted(), "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), endLabel,
                      S(x + width - 100, y + height + 7, 100, 12));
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
  // Design-space coordinates match RebowUIControl's; this control's rect starts at
  // kDesignTop, so the y axis is shifted when mapping to pixels.
  iplug::igraphics::IRECT S(float x, float y, float width, float height) const
  {
    return {TX(x), TY(y), TX(x + width), TY(y + height)};
  }

  float TX(float x) const { return mRECT.L + x * mScaleX; }
  float TY(float y) const { return mRECT.T + (y - kDesignTop) * mScaleY; }

  void Line(iplug::igraphics::IGraphics& graphics, const iplug::igraphics::IColor& color,
            float x1, float y1, float x2, float y2, float thickness = 1.0f) const
  {
    graphics.DrawLine(color, TX(x1), TY(y1), TX(x2), TY(y2), nullptr,
                      std::max(1.0f, thickness * mFontScale));
  }

  int Raw(int parameter) const
  {
    return static_cast<int>(std::lround(GetParam(parameter)->FromNormalized(GetValue(parameter))));
  }

  RebowOutputParameters GraphOutput(bool expression) const
  {
    return RebowGraphOutput([this](int parameter) { return Raw(parameter); }, expression,
                            mGetVelocityScaleMode(), mGetVelocityScaleRatio());
  }

  void DrawRange(iplug::igraphics::IGraphics& graphics, int minimumParam, int maximumParam,
                 const iplug::igraphics::IColor& color)
  {
    const int minimum = std::min(Raw(minimumParam), Raw(maximumParam));
    const int maximum = std::max(Raw(minimumParam), Raw(maximumParam));
    for (int value : {minimum, maximum})
      Line(graphics, color, 40, 150 + 200 * (1 - value / 127.0f), 840,
           150 + 200 * (1 - value / 127.0f));
  }

  void DrawEnvelopeSegment(iplug::igraphics::IGraphics& graphics,
                           const iplug::igraphics::IColor& color, const RebowOutputParameters& output,
                           double velocity, bool blend, double blendValue,
                           double length, double t0, double t1)
  {
    const auto draw = [&](double from, double to) {
      const double value0 = output.EvaluateBlended(from, velocity, length, blend, blendValue);
      const double value1 = output.EvaluateBlended(to, velocity, length, blend, blendValue);
      Line(graphics, color, 40 + 800 * static_cast<float>(from / length),
           150 + 200 * (1 - static_cast<float>(value0 / 127.0)),
           40 + 800 * static_cast<float>(to / length),
           150 + 200 * (1 - static_cast<float>(value1 / 127.0)));
    };
    const double peak = output.EffectiveAttack(velocity, length) / 1000.0;
    if (t0 < peak && peak < t1)
    {
      draw(t0, peak);
      draw(peak, t1);
    }
    else
      draw(t0, t1);
  }

  std::function<double()> mNoteLength;
  std::function<int()> mGetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  RebowDisplayData mDisplayData;
};
#endif
