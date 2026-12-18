#pragma once

#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#endif
#include "MidiCC.h"
#if !defined(REBOW_CONTROL_TEST)
#include "RebowColors.h"
#include "RebowPlugin.h"
#endif
#include "RebowBehaviourControl.h"
#include "RebowExpressionCurveParametersControl.h"
#include "RebowVelocityBarControl.h"

#if IPLUG_EDITOR
/** Builds the output-curve spec for one of the two outputs. Shared by the graph preview
 *  control and the shape boxes; `raw` maps a parameter id to its current raw value. */
inline RebowOutputParameters RebowGraphOutput(const std::function<int(int)>& raw, bool expression,
                                              int velocityScaleMode, int velocityScaleRatio)
{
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
  output.velocityScaleMode = velocityScaleMode;
  output.velocityScaleRatio = velocityScaleRatio;
  return output;
}

class RebowUIControl final : public iplug::igraphics::IControl
{
public:
  RebowUIControl(const iplug::igraphics::IRECT& bounds,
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
  }

  void SetBehaviourControl(RebowBehaviourControl* behaviour)
  {
    mBehaviourControl = behaviour;
  }

  void SetExpressionCurveParametersControl(RebowExpressionCurveParametersControl* expressionParameters)
  {
    mExpressionCurveParametersControl = expressionParameters;
  }

  void OpenDropdown(int parameter, const iplug::igraphics::IRECT& anchor)
  {
    UpdateScale();
    const auto* param = GetParam(parameter);
    if (param == nullptr)
      return;

    mDropdownParam = parameter;
    RepositionDropdown(anchor);
  }

  void OnResize() override
  {
    UpdateScale();
    if (mDropdownParam != iplug::kNoParameter)
    {
      const auto menuBounds = DropdownBoundsFor(mRECT, mDropdownParam,
                                                 GetParam(mDropdownParam)->NDisplayTexts());
      mDropdownX = menuBounds.L;
      mDropdownY = menuBounds.T;
      mDropdownWidth = menuBounds.W();
      mDropdownRowHeight = 24.0f * mScaleY;
      SetDirty(false);
    }
    SetDirty(false);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();
    DrawDropdownMenu(graphics);

    if (mExpressionCurveParametersControl &&
        mExpressionCurveParametersControl->IsVisible())
    {
      DrawTooltip(graphics);
      return;
    }

    if (mBehaviourControl && mBehaviourControl->IsVisible())
    {
      DrawTooltip(graphics);
      return;
    }
    Header(graphics, 1, 156, 56, "CC");
    Header(graphics, 2, 218, 56, "Min");
    Header(graphics, 3, 280, 56, "Max");
    Header(graphics, 4, 338, 106, "");
    Header(graphics, 5, 450, 84, "-");

    Text(graphics, MidiCC::ShortName(Raw(kExpressionCC)).c_str(), 12, 62, 11, mColours.Expression(),
         iplug::igraphics::EAlign::Near, true);
    // Drawn by RebowVelocityBarControl.
    // Drawn by RebowVelocityBarControl.
    // Drawn by RebowShapeBoxControl.
    // Drawn by RebowShapeBoxControl.
    Text(graphics, MidiCC::ShortName(Raw(kDynamicsCC)).c_str(), 12, 92, 11, mColours.Dynamics(),
         iplug::igraphics::EAlign::Near, true);
    // Drawn by RebowVelocityBarControl.
    // Drawn by RebowVelocityBarControl.
    Text(graphics, "Drag a value left/right to change it. Double-click a value", 12, 114, 9,
         mColours.Muted(), iplug::igraphics::EAlign::Near);
    Text(graphics, "to reset it, or a column header to reset the column.", 12, 126, 9,
         mColours.Muted(), iplug::igraphics::EAlign::Near);

    // Drawn by RebowMenuBoxControl.


    Text(graphics, "Blend", 784, 46, 11, mColours.Muted(), iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Shape", 829, 46, 11, mColours.Muted(), iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Take-Over", 690, 46, 11, mColours.Muted(), iplug::igraphics::EAlign::Center, true);

    DrawTooltip(graphics);
  }

  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override
  {
    if (!mod.L)
      return;

    UpdateScale();
    mLastX = x;
    mLastY = y;


    if (mBehaviourControl && mBehaviourControl->IsVisible())
    {
      if (mBehaviourControl->HandleMouseDown(x, y))
      {
        SetDirty(false);
        return;
      }
    }

    if (Hit(TooltipRect(), x, y))
    {
      mTooltipMode = (mTooltipMode + 1) % 3;
      SetDirty(false);
      return;
    }

    if (mDropdownParam != iplug::kNoParameter)
    {
      const auto* param = GetParam(mDropdownParam);
      if (param != nullptr)
      {
        for (int item = 0; item < param->NDisplayTexts(); ++item)
        {
          if (Hit(DropdownItemRect(item), x, y))
          {
            GetDelegate()->BeginInformHostOfParamChangeFromUI(mDropdownParam);
            SetRaw(mDropdownParam, item);
            GetDelegate()->EndInformHostOfParamChangeFromUI(mDropdownParam);
            mDropdownParam = iplug::kNoParameter;
            SetDirty(false);
            return;
          }
        }
      }
      mDropdownParam = iplug::kNoParameter;
      SetDirty(false);
      return;
    }

    if (Hit(S(646, 56, 120, 22), x, y))
    {
      OpenDropdown(kExpressionRetrigger, S(646, 56, 120, 22));
      return;
    }

    if (Hit(S(646, 86, 120, 22), x, y))
    {
      OpenDropdown(kDynamicsRetrigger, S(646, 86, 120, 22));
      return;
    }

    mDragParam = iplug::kNoParameter;

    if (mod.L)
    {
      for (int parameter : {kExpressionMute, kExpressionSolo, kDynamicsMute, kDynamicsSolo})
      {
        if (Hit(ParameterRect(parameter), x, y))
        {
          GetDelegate()->BeginInformHostOfParamChangeFromUI(parameter);
          SetRaw(parameter, Raw(parameter) == 0 ? 1 : 0);
          GetDelegate()->EndInformHostOfParamChangeFromUI(parameter);
          return;
        }
      }

      if (StartValueDrag(x, y))
        return;

      if (StartShapeDrag(x, y))
        return;

      if (StartVelocityDrag(x, y))
        return;

      if (Hit(S(130, 376, 200, 22), x, y))
      {
        StartDrag(kResolutionHz, DragMode::Horizontal, x, y, 1, 20);
        return;
      }

    }
  }

