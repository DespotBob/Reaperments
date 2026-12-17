#pragma once

#include <array>
#include <cmath>
#include <cstdio>
#include <functional>

#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "RebowPlugin.h"

#if IPLUG_EDITOR
class RebowUIControl final : public iplug::igraphics::IControl
{
public:
  RebowUIControl(const iplug::igraphics::IRECT& bounds, std::function<double()> noteLength)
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
  {
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();
    graphics.FillRect(kBackground, mRECT);

    Text(graphics, "RE-BOW SHAPE", 12, 10, 16, kText, iplug::igraphics::EAlign::Near, true);
    Header(graphics, 1, 104, 56, "CC");
    Header(graphics, 2, 166, 56, "Min");
    Header(graphics, 3, 228, 56, "Max");
    Header(graphics, 4, 290, 110, "");
    Header(graphics, 5, 406, 82, "-");

    Text(graphics, "EXPRESSION", 12, 62, 11, kExpression, iplug::igraphics::EAlign::Near, true);
    ValueBox(graphics, kExpressionCC, 104, 56, kExpression);
    ValueBox(graphics, kExpressionMin, 166, 56, kExpression);
    ValueBox(graphics, kExpressionMax, 228, 56, kExpression);
    VelocityBar(graphics, kExpressionVelocityToAttackTime, 290, 56, 22, 0, kExpression);
    ValueBox(graphics, kExpressionAttackMs, 300, 56, kExpression);
    VelocityBar(graphics, kExpressionVelocityToAttackShape, 360, 56, 22, 50, kExpression);
    ShapeBox(graphics, kExpressionAttackShape, 372, 56, 22, 0);
    ValueBox(graphics, kExpressionDecayMs, 406, 56, kExpression);
    ShapeBox(graphics, kExpressionDecayShape, 468, 56, 22, 1);
    ToggleButton(graphics, kExpressionMute, "M", kExpression);
    ToggleButton(graphics, kExpressionSolo, "S", kExpression);

    Text(graphics, "DYNAMICS", 12, 92, 11, kDynamics, iplug::igraphics::EAlign::Near, true);
    ValueBox(graphics, kDynamicsCC, 104, 86, kDynamics);
    ValueBox(graphics, kDynamicsMin, 166, 86, kDynamics);
    ValueBox(graphics, kDynamicsMax, 228, 86, kDynamics);
    VelocityBar(graphics, kDynamicsVelocityToAttackTime, 290, 86, 22, 0, kDynamics);
    ValueBox(graphics, kDynamicsAttackMs, 300, 86, kDynamics);
    VelocityBar(graphics, kDynamicsVelocityToAttackShape, 360, 86, 22, 50, kDynamics);
    ShapeBox(graphics, kDynamicsAttackShape, 372, 86, 22, 0);
    ValueBox(graphics, kDynamicsDecayMs, 406, 86, kDynamics);
    ShapeBox(graphics, kDynamicsDecayShape, 468, 86, 22, 1);
    ToggleButton(graphics, kDynamicsMute, "M", kDynamics);
    ToggleButton(graphics, kDynamicsSolo, "S", kDynamics);

    Text(graphics, "Drag a value left/right to change it. Double-click a value", 12, 114, 9,
         kMuted, iplug::igraphics::EAlign::Near);
    Text(graphics, "to reset it, or a column header to reset the column.", 12, 126, 9,
         kMuted, iplug::igraphics::EAlign::Near);

    MenuBox(graphics, kExpressionRetrigger, 630, 56, 120, 22, "", false);
    ValueBox(graphics, kExpressionBlendTimeMs, 756, 56, kText);
    ShapeBox(graphics, kExpressionBlendShape, 818, 56, 22, 2);

    MenuBox(graphics, kDynamicsRetrigger, 630, 86, 120, 22, "", false);
    ValueBox(graphics, kDynamicsBlendTimeMs, 756, 86, kText);
    ShapeBox(graphics, kDynamicsBlendShape, 818, 86, 22, 2);

    Text(graphics, "Blend", 784, 46, 11, kMuted, iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Shape", 829, 46, 11, kMuted, iplug::igraphics::EAlign::Center, true);
    Text(graphics, "Take-Over", 690, 46, 11, kMuted, iplug::igraphics::EAlign::Center, true);

    Graph(graphics);
    HorizontalSlider(graphics, kResolutionHz, 130, 376, 200, 22, 1, 20, "RESOLUTION", "Hz");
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

      if (Hit(S(630, 56, 120, 22), x, y))
      {
        OpenDropdown(kExpressionRetrigger, 630, 56, 120, 22);
        return;
      }

      if (Hit(S(630, 86, 120, 22), x, y))
      {
        OpenDropdown(kDynamicsRetrigger, 630, 86, 120, 22);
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

  inline static const iplug::igraphics::IColor kBackground{255, 20, 23, 26};
  inline static const iplug::igraphics::IColor kPanel{255, 9, 10, 13};
  inline static const iplug::igraphics::IColor kGrid{178, 64, 69, 77};
  inline static const iplug::igraphics::IColor kBorder{255, 140, 145, 153};
  inline static const iplug::igraphics::IColor kText{255, 240, 242, 247};
  inline static const iplug::igraphics::IColor kMuted{255, 140, 145, 153};
  inline static const iplug::igraphics::IColor kMutedDark{255, 184, 188, 199};
  inline static const iplug::igraphics::IColor kExpression{255, 77, 209, 189};
  inline static const iplug::igraphics::IColor kDynamics{255, 255, 161, 77};

  enum class DragMode { Value, Shape, Vertical, Horizontal };
  struct HeaderEntry { int column; float x; float width; };
  static constexpr std::array<HeaderEntry, 5> kHeaderParameters{{
    {1, 104, 56}, {2, 166, 56}, {3, 228, 56}, {4, 290, 110}, {5, 406, 82}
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
    graphics.FillRect(kPanel, rect);
    graphics.DrawRect(HoverOrDrag(parameter) ? color : color.WithOpacity(0.45f), rect, nullptr, std::max(1.0f, mFontScale));
    char text[32];
    if (IsTime(parameter))
      std::snprintf(text, sizeof(text), "%d ms", std::min(Raw(parameter), MaximumTime(parameter)));
    else
      std::snprintf(text, sizeof(text), "%d", Raw(parameter));
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kText, "Roboto-Regular"), text, rect);
  }

  void ToggleButton(iplug::igraphics::IGraphics& graphics, int parameter, const char* label,
                    const iplug::igraphics::IColor& color)
  {
    const auto rect = ParameterRect(parameter);
    const bool enabled = Raw(parameter) != 0;
    graphics.FillRect(enabled ? color : kPanel, rect);
    graphics.DrawRect(HoverOrDrag(parameter) || enabled ? color : kBorder, rect);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, enabled ? kPanel : kText,
                                               "Roboto-Regular"), label, rect);
  }

