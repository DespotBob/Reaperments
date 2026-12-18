#pragma once

#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>

#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "MidiCC.h"
#include "RebowColors.h"
#include "RebowPlugin.h"

#if IPLUG_EDITOR
class RebowUIControl final : public iplug::igraphics::IControl
{
public:
  RebowUIControl(const iplug::igraphics::IRECT& bounds,
                 std::function<double()> noteLength,
                 std::function<int()> getVelocityScaleMode,
                 std::function<void(int)> setVelocityScaleMode,
                 std::function<int()> getVelocityScaleRatio,
                 std::function<void(int)> setVelocityScaleRatio)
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
   , mSetVelocityScaleMode(std::move(setVelocityScaleMode))
   , mGetVelocityScaleRatio(std::move(getVelocityScaleRatio))
   , mSetVelocityScaleRatio(std::move(setVelocityScaleRatio))
  {
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();
    graphics.FillRect(Colours::Background, mRECT);

    Text(graphics, "RE-BOW SHAPE", 12, 10, 16, Colours::Text, iplug::igraphics::EAlign::Near, true);
    BehaviourButton(graphics);
    if (mBehaviourPage)
    {
      DrawBehaviourPage(graphics);
      DrawTooltip(graphics);
      DrawDropdownMenu(graphics);
      return;
    }
    Header(graphics, 1, 156, 56, "CC");
    Header(graphics, 2, 218, 56, "Min");
    Header(graphics, 3, 280, 56, "Max");
    Header(graphics, 4, 338, 106, "");
    Header(graphics, 5, 450, 84, "-");

    ToggleButton(graphics, kExpressionMute, "M", Colours::Expression);
    ToggleButton(graphics, kExpressionSolo, "S", Colours::Expression);
    Text(graphics, MidiCC::ShortName(Raw(kExpressionCC)).c_str(), 12, 62, 11, Colours::Expression,
         iplug::igraphics::EAlign::Near, true);
    ValueBox(graphics, kExpressionCC, 156, 56, Colours::Expression);
    ValueBox(graphics, kExpressionMin, 218, 56, Colours::Expression);
    ValueBox(graphics, kExpressionMax, 280, 56, Colours::Expression);
    VelocityBar(graphics, kExpressionVelocityToAttackTime, 338, 56, 22, 0, Colours::Expression);
    ValueBox(graphics, kExpressionAttackMs, 350, 56, Colours::Expression);
    VelocityBar(graphics, kExpressionVelocityToAttackShape, 410, 56, 22, 50, Colours::Expression);
    ShapeBox(graphics, kExpressionAttackShape, 422, 56, 22, 0);
    ValueBox(graphics, kExpressionDecayMs, 450, 56, Colours::Expression);
    ShapeBox(graphics, kExpressionDecayShape, 512, 56, 22, 1);
    ToggleButton(graphics, kDynamicsMute, "M", Colours::Dynamics);
    ToggleButton(graphics, kDynamicsSolo, "S", Colours::Dynamics);
    Text(graphics, MidiCC::ShortName(Raw(kDynamicsCC)).c_str(), 12, 92, 11, Colours::Dynamics,
         iplug::igraphics::EAlign::Near, true);
    ValueBox(graphics, kDynamicsCC, 156, 86, Colours::Dynamics);
    ValueBox(graphics, kDynamicsMin, 218, 86, Colours::Dynamics);
    ValueBox(graphics, kDynamicsMax, 280, 86, Colours::Dynamics);
    VelocityBar(graphics, kDynamicsVelocityToAttackTime, 338, 86, 22, 0, Colours::Dynamics);
    ValueBox(graphics, kDynamicsAttackMs, 350, 86, Colours::Dynamics);
    VelocityBar(graphics, kDynamicsVelocityToAttackShape, 410, 86, 22, 50, Colours::Dynamics);
    ShapeBox(graphics, kDynamicsAttackShape, 422, 86, 22, 0);
    ValueBox(graphics, kDynamicsDecayMs, 450, 86, Colours::Dynamics);
    ShapeBox(graphics, kDynamicsDecayShape, 512, 86, 22, 1);
    Text(graphics, "Drag a value left/right to change it. Double-click a value", 12, 114, 9,
         Colours::Muted, iplug::igraphics::EAlign::Near);
    Text(graphics, "to reset it, or a column header to reset the column.", 12, 126, 9,
         Colours::Muted, iplug::igraphics::EAlign::Near);

    MenuBox(graphics, kExpressionRetrigger, 646, 56, 120, 22, "", false);
    ValueBox(graphics, kExpressionBlendTimeMs, 772, 56, Colours::Text);
    ShapeBox(graphics, kExpressionBlendShape, 834, 56, 22, 2);

    MenuBox(graphics, kDynamicsRetrigger, 646, 86, 120, 22, "", false);
    ValueBox(graphics, kDynamicsBlendTimeMs, 772, 86, Colours::Text);
    ShapeBox(graphics, kDynamicsBlendShape, 834, 86, 22, 2);

    Text(graphics, "Blend", 784, 46, 11, Colours::Muted, iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Shape", 829, 46, 11, Colours::Muted, iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Take-Over", 690, 46, 11, Colours::Muted, iplug::igraphics::EAlign::Center, true);

    Graph(graphics);
    HorizontalSlider(graphics, kResolutionHz, 130, 376, 200, 22, 1, 20, "RESOLUTION", "Hz");
    DrawTooltip(graphics);
    MenuBox(graphics, kNoteLength, 720, 376, 120, 22, "NOTE LENGTH", true);
    DrawDropdownMenu(graphics);
  }

  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override
  {
    if (!mod.L)
      return;

    UpdateScale();
    mLastX = x;
    mLastY = y;

    if (Hit(S(760, 8, 88, 24), x, y))
    {
      mBehaviourPage = !mBehaviourPage;
      mDropdownParam = iplug::kNoParameter;
      SetDirty(false);
      return;
    }

    if (mBehaviourPage)
    {
      if (Hit(S(250, 150, 180, 30), x, y))
      {
        mBehaviourDropdownOpen = !mBehaviourDropdownOpen;
        SetDirty(false);
        return;
      }
      if (mBehaviourDropdownOpen)
      {
        for (int item = 0; item < 3; ++item)
        {
          if (Hit(S(250, 180 + item * 30, 180, 30), x, y))
          {
            mSetVelocityScaleMode(item);
            mBehaviourDropdownOpen = false;
            SetDirty(false);
            return;
          }
        }
        mBehaviourDropdownOpen = false;
      }
      if (Hit(S(450, 150, 300, 30), x, y))
      {
        const int ratio = std::clamp(
          static_cast<int>(std::lround((x - mOffsetX - 450 * mScaleX) * 400 /
                                       (300 * mScaleX))),
          0, 400);
        mSetVelocityScaleRatio(ratio);
        mBehaviourRatioDragging = true;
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
      const int count = param->NDisplayTexts();
      for (int item = 0; item < count; ++item)
      {
        if (Hit(DropdownItemRect(item), x, y))
        {
          SetRaw(mDropdownParam, item);
          mDropdownParam = iplug::kNoParameter;
          SetDirty(false);
          return;
        }
      }

      mDropdownParam = iplug::kNoParameter;
      SetDirty(false);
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

      if (Hit(S(646, 56, 120, 22), x, y))
      {
        OpenDropdown(kExpressionRetrigger, 646, 56, 120, 22);
        return;
      }

      if (Hit(S(646, 86, 120, 22), x, y))
      {
        OpenDropdown(kDynamicsRetrigger, 646, 86, 120, 22);
        return;
      }

      if (Hit(S(720, 376, 120, 22), x, y))
      {
        OpenDropdown(kNoteLength, 720, 376, 120, 22);
        return;
      }
    }
  }

  void OnMouseDrag(float x, float y, float, float, const iplug::igraphics::IMouseMod&) override
  {
    if (mBehaviourRatioDragging)
    {
      const int ratio = std::clamp(
        static_cast<int>(std::lround((x - mOffsetX - 450 * mScaleX) * 400 /
                                     (300 * mScaleX))),
        0, 400);
      mSetVelocityScaleRatio(ratio);
      SetDirty(false);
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
    mBehaviourRatioDragging = false;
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

private:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  enum class DragMode { Value, Shape, Vertical, Horizontal };
  enum class TooltipMode { Description, ParameterName, Disabled };
  struct HeaderEntry { int column; float x; float width; };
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

  void ValueBox(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y,
                const iplug::igraphics::IColor& color)
  {
    const auto rect = S(x, y, 56, 22);
    graphics.FillRect(Colours::Panel, rect);
    graphics.DrawRect(HoverOrDrag(parameter) ? color : color.WithOpacity(0.45f), rect, nullptr, std::max(1.0f, mFontScale));
    char text[32];
    if (IsTime(parameter))
      std::snprintf(text, sizeof(text), "%d ms", std::min(Raw(parameter), MaximumTime(parameter)));
    else
      std::snprintf(text, sizeof(text), "%d", Raw(parameter));
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular"), text, rect);
  }

  void ToggleButton(iplug::igraphics::IGraphics& graphics, int parameter, const char* label,
                    const iplug::igraphics::IColor& color)
  {
    const auto rect = ParameterRect(parameter);
    const bool enabled = Raw(parameter) != 0;
    graphics.FillRect(enabled ? color : Colours::Panel, rect);
    graphics.DrawRect(HoverOrDrag(parameter) || enabled ? color : Colours::Border, rect);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, enabled ? Colours::Panel : Colours::Text,
                                               "Roboto-Regular"), label, rect);
  }

  void BehaviourButton(iplug::igraphics::IGraphics& graphics)
  {
    const auto rect = S(760, 8, 88, 24);
    graphics.FillRect(mBehaviourPage ? Colours::Expression : Colours::Panel, rect);
    graphics.DrawRect(Hit(rect, mLastX, mLastY) || mBehaviourPage ? Colours::Text : Colours::Border, rect);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale,
                                               mBehaviourPage ? Colours::Panel : Colours::Text,
                                               "Roboto-Regular"),
                      "Behaviour", rect);
  }

  void DrawBehaviourPage(iplug::igraphics::IGraphics& graphics)
  {
    Text(graphics, "BEHAVIOUR", 12, 62, 14, Colours::Text, iplug::igraphics::EAlign::Near, true);
    Text(graphics, "Velocity Scaling", 12, 166, 11, Colours::MutedDark,
         iplug::igraphics::EAlign::Near, true);

    const static std::array<const char*, 3> modeNames{"Factor", "Log", "Exp"};
    const int mode = mGetVelocityScaleMode();
    const int ratio = mGetVelocityScaleRatio();

    const auto modeRect = S(250, 150, 180, 30);
    graphics.FillRect(Colours::Panel, modeRect);
    graphics.DrawRect(Hit(modeRect, mLastX, mLastY) ? Colours::Text : Colours::Border, modeRect);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near),
                      modeNames[std::clamp(mode, 0, 2)], modeRect.GetPadded(-8));
    Text(graphics, "Scaling", 250, 138, 10, Colours::Muted,
         iplug::igraphics::EAlign::Near, true);

    if (mBehaviourDropdownOpen)
    {
      for (int item = 0; item < 3; ++item)
      {
        const auto row = S(250, 180 + item * 30, 180, 30);
        if (item == mode || Hit(row, mLastX, mLastY))
          graphics.FillRect(Colours::Grid, row);
        graphics.DrawRect(Colours::Border, row);
        graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular",
                                                   iplug::igraphics::EAlign::Near),
                          modeNames[item], row.GetPadded(-8));
      }
    }

    const auto ratioRect = S(450, 150, 300, 30);
    const float fraction = std::clamp(ratio / 400.0f, 0.0f, 1.0f);
    graphics.FillRect(Colours::Panel, ratioRect);
    graphics.FillRect(Colours::Expression.WithOpacity(0.35f),
                      S(450, 150, 300 * fraction, 30));
    graphics.FillRect(Colours::Expression,
                      S(450 + 300 * fraction - 2, 150, 4, 30));
    graphics.DrawRect(Hit(ratioRect, mLastX, mLastY) ? Colours::Text : Colours::Border, ratioRect);
    char ratioText[32];
    std::snprintf(ratioText, sizeof(ratioText), "Ratio %d%%", ratio);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular"),
                      ratioText, ratioRect);
    Text(graphics, "Ratio", 450, 138, 10, Colours::Muted,
         iplug::igraphics::EAlign::Near, true);
  }

  void Header(iplug::igraphics::IGraphics& graphics, int column, float x, float width, const char* label)
  {
    const auto rect = S(x, 38, width, 16);
    const auto color = Hit(rect, mLastX, mLastY) ? Colours::Text : Colours::MutedDark;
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
    if (mBehaviourPage)
    {
      if (Hit(S(250, 150, 180, 30), mLastX, mLastY))
        return "Choose Factor, Log, or Exp velocity scaling.";
      if (Hit(S(450, 150, 300, 30), mLastX, mLastY))
        return "Set the amount of velocity scaling applied.";
    }
    if (mDropdownParam != iplug::kNoParameter && Hit(
          S(mDropdownX, mDropdownY, mDropdownWidth,
            mDropdownRowHeight * GetParam(mDropdownParam)->NDisplayTexts()), mLastX, mLastY))
      return "Choose an option from this menu.";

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
    if (mBehaviourPage)
    {
      if (Hit(S(250, 150, 180, 30), mLastX, mLastY))
        return -2;
      if (Hit(S(450, 150, 300, 30), mLastX, mLastY))
        return -3;
    }
    if (mDropdownParam != iplug::kNoParameter &&
        Hit(S(mDropdownX, mDropdownY, mDropdownWidth,
              mDropdownRowHeight * GetParam(mDropdownParam)->NDisplayTexts()),
            mLastX, mLastY))
      return mDropdownParam;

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
    iplug::igraphics::IColor color = Colours::MutedDark;

    if (mTooltipMode == 0)
    {
      text = HoverDescription();
      color = Colours::Text;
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
      color = Colours::Text;
    }
    else
    {
      text = "Tooltips disabled";
    }

    graphics.DrawText(iplug::igraphics::IText(9 * mFontScale, color, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near),
                      text.c_str(), rect);
  }

  void MenuBox(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y, float width,
               float height, const char* label, bool labelLeft)
  {
    const auto rect = S(x, y, width, height);
    const bool hovered = Hit(rect, mLastX, mLastY);
    if (labelLeft)
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::MutedDark, "Roboto-Regular",
                                                  iplug::igraphics::EAlign::Far), label,
                        S(x - 130, y, 122, height));
    else
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::MutedDark, "Roboto-Regular"), label,
                        S(x, 38, width, 16));

    graphics.FillRect(Colours::Panel, rect);
    graphics.DrawRect(hovered ? Colours::Text : Colours::Border, rect);
    const char* const text = parameter == kExpressionRetrigger || parameter == kDynamicsRetrigger
      ? (std::array<const char*, 4>{"Soft", "Hard", "Ignore", "Legato"})[static_cast<std::size_t>(Raw(parameter))]
      : GetParam(parameter)->GetDisplayText(Raw(parameter));
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near), text,
                      rect.GetPadded(-8).GetReducedFromRight(16));
    Text(graphics, "v", x + width - 16, y + height * 0.5f, 11, Colours::Text,
         iplug::igraphics::EAlign::Center);
  }

  void OpenDropdown(int parameter, float x, float y, float width, float height)
  {
    const int count = GetParam(parameter)->NDisplayTexts();
    const float rowHeight = 24.0f;
    const float menuHeight = rowHeight * count;
    const float menuY = parameter == kNoteLength ? y - menuHeight : y + height;
    mDropdownParam = parameter;
    mDropdownX = x;
    mDropdownY = std::max(0.0f, menuY);
    mDropdownWidth = width;
    mDropdownRowHeight = rowHeight;
    SetDirty(false);
  }

  iplug::igraphics::IRECT DropdownItemRect(int item) const
  {
    return S(mDropdownX, mDropdownY + item * mDropdownRowHeight,
             mDropdownWidth, mDropdownRowHeight);
  }

  void DrawDropdownMenu(iplug::igraphics::IGraphics& graphics)
  {
    if (mDropdownParam == iplug::kNoParameter)
      return;

    const auto* param = GetParam(mDropdownParam);
    const int selected = Raw(mDropdownParam);
    const auto menuBounds = S(mDropdownX, mDropdownY, mDropdownWidth,
                              mDropdownRowHeight * param->NDisplayTexts());
    graphics.FillRect(Colours::Panel, menuBounds);
    graphics.DrawRect(Colours::Border, menuBounds);

    for (int item = 0; item < param->NDisplayTexts(); ++item)
    {
      const auto row = DropdownItemRect(item).GetPadded(-1.0f);
      if (item == selected || Hit(DropdownItemRect(item), mLastX, mLastY))
        graphics.FillRect(Colours::Grid, row);
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular",
                                                 iplug::igraphics::EAlign::Near),
                        param->GetDisplayText(item), row.GetPadded(-6.0f));
    }
  }

  double ShapeValue(int parameter, double unit) const
  {
    const int value = Raw(parameter);
    const double power = std::pow(4.0, (value - 50.0) / 50.0);
    if (parameter == kExpressionBlendShape || parameter == kDynamicsBlendShape)
      return std::pow(unit, power);
    const double smooth = unit * unit * (3.0 - 2.0 * unit);
    return std::pow(smooth, power);
  }

  void ShapeBox(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y, float size,
                int mode)
  {
    const auto rect = S(x, y, size, size);
    graphics.FillRect(Colours::Panel, rect);
    const auto borderColor = HoverOrDrag(parameter) ? Colours::Text : Colours::Border;
    graphics.DrawRect(borderColor, rect);
    Line(graphics, Colours::Grid, x, mode == 1 ? y : y + size, x + size, mode == 1 ? y + size : y);

    int appliedShape = 0;
    bool hasAppliedShape = false;
    const bool expressionAttack = parameter == kExpressionAttackShape;
    const bool dynamicsAttack = parameter == kDynamicsAttackShape;
    if (expressionAttack || dynamicsAttack)
    {
      const int channel = mDisplayData.lastNoteChannel;
      if (channel >= 0 && channel < 16)
      {
        const std::size_t index = static_cast<std::size_t>(channel);
        const double velocity = expressionAttack
          ? mDisplayData.expressionVelocity[index]
          : mDisplayData.dynamicsVelocity[index];
        const int baseShape = Raw(parameter);
        const int velocityShape = Raw(expressionAttack
          ? kExpressionVelocityToAttackShape
          : kDynamicsVelocityToAttackShape);
        RebowOutputParameters spec = GraphOutput(expressionAttack);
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
      const double yA = ShapeValue(parameter, a);
      const double yB = ShapeValue(parameter, b);
      const double drawA = mode == 1 ? 1.0 - (1.0 - yA) : 1.0 - yA;
      const double drawB = mode == 1 ? 1.0 - (1.0 - yB) : 1.0 - yB;

      if (hasAppliedShape)
      {
        const double powerA = std::pow(4.0, (appliedShape - 50.0) / 50.0);
        const double powerB = std::pow(4.0, (appliedShape - 50.0) / 50.0);
        const double smoothA = a * a * (3.0 - 2.0 * a);
        const double smoothB = b * b * (3.0 - 2.0 * b);
        const double appliedA = 1.0 - std::pow(smoothA, powerA);
        const double appliedB = 1.0 - std::pow(smoothB, powerB);
        const float left = x + size * static_cast<float>(a);
        const float right = x + size * static_cast<float>(b);
        const float top = y + size * std::min(static_cast<float>(drawA),
                                              static_cast<float>(appliedA));
        const float bottom = y + size * std::max(static_cast<float>(drawA),
                                                 static_cast<float>(appliedA));
        const float topB = y + size * std::min(static_cast<float>(drawB),
                                                static_cast<float>(appliedB));
        const float bottomB = y + size * std::max(static_cast<float>(drawB),
                                                   static_cast<float>(appliedB));
        if (std::abs(bottom - top) > 0.1f)
          graphics.FillRect(expressionAttack ? Colours::Expression.WithOpacity(0.55f)
                                             : Colours::Dynamics.WithOpacity(0.55f),
                            S(left, top, right - left, std::max(bottom - top,
                                                                bottomB - topB)));
        Line(graphics, expressionAttack ? Colours::Expression : Colours::Dynamics,
             left, y + size * static_cast<float>(appliedA),
             right, y + size * static_cast<float>(appliedB));
      }

      Line(graphics, Colours::Text, x + size * static_cast<float>(a), y + size * static_cast<float>(drawA),
           x + size * static_cast<float>(b), y + size * static_cast<float>(drawB));
    }
  }

  void VelocityBar(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y, float height,
                   int neutral, const iplug::igraphics::IColor& color)
  {
    const int value = Raw(parameter);
    if (value == neutral)
    {
      Line(graphics, Colours::Muted, x + 3, y, x + 3, y + height);
      return;
    }

    const auto rect = S(x, y, 6, height);
    graphics.FillRect(Colours::Panel, rect);
    const float valueY = y + height * (1.0f - value / 100.0f);
    const float neutralY = y + height * (1.0f - neutral / 100.0f);
    graphics.FillRect(color, S(x, std::min(valueY, neutralY), 6, std::abs(valueY - neutralY)));
    if (neutral > 0)
      Line(graphics, Colours::Text.WithOpacity(0.5f), x - 1, neutralY, x + 7, neutralY);
    graphics.DrawRect(HoverOrDrag(parameter) ? Colours::Text : color.WithOpacity(0.6f), rect);
  }

  void HorizontalSlider(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y,
                        float width, float height, int minimum, int maximum, const char* label,
                        const char* unit)
  {
    const auto rect = S(x, y, width, height);
    const int value = Raw(parameter);
    const float fraction = static_cast<float>(value - minimum) / (maximum - minimum);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::MutedDark, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), label,
                      S(x - 130, y, 122, height));
    graphics.FillRect(Colours::Panel, rect);
    graphics.FillRect(Colours::Text.WithOpacity(0.25f), S(x, y, width * fraction, height));
    graphics.FillRect(Colours::Text, S(x + std::max(0.0f, width * fraction - 2), y, 2, height));
    graphics.DrawRect(HoverOrDrag(parameter) ? Colours::Text : Colours::Border, rect);
    char display[32];
    std::snprintf(display, sizeof(display), "%d %s", value, unit);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, Colours::Text, "Roboto-Regular"), display, rect);
  }

  void Graph(iplug::igraphics::IGraphics& graphics)
  {
    constexpr float x = 40;
    constexpr float y = 150;
    constexpr float width = 800;
    constexpr float height = 200;
    const auto bounds = S(x, y, width, height);
    graphics.FillRect(Colours::Panel, bounds);

    Line(graphics, Colours::Grid, x, y, x + width, y);
    Line(graphics, Colours::Grid, x, y + height * 0.5f, x + width, y + height * 0.5f);
    Line(graphics, Colours::Grid, x, y + height, x + width, y + height);
    DrawRange(graphics, kExpressionMin, kExpressionMax, Colours::Expression.WithOpacity(0.25f));
    DrawRange(graphics, kDynamicsMin, kDynamicsMax, Colours::Dynamics.WithOpacity(0.25f));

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
      Line(graphics, Colours::Expression.WithOpacity(0.5f), x + width * static_cast<float>(expressionAttack / length),
           y, x + width * static_cast<float>(expressionAttack / length), y + height);
    if (dynamicsAttack <= length)
      Line(graphics, Colours::Dynamics.WithOpacity(0.5f), x + width * static_cast<float>(dynamicsAttack / length),
           y, x + width * static_cast<float>(dynamicsAttack / length), y + height);

    for (int segment = 0; segment < 256; ++segment)
    {
      const double t0 = length * segment / 256.0;
      const double t1 = length * (segment + 1) / 256.0;
      DrawEnvelopeSegment(graphics, Colours::Expression, expression, expressionVelocity,
                          expressionBlend, expressionBlendValue, length, t0, t1);
      DrawEnvelopeSegment(graphics, Colours::Dynamics, dynamics, dynamicsVelocity,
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
        graphics.FillCircle(Colours::Text, mOffsetX + dotX * mScaleX, mOffsetY + expressionY * mScaleY,
                            std::max(2.0f, 3.0f * mFontScale));
      }
      if (mDisplayData.dynamicsActive[static_cast<std::size_t>(channel)])
      {
        const float dotX = x + width * std::clamp(
          mDisplayData.dynamicsAge[static_cast<std::size_t>(channel)] / static_cast<float>(length), 0.0f, 1.0f);
        const float dynamicsY = y + height * (1.0f -
          std::clamp(mDisplayData.dynamics[static_cast<std::size_t>(channel)] / 127.0f, 0.0f, 1.0f));
        graphics.FillCircle(Colours::Text, mOffsetX + dotX * mScaleX, mOffsetY + dynamicsY * mScaleY,
                            std::max(2.0f, 3.0f * mFontScale));
      }
    }

    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, Colours::Muted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "127",
                      S(5, y - 5, 28, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, Colours::Muted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "64",
                      S(14, y + height * 0.5f - 5, 19, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, Colours::Muted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "0",
                      S(22, y + height - 10, 11, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, Colours::Muted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near), "0.00 s",
                      S(x, y + height + 7, 100, 12));
    char endLabel[32];
    std::snprintf(endLabel, sizeof(endLabel), "%.2f s", length);
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, Colours::Muted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), endLabel,
                      S(x + width - 100, y + height + 7, 100, 12));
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

  RebowOutputParameters GraphOutput(bool expression) const
  {
    RebowOutputParameters output{
      Raw(expression ? kExpressionCC : kDynamicsCC),
      Raw(expression ? kExpressionMin : kDynamicsMin),
      Raw(expression ? kExpressionMax : kDynamicsMax),
      Raw(expression ? kExpressionAttackMs : kDynamicsAttackMs),
      Raw(expression ? kExpressionDecayMs : kDynamicsDecayMs),
      Raw(expression ? kExpressionAttackShape : kDynamicsAttackShape),
      Raw(expression ? kExpressionDecayShape : kDynamicsDecayShape),
      Raw(expression ? kExpressionVelocityToAttackShape : kDynamicsVelocityToAttackShape),
      Raw(expression ? kExpressionVelocityToAttackTime : kDynamicsVelocityToAttackTime),
      Raw(expression ? kExpressionRetrigger : kDynamicsRetrigger),
      Raw(expression ? kExpressionBlendTimeMs : kDynamicsBlendTimeMs),
      Raw(expression ? kExpressionBlendShape : kDynamicsBlendShape)
    };
    output.velocityScaleMode = mGetVelocityScaleMode();
    output.velocityScaleRatio = mGetVelocityScaleRatio();
    return output;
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
  bool mBehaviourPage = false;
  bool mBehaviourDropdownOpen = false;
  bool mBehaviourRatioDragging = false;
  std::function<int()> mGetVelocityScaleMode;
  std::function<void(int)> mSetVelocityScaleMode;
  std::function<int()> mGetVelocityScaleRatio;
  std::function<void(int)> mSetVelocityScaleRatio;
  RebowDisplayData mDisplayData;
};
#endif