  void OnMouseDrag(float x, float y, float, float, const iplug::igraphics::IMouseMod&) override
  {
    if (mBehaviourControl && mBehaviourControl->IsVisible())
    {
      if (mBehaviourControl->HandleMouseDrag(x, y))
      {
        SetDirty(false);
      }
      return;
    }
    if (mDragParam == iplug::kNoParameter)
      return;

    int value = mDragStartValue;
    if (mDragMode == DragMode::Value)
    {
      const bool isTime = IsTime(mDragParam);
      const int range = isTime ? MaximumTime(mDragParam) : 127;
      const double factor = isTime ? range / 1000.0 : 0.5;
      value += static_cast<int>(std::lround((x - mDragStartX) / mScaleX * factor));
      value = std::clamp(value, isTime ? 1 : 0, range);
    }
    else if (mDragMode == DragMode::Vertical)
    {
      value += static_cast<int>(std::lround((mDragStartY - y) * 100.0 / (mDragDesignSpan * mScaleY)));
      value = std::clamp(value, 0, 100);
    }
    else if (mDragMode == DragMode::Shape)
    {
      const int direction = mDecayShape ? -1 : 1;
      value += static_cast<int>(std::lround(direction * (y - mDragStartY) * 100.0 / (mDragDesignSpan * mScaleY)));
      value = std::clamp(value, 0, 100);
    }
    else
    {
      value += static_cast<int>(std::lround((x - mDragStartX) * (mDragMaximum - mDragMinimum) /
                                            (mDragDesignSpan * mScaleX)));
      value = std::clamp(value, mDragMinimum, mDragMaximum);
    }

    SetRaw(mDragParam, value);
  }

  void OnMouseUp(float, float, const iplug::igraphics::IMouseMod&) override
  {
    if (mBehaviourControl)
      mBehaviourControl->HandleMouseUp();
    EndDrag();
  }

