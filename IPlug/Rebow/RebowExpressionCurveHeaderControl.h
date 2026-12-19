#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>

#if !defined(REBOW_CONTROL_TEST)
#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "IRebowColours.h"
#include "MidiCC.h"
#include "RebowColors.h"
#include "RebowPlugin.h"
#else
#include "IRebowColours.h"
#include "MidiCC.h"
#endif

#if IPLUG_EDITOR
/** Draws the expression-curve grid's column headers and the "Expr"/"Dynamics" row labels.
 *  Owns the kExpressionCC / kDynamicsCC parameters so the row labels can show the live CC
 *  number, mirroring how the other children of RebowExpressionCurveParametersContainer each
 *  declare their own parameter. Ignored for mouse so it never intercepts clicks; the parent
 *  forwards the cursor position for header hover highlighting. */
class RebowExpressionCurveHeaderControl final : public iplug::igraphics::IControl
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

  RebowExpressionCurveHeaderControl(
    const iplug::igraphics::IRECT& bounds,
    const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds, {kExpressionCC, kDynamicsCC})
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  static iplug::igraphics::IRECT BoundsFor(const iplug::igraphics::IRECT& editorBounds)
  {
    return editorBounds;
  }

  void SetMousePosition(float x, float y)
  {
    if (std::abs(x - mLastX) > 1.0f || std::abs(y - mLastY) > 1.0f)
    {
      mLastX = x;
      mLastY = y;
    }
  }

  void OnResize() override
  {
    UpdateScale();
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    UpdateScale();

    DrawHeader(graphics, 1, 156, 56, "CC");
    DrawHeader(graphics, 2, 218, 56, "Min");
    DrawHeader(graphics, 3, 280, 56, "Max");
    DrawHeader(graphics, 4, 338, 106, "");
    DrawHeader(graphics, 5, 450, 84, "-");

    DrawRowLabel(graphics, kExpressionCC, 0, mColours.Expression());
    DrawRowLabel(graphics, kDynamicsCC, 1, mColours.Dynamics());

    Text(graphics, "Drag a value left/right to change it.", 12, 114, 9,
         mColours.Muted(), iplug::igraphics::EAlign::Near);
    Text(graphics, "Double-click a value to reset it.", 12, 126, 9,
         mColours.Muted(), iplug::igraphics::EAlign::Near);
  }

private:
  int Raw(int valIdx) const
  {
    const auto* param = GetParam(valIdx);
    if (param == nullptr)
      return 0;
    return static_cast<int>(std::lround(param->FromNormalized(GetValue(valIdx))));
  }

  void DrawRowLabel(iplug::igraphics::IGraphics& graphics, int valIdx, int row,
                    const iplug::igraphics::IColor& color)
  {
    const std::string& shortName =
      MidiCC::ShortName(static_cast<std::uint8_t>(Raw(valIdx)));
    Text(graphics, shortName.c_str(), 12, row == 0 ? 62.0f : 92.0f, 11.0f, color,
         iplug::igraphics::EAlign::Near, true);
  }

  void DrawHeader(iplug::igraphics::IGraphics& graphics, int column, float x, float width,
                  const char* label)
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

  static bool Hit(const iplug::igraphics::IRECT& rect, float x, float y)
  {
    return x >= rect.L && x < rect.R && y >= rect.T && y < rect.B;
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

  const IRebowColours<iplug::igraphics::IColor>& mColours;
  float mScaleX = 1.0f;
  float mScaleY = 1.0f;
  float mFontScale = 1.0f;
  float mOffsetX = 0.0f;
  float mOffsetY = 0.0f;
  float mLastX = -1.0f;
  float mLastY = -1.0f;
};
#endif