  void Header(iplug::igraphics::IGraphics& graphics, int column, float x, float width, const char* label)
  {
    const auto rect = S(x, 38, width, 16);
    const auto color = Hit(rect, mLastX, mLastY) ? kText : kMutedDark;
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

  void MenuBox(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y, float width,
               float height, const char* label, bool labelLeft)
  {
    const auto rect = S(x, y, width, height);
    const bool hovered = Hit(rect, mLastX, mLastY);
    if (labelLeft)
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kMutedDark, "Roboto-Regular",
                                                  iplug::igraphics::EAlign::Far), label,
                        S(x - 130, y, 122, height));
    else
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kMutedDark, "Roboto-Regular"), label,
                        S(x, 38, width, 16));

    graphics.FillRect(kPanel, rect);
    graphics.DrawRect(hovered ? kText : kBorder, rect);
    const char* const text = parameter == kExpressionRetrigger || parameter == kDynamicsRetrigger
      ? (std::array<const char*, 4>{"Soft", "Hard", "Ignore", "Legato"})[static_cast<std::size_t>(Raw(parameter))]
      : GetParam(parameter)->GetDisplayText(Raw(parameter));
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kText, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near), text,
                      rect.GetPadded(-8).GetReducedFromRight(16));
    Text(graphics, "v", x + width - 16, y + height * 0.5f, 11, kText,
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
    graphics.FillRect(kPanel, menuBounds);
    graphics.DrawRect(kBorder, menuBounds);

    for (int item = 0; item < param->NDisplayTexts(); ++item)
    {
      const auto row = DropdownItemRect(item).GetPadded(-1.0f);
      if (item == selected || Hit(DropdownItemRect(item), mLastX, mLastY))
        graphics.FillRect(kGrid, row);
      graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kText, "Roboto-Regular",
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
    graphics.FillRect(kPanel, rect);
    const auto borderColor = HoverOrDrag(parameter) ? kText : kBorder;
    graphics.DrawRect(borderColor, rect);
    Line(graphics, kGrid, x, mode == 1 ? y : y + size, x + size, mode == 1 ? y + size : y);

    for (int point = 0; point < 24; ++point)
    {
      const double a = point / 24.0;
      const double b = (point + 1) / 24.0;
      const double yA = ShapeValue(parameter, a);
      const double yB = ShapeValue(parameter, b);
      const double drawA = mode == 1 ? 1.0 - (1.0 - yA) : 1.0 - yA;
      const double drawB = mode == 1 ? 1.0 - (1.0 - yB) : 1.0 - yB;
      Line(graphics, kText, x + size * static_cast<float>(a), y + size * static_cast<float>(drawA),
           x + size * static_cast<float>(b), y + size * static_cast<float>(drawB));
    }
  }

  void VelocityBar(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y, float height,
                   int neutral, const iplug::igraphics::IColor& color)
  {
    const int value = Raw(parameter);
    if (value == neutral)
    {
      Line(graphics, kMuted, x + 3, y, x + 3, y + height);
      return;
    }

    const auto rect = S(x, y, 6, height);
    graphics.FillRect(kPanel, rect);
    const float valueY = y + height * (1.0f - value / 100.0f);
    const float neutralY = y + height * (1.0f - neutral / 100.0f);
    graphics.FillRect(color, S(x, std::min(valueY, neutralY), 6, std::abs(valueY - neutralY)));
    if (neutral > 0)
      Line(graphics, kText.WithOpacity(0.5f), x - 1, neutralY, x + 7, neutralY);
    graphics.DrawRect(HoverOrDrag(parameter) ? kText : color.WithOpacity(0.6f), rect);
  }

  void HorizontalSlider(iplug::igraphics::IGraphics& graphics, int parameter, float x, float y,
                        float width, float height, int minimum, int maximum, const char* label,
                        const char* unit)
  {
    const auto rect = S(x, y, width, height);
    const int value = Raw(parameter);
    const float fraction = static_cast<float>(value - minimum) / (maximum - minimum);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kMutedDark, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), label,
                      S(x - 130, y, 122, height));
    graphics.FillRect(kPanel, rect);
    graphics.FillRect(kText.WithOpacity(0.25f), S(x, y, width * fraction, height));
    graphics.FillRect(kText, S(x + std::max(0.0f, width * fraction - 2), y, 2, height));
    graphics.DrawRect(HoverOrDrag(parameter) ? kText : kBorder, rect);
    char display[32];
    std::snprintf(display, sizeof(display), "%d %s", value, unit);
    graphics.DrawText(iplug::igraphics::IText(11 * mFontScale, kText, "Roboto-Regular"), display, rect);
  }

  void Graph(iplug::igraphics::IGraphics& graphics)
  {
    constexpr float x = 40;
    constexpr float y = 150;
    constexpr float width = 800;
    constexpr float height = 200;
    const auto bounds = S(x, y, width, height);
    graphics.FillRect(kPanel, bounds);

    Line(graphics, kGrid, x, y, x + width, y);
    Line(graphics, kGrid, x, y + height * 0.5f, x + width, y + height * 0.5f);
    Line(graphics, kGrid, x, y + height, x + width, y + height);
    DrawRange(graphics, kExpressionMin, kExpressionMax, kExpression.WithOpacity(0.25f));
    DrawRange(graphics, kDynamicsMin, kDynamicsMax, kDynamics.WithOpacity(0.25f));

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
      Line(graphics, kExpression.WithOpacity(0.5f), x + width * static_cast<float>(expressionAttack / length),
           y, x + width * static_cast<float>(expressionAttack / length), y + height);
    if (dynamicsAttack <= length)
      Line(graphics, kDynamics.WithOpacity(0.5f), x + width * static_cast<float>(dynamicsAttack / length),
           y, x + width * static_cast<float>(dynamicsAttack / length), y + height);

    for (int segment = 0; segment < 256; ++segment)
    {
      const double t0 = length * segment / 256.0;
      const double t1 = length * (segment + 1) / 256.0;
      DrawEnvelopeSegment(graphics, kExpression, expression, expressionVelocity,
                          expressionBlend, expressionBlendValue, length, t0, t1);
      DrawEnvelopeSegment(graphics, kDynamics, dynamics, dynamicsVelocity,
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
        graphics.FillCircle(kText, mOffsetX + dotX * mScaleX, mOffsetY + expressionY * mScaleY,
                            std::max(2.0f, 3.0f * mFontScale));
      }
      if (mDisplayData.dynamicsActive[static_cast<std::size_t>(channel)])
      {
        const float dotX = x + width * std::clamp(
          mDisplayData.dynamicsAge[static_cast<std::size_t>(channel)] / static_cast<float>(length), 0.0f, 1.0f);
        const float dynamicsY = y + height * (1.0f -
          std::clamp(mDisplayData.dynamics[static_cast<std::size_t>(channel)] / 127.0f, 0.0f, 1.0f));
        graphics.FillCircle(kText, mOffsetX + dotX * mScaleX, mOffsetY + dynamicsY * mScaleY,
                            std::max(2.0f, 3.0f * mFontScale));
      }
    }

    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, kMuted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "127",
                      S(5, y - 5, 28, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, kMuted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "64",
                      S(14, y + height * 0.5f - 5, 19, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, kMuted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Far), "0",
                      S(22, y + height - 10, 11, 12));
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, kMuted, "Roboto-Regular",
                                               iplug::igraphics::EAlign::Near), "0.00 s",
                      S(x, y + height + 7, 100, 12));
    char endLabel[32];
    std::snprintf(endLabel, sizeof(endLabel), "%.2f s", length);
    graphics.DrawText(iplug::igraphics::IText(10 * mFontScale, kMuted, "Roboto-Regular",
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
    return {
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
      case kExpressionCC: return S(104, 56, 56, 22);
      case kExpressionMin: return S(166, 56, 56, 22);
      case kExpressionMax: return S(228, 56, 56, 22);
      case kDynamicsCC: return S(104, 86, 56, 22);
      case kDynamicsMin: return S(166, 86, 56, 22);
      case kDynamicsMax: return S(228, 86, 56, 22);
      case kExpressionAttackMs: return S(300, 56, 56, 22);
      case kExpressionDecayMs: return S(406, 56, 56, 22);
      case kDynamicsAttackMs: return S(300, 86, 56, 22);
      case kDynamicsDecayMs: return S(406, 86, 56, 22);
      case kExpressionBlendTimeMs: return S(756, 56, 56, 22);
      case kExpressionBlendShape: return S(818, 56, 22, 22);
      case kDynamicsBlendTimeMs: return S(756, 86, 56, 22);
      case kDynamicsBlendShape: return S(818, 86, 22, 22);
      case kExpressionAttackShape: return S(372, 56, 22, 22);
      case kExpressionDecayShape: return S(468, 56, 22, 22);
      case kDynamicsAttackShape: return S(372, 86, 22, 22);
      case kDynamicsDecayShape: return S(468, 86, 22, 22);
      case kExpressionVelocityToAttackShape: return S(358, 56, 10, 22);
      case kDynamicsVelocityToAttackShape: return S(358, 86, 10, 22);
      case kExpressionVelocityToAttackTime: return S(288, 56, 10, 22);
      case kDynamicsVelocityToAttackTime: return S(288, 86, 10, 22);
      case kResolutionHz: return S(130, 376, 200, 22);
      case kNoteLength: return S(720, 376, 120, 22);
      case kExpressionRetrigger: return S(630, 56, 120, 22);
      case kDynamicsRetrigger: return S(630, 86, 120, 22);
      case kExpressionMute: return S(504, 56, 22, 22);
      case kExpressionSolo: return S(532, 56, 22, 22);
      case kDynamicsMute: return S(504, 86, 22, 22);
      case kDynamicsSolo: return S(532, 86, 22, 22);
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
  RebowDisplayData mDisplayData;
};
#endif