  void OnMouseDblClick(float x, float y, const iplug::igraphics::IMouseMod&) override
  {
    EndDrag();
    for (const auto& entry : kHeaderParameters)
    {
      if (Hit(S(entry.x, 38, entry.width, 16), x, y))
      {
        ResetHeader(entry.column);
        SetDirty(false);
        return;
      }
    }

    for (int parameter = 0; parameter < kNumRebowParams; ++parameter)
    {
      if (Hit(ParameterRect(parameter), x, y))
      {
        SetRaw(parameter, DefaultValue(parameter));
        return;
      }
    }
  }

  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod&) override
  {
    IControl::OnMouseOver(x, y, iplug::igraphics::IMouseMod());
    if (mBehaviourControl)
      mBehaviourControl->SetMousePosition(x, y);
    if (std::abs(x - mLastX) > 1.0f || std::abs(y - mLastY) > 1.0f)
    {
      mLastX = x;
      mLastY = y;
      SetDirty(false);
    }
  }

  void OnMouseOut() override
  {
    mLastX = -1.0f;
    mLastY = -1.0f;
    if (mBehaviourControl)
      mBehaviourControl->SetMousePosition(-1.0f, -1.0f);
    IControl::OnMouseOut();
    SetDirty(false);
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

public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  bool IsParameterHovered(int parameter) const { return HoverOrDrag(parameter); }

  /** True when the mouse is over the resolution slider or dragging it. RebowResolutionControl
   *  draws itself underneath this control and uses this for its hover highlight. */
  bool IsResolutionSliderHovered() const { return HoverOrDrag(kResolutionHz); }

  bool IsDropdownOpen() const { return mDropdownParam != iplug::kNoParameter; }

  static iplug::igraphics::IRECT DropdownBoundsFor(
    const iplug::igraphics::IRECT& editorBounds,
    int parameter,
    int itemCount)
  {
    const float scaleX = std::max(0.01f, editorBounds.W() / kDesignWidth);
    const float scaleY = std::max(0.01f, editorBounds.H() / kDesignHeight);
    const float x = parameter == kNoteLength ? 720.0f : 646.0f;
    const float y = parameter == kNoteLength ? 376.0f
      : parameter == kExpressionRetrigger ? 56.0f
      : 86.0f;
    const float left = editorBounds.L + x * scaleX;
    const float width = 120.0f * scaleX;
    const float rowHeight = 24.0f * scaleY;

    if (parameter == kNoteLength)
    {
      const float top = editorBounds.T + y * scaleY - rowHeight * itemCount;
      return {left, top, left + width, top + rowHeight * itemCount};
    }

    const float top = editorBounds.T + (y + 22.0f) * scaleY;
    return {left, top, left + width, top + rowHeight * itemCount};
  }

  enum class DragMode { Value, Shape, Vertical, Horizontal };
  enum class TooltipMode { Description, ParameterName, Disabled };
  struct HeaderEntry { int column; float x; float width; };

  void RepositionDropdown(const iplug::igraphics::IRECT& anchor)
  {
    const auto* param = GetParam(mDropdownParam);
    if (param == nullptr)
      return;

    const int count = param->NDisplayTexts();
    const float rowHeight = 24.0f * mScaleY;
    const float menuHeight = rowHeight * count;
    const float menuY = mDropdownParam == kNoteLength
      ? anchor.T - menuHeight
      : anchor.B;

    mDropdownX = anchor.L;
    mDropdownY = std::max(mRECT.T, menuY);
    mDropdownWidth = anchor.W();
    mDropdownRowHeight = rowHeight;
    SetDirty(false);
  }

  static constexpr std::array<HeaderEntry, 5> kHeaderParameters{{
    {1, 156, 56}, {2, 218, 56}, {3, 280, 56}, {4, 338, 106}, {5, 450, 84}
  }};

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
            mOffsetX + (x + width) * mScaleX, mOffsetY + (y + height) * mScaleY};
  }

  static bool Hit(const iplug::igraphics::IRECT& rect, float x, float y)
  {
    return x >= rect.L && x < rect.R && y >= rect.T && y < rect.B;
  }

  iplug::igraphics::IRECT DropdownItemRect(int item) const
  {
    return {mDropdownX,
            mDropdownY + item * mDropdownRowHeight,
            mDropdownX + mDropdownWidth,
            mDropdownY + (item + 1) * mDropdownRowHeight};
  }

  void DrawDropdownMenu(iplug::igraphics::IGraphics& graphics)
  {
    if (mDropdownParam == iplug::kNoParameter)
      return;

    const auto* param = GetParam(mDropdownParam);
    if (param == nullptr)
      return;

    const auto menuBounds = iplug::igraphics::IRECT{
      mDropdownX, mDropdownY,
      mDropdownX + mDropdownWidth,
      mDropdownY + mDropdownRowHeight * param->NDisplayTexts()};
    graphics.FillRect(mColours.Panel(), menuBounds);
    graphics.DrawRect(mColours.Border(), menuBounds);

    const int selected = Raw(mDropdownParam);
    for (int item = 0; item < param->NDisplayTexts(); ++item)
    {
      const auto row = DropdownItemRect(item).GetPadded(-1.0f);
      if (item == selected || Hit(DropdownItemRect(item), mLastX, mLastY))
        graphics.FillRect(mColours.Grid(), row);
      graphics.DrawText(iplug::igraphics::IText(
                          11 * mFontScale, mColours.Text(), "Roboto-Regular",
                          iplug::igraphics::EAlign::Near),
                        param->GetDisplayText(item),
                        row.GetPadded(-6.0f));
    }
  }

  void Text(iplug::igraphics::IGraphics& graphics, const char* string, float x, float y, float size,
            const iplug::igraphics::IColor& color, iplug::igraphics::EAlign align,
            bool bold = false) const
  {
    const float lineHeight = (size + 4.0f);
    const auto text = iplug::igraphics::IText(size * mFontScale, color, "Roboto-Regular", align,
                                               iplug::igraphics::EVAlign::Middle)
      .WithFont("Roboto-Regular");
    graphics.DrawText(text, string, S(x, y - lineHeight * 0.5f,
                                      align == iplug::igraphics::EAlign::Center ? 1 : 800 - x,
                                      lineHeight));
  }

  void Line(iplug::igraphics::IGraphics& graphics, const iplug::igraphics::IColor& color,
            float x1, float y1, float x2, float y2, float thickness = 1.0f) const
  {
    graphics.DrawLine(color, mOffsetX + x1 * mScaleX, mOffsetY + y1 * mScaleY,
                      mOffsetX + x2 * mScaleX, mOffsetY + y2 * mScaleY, nullptr,
                      std::max(1.0f, thickness * mFontScale));
  }

  int Raw(int parameter) const
  {
    return static_cast<int>(std::lround(GetParam(parameter)->FromNormalized(GetValue(parameter))));
  }

  void SetRaw(int parameter, int value)
  {
    const auto* param = GetParam(parameter);
    SetValueFromUserInput(param->ToNormalized(static_cast<double>(value)), parameter);
  }

  static bool IsTime(int parameter)
  {
    return parameter == kExpressionAttackMs || parameter == kExpressionDecayMs ||
      parameter == kDynamicsAttackMs || parameter == kDynamicsDecayMs ||
      parameter == kExpressionBlendTimeMs || parameter == kDynamicsBlendTimeMs;
  }

  int MaximumTime(int parameter) const
  {
    return parameter == kExpressionBlendTimeMs || parameter == kDynamicsBlendTimeMs
      ? 5000 : std::max(1, static_cast<int>(mNoteLength() * 1000.0));
  }

  static int DefaultValue(int parameter)
  {
    static constexpr std::array<int, kNumRebowParams> defaults{{
      11, 20, 120, 1, 20, 110, 350, 750, 8, 350, 750,
      0, 300, 50, 0, 300, 50,
      50, 50, 50, 50, 50, 50, 0, 0, 10, 0, 0, 0, 0
    }};
    return defaults[static_cast<std::size_t>(parameter)];
  }


  void Header(iplug::igraphics::IGraphics& graphics, int column, float x, float width, const char* label)
  {
    const auto rect = S(x, 38, width, 16);
    const auto color = Hit(rect, mLastX, mLastY) ? mColours.Text() : mColours.MutedDark();
    if (*label == '\0' || label[0] == '-')
    {
      const float center = x + width * 0.5f;
      const float half = 18.0f;
      const float top = 41.0f;
      const float bottom = 49.0f;
      const float peakX = *label == '\0' ? center + half : center - half;
      graphics.FillTriangle(color, mOffsetX + (center - half) * mScaleX, mOffsetY + bottom * mScaleY,
                            mOffsetX + (center + half) * mScaleX, mOffsetY + bottom * mScaleY,
                            mOffsetX + peakX * mScaleX, mOffsetY + top * mScaleY);
    }
    else
    {
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, color, "Roboto-Regular"), label, rect);
    }
  }

  std::string HoverDescription() const
  {
    if (mBehaviourControl && mBehaviourControl->IsVisible())
    {
      if (Hit(S(250, 150, 180, 30), mLastX, mLastY))
        return "Choose Factor, Log, or Exp velocity scaling.";
      if (Hit(S(450, 150, 300, 30), mLastX, mLastY))
        return "Set the amount of velocity scaling applied.";
    }

    for (int parameter = 0; parameter < kNumRebowParams; ++parameter)
    {
      if (!Hit(ParameterRect(parameter), mLastX, mLastY))
        continue;

      switch (parameter)
      {
        case kExpressionCC:
        case kDynamicsCC:
          return MidiCC::Description(Raw(parameter));
        case kExpressionMin:
        case kDynamicsMin:
          return "Set the curve's minimum CC value.";
        case kExpressionMax:
        case kDynamicsMax:
          return "Set the curve's peak CC value.";
        case kExpressionAttackMs:
        case kDynamicsAttackMs:
          return "Set the time to reach the curve peak.";
        case kExpressionDecayMs:
        case kDynamicsDecayMs:
          return "Set how long the curve falls to minimum.";
        case kExpressionAttackShape:
        case kDynamicsAttackShape:
          return "Shape the rise from minimum to peak.";
        case kExpressionDecayShape:
        case kDynamicsDecayShape:
          return "Shape the fall from peak to minimum.";
        case kExpressionVelocityToAttackShape:
        case kDynamicsVelocityToAttackShape:
          return "Set how note velocity changes attack shape.";
        case kExpressionVelocityToAttackTime:
        case kDynamicsVelocityToAttackTime:
          return "Set how note velocity shortens attack time.";
        case kExpressionRetrigger:
        case kDynamicsRetrigger:
          return "Choose how new notes retrigger this curve.";
        case kExpressionBlendTimeMs:
        case kDynamicsBlendTimeMs:
          return "Set the soft-retrigger blend duration.";
        case kExpressionBlendShape:
        case kDynamicsBlendShape:
          return "Shape the soft-retrigger transition.";
        case kNoteLength:
          return "Set the curve duration from tempo and meter.";
        case kResolutionHz:
          return "Set how often generated MIDI CCs are sent.";
        case kExpressionMute:
        case kDynamicsMute:
          return "Mute this output; mute overrides solo.";
        case kExpressionSolo:
        case kDynamicsSolo:
          return "Solo this output; multiple outputs can be soloed.";
      }
    }

    for (const auto& entry : kHeaderParameters)
    {
      if (Hit(S(entry.x, 38, entry.width, 16), mLastX, mLastY))
        return "Double-click to reset these parameters.";
    }

    if (Hit(S(40, 150, 800, 200), mLastX, mLastY))
      return "Preview of the generated MIDI CC curves.";
    return "Hover over a control to see what it does.";
  }

  int HoveredParameter() const
  {
    if (mBehaviourControl && mBehaviourControl->IsVisible())
    {
      if (Hit(S(250, 150, 180, 30), mLastX, mLastY))
        return -2;
      if (Hit(S(450, 150, 300, 30), mLastX, mLastY))
        return -3;
    }

    for (int parameter = 0; parameter < kNumRebowParams; ++parameter)
    {
      if (Hit(ParameterRect(parameter), mLastX, mLastY))
        return parameter;
    }
    return iplug::kNoParameter;
  }

  iplug::igraphics::IRECT TooltipRect() const
  {
    return S(350, kDesignHeight - 34.0f, 350, 22);
  }

  void DrawTooltip(iplug::igraphics::IGraphics& graphics)
  {
    const auto rect = TooltipRect();
    std::string text;
    iplug::igraphics::IColor color = mColours.MutedDark();

    if (mTooltipMode == 0)
    {
      text = HoverDescription();
      color = mColours.Text();
    }
    else if (mTooltipMode == 1)
    {
      const int parameter = HoveredParameter();
      if (parameter == -2)
        text = "Velocity Scaling";
      else if (parameter == -3)
        text = "Velocity Scale Ratio";
      else if (parameter != iplug::kNoParameter)
      {
        const auto* param = GetParam(parameter);
        text = param ? param->GetName() : "";
      }
      else
        text = "Parameter name";
      color = mColours.Text();
    }
    else
    {
      text = "Tooltips disabled";
    }

    graphics.DrawText(iplug::igraphics::IText(9 * mFontScale, color, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near),
                      text.c_str(), rect);
  }


  bool HoverOrDrag(int parameter) const
  {
    return parameter == mDragParam || Hit(ParameterRect(parameter), mLastX, mLastY);
  }

  iplug::igraphics::IRECT ParameterRect(int parameter) const
  {
    switch (parameter)
    {
      case kExpressionCC: return S(156, 56, 56, 22);
      case kExpressionMin: return S(218, 56, 56, 22);
      case kExpressionMax: return S(280, 56, 56, 22);
      case kDynamicsCC: return S(156, 86, 56, 22);
      case kDynamicsMin: return S(218, 86, 56, 22);
      case kDynamicsMax: return S(280, 86, 56, 22);
      case kExpressionAttackMs: return S(350, 56, 56, 22);
      case kExpressionDecayMs: return S(450, 56, 56, 22);
      case kDynamicsAttackMs: return S(350, 86, 56, 22);
      case kDynamicsDecayMs: return S(450, 86, 56, 22);
      case kExpressionBlendTimeMs: return S(772, 56, 56, 22);
      case kExpressionBlendShape: return S(834, 56, 22, 22);
      case kDynamicsBlendTimeMs: return S(772, 86, 56, 22);
      case kDynamicsBlendShape: return S(834, 86, 22, 22);
      case kExpressionAttackShape: return S(422, 56, 22, 22);
      case kExpressionDecayShape: return S(512, 56, 22, 22);
      case kDynamicsAttackShape: return S(422, 86, 22, 22);
      case kDynamicsDecayShape: return S(512, 86, 22, 22);
      case kExpressionVelocityToAttackShape: return S(410, 56, 10, 22);
      case kDynamicsVelocityToAttackShape: return S(410, 86, 10, 22);
      case kExpressionVelocityToAttackTime: return S(338, 56, 10, 22);
      case kDynamicsVelocityToAttackTime: return S(338, 86, 10, 22);
      case kResolutionHz: return S(130, 376, 200, 22);
      case kNoteLength: return S(720, 376, 120, 22);
      case kExpressionRetrigger: return S(646, 56, 120, 22);
      case kDynamicsRetrigger: return S(646, 86, 120, 22);
      case kExpressionMute: return S(100, 56, 22, 22);
      case kExpressionSolo: return S(128, 56, 22, 22);
      case kDynamicsMute: return S(100, 86, 22, 22);
      case kDynamicsSolo: return S(128, 86, 22, 22);
      default: return {0, 0, 0, 0};
    }
  }

  bool StartValueDrag(float x, float y)
  {
    static constexpr std::array<int, 12> parameters{{
      kExpressionCC, kExpressionMin, kExpressionMax, kDynamicsCC, kDynamicsMin, kDynamicsMax,
      kExpressionAttackMs, kExpressionDecayMs, kDynamicsAttackMs, kDynamicsDecayMs,
      kExpressionBlendTimeMs, kDynamicsBlendTimeMs
    }};
    for (int parameter : parameters)
    {
      if (Hit(ParameterRect(parameter), x, y))
      {
        StartDrag(parameter, DragMode::Value, x, y, 0, 0);
        return true;
      }
    }
    return false;
  }

  bool StartShapeDrag(float x, float y)
  {
    static constexpr std::array<int, 6> parameters{{
      kExpressionBlendShape, kDynamicsBlendShape,
      kExpressionAttackShape, kExpressionDecayShape,
      kDynamicsAttackShape, kDynamicsDecayShape
    }};
    for (int parameter : parameters)
    {
      if (Hit(ParameterRect(parameter), x, y))
      {
        mDecayShape = parameter == kExpressionDecayShape || parameter == kDynamicsDecayShape;
        StartDrag(parameter, DragMode::Shape, x, y, 0, 0, 22);
        return true;
      }
    }
    return false;
  }

  bool StartVelocityDrag(float x, float y)
  {
    static constexpr std::array<int, 4> parameters{{
      kExpressionVelocityToAttackShape, kDynamicsVelocityToAttackShape,
      kExpressionVelocityToAttackTime, kDynamicsVelocityToAttackTime
    }};
    for (int parameter : parameters)
    {
      if (Hit(ParameterRect(parameter), x, y))
      {
        StartDrag(parameter, DragMode::Vertical, x, y, 0, 0, 22);
        return true;
      }
    }
    return false;
  }

  void StartDrag(int parameter, DragMode mode, float x, float y, int minimum, int maximum,
                 float designSpan = 200)
  {
    mDragParam = parameter;
    mDragMode = mode;
    mDragStartValue = Raw(parameter);
    mDragStartX = x;
    mDragStartY = y;
    mDragMinimum = minimum;
    mDragMaximum = maximum;
    mDragDesignSpan = designSpan;
    GetDelegate()->BeginInformHostOfParamChangeFromUI(parameter);
    SetDirty(false);
  }

  void EndDrag()
  {
    if (mDragParam != iplug::kNoParameter)
      GetDelegate()->EndInformHostOfParamChangeFromUI(mDragParam);
    mDragParam = iplug::kNoParameter;
  }

  void ResetHeader(int column)
  {
    const auto reset = [this](int parameter) {
      SetRaw(parameter, DefaultValue(parameter));
    };
    if (column <= 3)
    {
      reset(column == 1 ? kExpressionCC : column == 2 ? kExpressionMin : kExpressionMax);
      reset(column == 1 ? kDynamicsCC : column == 2 ? kDynamicsMin : kDynamicsMax);
    }
    else if (column == 4)
    {
      for (int parameter : {kExpressionAttackMs, kDynamicsAttackMs,
                            kExpressionAttackShape, kDynamicsAttackShape,
                            kExpressionVelocityToAttackShape, kDynamicsVelocityToAttackShape,
                            kExpressionVelocityToAttackTime, kDynamicsVelocityToAttackTime})
        reset(parameter);
    }
    else
    {
      for (int parameter : {kExpressionDecayMs, kDynamicsDecayMs,
                            kExpressionDecayShape, kDynamicsDecayShape})
        reset(parameter);
    }
  }

  std::function<double()> mNoteLength;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
  float mDragStartX = 0.0f;
  float mDragStartY = 0.0f;
  float mDragDesignSpan = 1.0f;
  int mDragParam = iplug::kNoParameter;
  int mDragStartValue = 0;
  int mDragMinimum = 0;
  int mDragMaximum = 0;
  int mDropdownParam = iplug::kNoParameter;
  float mDropdownX = 0.0f;
  float mDropdownY = 0.0f;
  float mDropdownWidth = 0.0f;
  float mDropdownRowHeight = 0.0f;
  bool mDecayShape = false;
  DragMode mDragMode = DragMode::Value;
  int mTooltipMode = 0;
  std::function<int()> mGetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  RebowBehaviourControl* mBehaviourControl = nullptr;
  RebowExpressionCurveParametersControl* mExpressionCurveParametersControl = nullptr;
  const IRebowColours<iplug::igraphics::IColor>& mColours;
  RebowDisplayData mDisplayData;
};

/** The window title, drawn as its own control on top of RebowUIControl so it is not
 *  part of the parameter UI. It occupies the same bounds as the editor and ignores the
 *  mouse, leaving all input to the control underneath. */
class RebowTitleControl final : public iplug::igraphics::IControl
{
public:
  RebowTitleControl(const iplug::igraphics::IRECT& bounds,
                    const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds)
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    const float scaleX = std::max(0.01f, mRECT.W() / RebowUIControl::kDesignWidth);
    const float scaleY = std::max(0.01f, mRECT.H() / RebowUIControl::kDesignHeight);
    const float fontScale = std::min(scaleX, scaleY);

    constexpr float kFontSize = 16.0f;
    const float lineHeight = (kFontSize + 4.0f) * fontScale;
    const float top = mRECT.T + 10.0f * scaleY - lineHeight * 0.5f;

    graphics.DrawText(iplug::igraphics::IText(kFontSize * fontScale, mColours.Text(), "Roboto-Regular",
                                              iplug::igraphics::EAlign::Near,
                                              iplug::igraphics::EVAlign::Middle)
                        .WithFont("Roboto-Regular"),
                      "RE-BOW SHAPE",
                      {mRECT.L + 12.0f * scaleX, top, mRECT.R, top + lineHeight});
  }

private:
  const IRebowColours<iplug::igraphics::IColor>& mColours;
};
#endif
