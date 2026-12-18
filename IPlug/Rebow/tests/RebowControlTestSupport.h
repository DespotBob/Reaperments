#pragma once

// Headless stand-ins for the small slice of iPlug2 the UI controls touch, so
// RebowResolutionControl can be unit-tested without linking the full graphics stack.
// The lifecycle mirrors iPlug2: a control is constructed, attached to a graphics context
// (which sets its delegate), drawn each frame, re-bounded on resize, and finally deleted
// when the graphics context is torn down. GetParam() returns null before the control is
// attached, exactly like the real IControl (mDelegate defaults to nullptr), so any use of
// it during construction or draw is exercised here the same way the host exercises it.

#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "IRebowColours.h"

// The control header includes the real iPlug2 headers; neutralize them so it compiles
// against the stand-ins defined below instead.
#define IPlug_include_in_plug_hdr_h
#define IControls_h
#define RebowPlugin_h

namespace iplug
{
class IControl;

namespace igraphics
{
struct IRECT
{
  float L = 0.0f, T = 0.0f, R = 0.0f, B = 0.0f;
  float W() const { return R - L; }
  float H() const { return B - T; }
  bool Contains(float x, float y) const { return x >= L && x < R && y >= T && y < B; }
};

struct IColor
{
  uint8_t r = 0, g = 0, b = 0, a = 255;
  IColor() = default;
  IColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255)
  : r(red), g(green), b(blue), a(alpha) {}
  IColor WithOpacity(float opacity) const
  {
    return {r, g, b, static_cast<uint8_t>(a * opacity)};
  }
  bool operator==(const IColor& other) const
  {
    return r == other.r && g == other.g && b == other.b && a == other.a;
  }
};

enum class EAlign { Near, Center, Far };

struct IText
{
  float size = 0.0f;
  IColor color;
  const char* font = "";
  EAlign align = EAlign::Near;
  IText(float fontSize, const IColor& textColor, const char* fontName, EAlign alignment = EAlign::Near)
  : size(fontSize), color(textColor), font(fontName), align(alignment) {}
};

struct DrawCall
{
  enum class Kind { None, FillRect, DrawRect, DrawText } kind = Kind::None;
  IColor color;
  IRECT rect;
  std::string text;
};

// Records the drawing operations issued by a control so tests can assert on them.
class IGraphics
{
public:
  void FillRect(const IColor& color, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::FillRect, color, rect, ""});
  }
  void DrawRect(const IColor& color, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::DrawRect, color, rect, ""});
  }
  void DrawText(const IText& text, const char* string, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::DrawText, text.color, rect, string ? string : ""});
  }

  const std::vector<DrawCall>& Calls() const { return mCalls; }
  void ResetCalls() { mCalls.clear(); }

private:
  std::vector<DrawCall> mCalls;
};
}  // namespace igraphics

class RebowTestColours final : public IRebowColours<igraphics::IColor>
{
public:
  RebowTestColours()
  : mBackground{255, 20, 23, 26}
  , mPanel{255, 9, 10, 13}
  , mGrid{178, 64, 69, 77}
  , mBorder{255, 140, 145, 153}
  , mText{255, 240, 242, 247}
  , mMuted{255, 140, 145, 153}
  , mMutedDark{255, 184, 188, 199}
  , mExpression{255, 77, 209, 189}
  , mDynamics{255, 255, 161, 77}
  {
  }

  const igraphics::IColor& Background() const override { return mBackground; }
  const igraphics::IColor& Panel() const override { return mPanel; }
  const igraphics::IColor& Grid() const override { return mGrid; }
  const igraphics::IColor& Border() const override { return mBorder; }
  const igraphics::IColor& Text() const override { return mText; }
  const igraphics::IColor& Muted() const override { return mMuted; }
  const igraphics::IColor& MutedDark() const override { return mMutedDark; }
  const igraphics::IColor& Expression() const override { return mExpression; }
  const igraphics::IColor& Dynamics() const override { return mDynamics; }

private:
  igraphics::IColor mBackground;
  igraphics::IColor mPanel;
  igraphics::IColor mGrid;
  igraphics::IColor mBorder;
  igraphics::IColor mText;
  igraphics::IColor mMuted;
  igraphics::IColor mMutedDark;
  igraphics::IColor mExpression;
  igraphics::IColor mDynamics;
};

class IParam
{
public:
  virtual ~IParam() = default;
  virtual double ToNormalized(double value) const = 0;
  virtual double FromNormalized(double normalized) const = 0;
};

// Simple stepped int param stand-in (1..20 like kResolutionHz).
class SteppedIntParam final : public IParam
{
public:
  SteppedIntParam(int minimum, int maximum) : mMinimum(minimum), mMaximum(maximum) {}
  double ToNormalized(double value) const override { return (value - mMinimum) / (mMaximum - mMinimum); }
  double FromNormalized(double normalized) const override
  {
    return mMinimum + normalized * (mMaximum - mMinimum);
  }

private:
  int mMinimum;
  int mMaximum;
};

class IControl
{
public:
  struct Val
  {
    int idx = -1;
    double value = 0.0;
  };

  IControl(const igraphics::IRECT& bounds, std::initializer_list<int> params)
  : mRECT(bounds), mTargetRECT(bounds)
  {
    for (auto index : params)
    {
      mVals.push_back(Val{index, 0.0});
      mParams.push_back(nullptr);
    }
  }
  virtual ~IControl() = default;

  virtual void Draw(igraphics::IGraphics& graphics) = 0;

  const igraphics::IRECT& GetRECT() const { return mRECT; }
  const igraphics::IRECT& TargetRECT() const { return mTargetRECT; }

  // Mirrors IGraphics::SetTargetAndDrawRECTs: only the target rect changes here.
  void SetTargetAndDrawRECTs(const igraphics::IRECT& bounds) { mTargetRECT = bounds; }

  void SetIgnoreMouse(bool ignore) { mIgnoreMouse = ignore; }
  bool GetIgnoreMouse() const { return mIgnoreMouse; }

  // Null until SetDelegate() is called, matching the real IControl (mDelegate defaults null).
  void SetDelegate(IControl* delegateOwner) { mDelegate = delegateOwner; }
  IControl* GetDelegate() const { return mDelegate; }
  void SetGraphics(igraphics::IGraphics* graphics) { mGraphics = graphics; }
  igraphics::IGraphics* GetUI() const { return mGraphics; }

  // The control caches one normalized value per linked parameter (like the real mVals).
  void SetValue(double normalized, int valIdx = 0) { mVals[static_cast<std::size_t>(valIdx)].value = normalized; }
  double GetValue(int valIdx = 0) const { return mVals[static_cast<std::size_t>(valIdx)].value; }
  int GetParamIdx(int valIdx = 0) const { return mVals[static_cast<std::size_t>(valIdx)].idx; }
  int NVals() const { return static_cast<int>(mVals.size()); }

  void SetTestParam(int valIdx, const IParam* param) { SetParam(valIdx, param); }
  void ClearTestDelegate() { ClearDelegate(); }

protected:
  // Returns the linked param if a param is registered; otherwise null. The real IControl
  // also requires a non-null delegate before reaching the param, so tests clear the
  // delegate to reproduce the "drawn before attached" path.
  const IParam* GetParam(int valIdx) const
  {
    if (mDelegate == nullptr)
      return nullptr;
    return mParams[static_cast<std::size_t>(valIdx)];
  }

  void SetParam(int valIdx, const IParam* param) { mParams[static_cast<std::size_t>(valIdx)] = param; }
  void ClearDelegate() { mDelegate = nullptr; }

  igraphics::IRECT mRECT;
  igraphics::IRECT mTargetRECT;
  IControl* mDelegate = nullptr;
  igraphics::IGraphics* mGraphics = nullptr;
  bool mIgnoreMouse = false;
  std::vector<Val> mVals;
  std::vector<const IParam*> mParams;
};
}  // namespace iplug

namespace iplug::igraphics
{
using IControl = iplug::IControl;
}

// RebowResolutionControl derives from iplug::igraphics::IControl and uses the Colours
// palette. The real RebowColors.h includes IControls.h, which we cannot satisfy here, so
// the palette is reproduced inline using the stand-in IColor above. Values match
// RebowColors.h.
class Colours
{
public:
  static inline const iplug::igraphics::IColor Background{255, 20, 23, 26};
  static inline const iplug::igraphics::IColor Panel{255, 9, 10, 13};
  static inline const iplug::igraphics::IColor Grid{178, 64, 69, 77};
  static inline const iplug::igraphics::IColor Border{255, 140, 145, 153};
  static inline const iplug::igraphics::IColor Text{255, 240, 242, 247};
  static inline const iplug::igraphics::IColor Muted{255, 140, 145, 153};
  static inline const iplug::igraphics::IColor MutedDark{255, 184, 188, 199};
  static inline const iplug::igraphics::IColor Expression{255, 77, 209, 189};
  static inline const iplug::igraphics::IColor Dynamics{255, 255, 161, 77};
};

// Parameter index the control links to. The real value is kResolutionHz from RebowPlugin.h;
// the exact number is irrelevant here because the control only ever reads valIdx 0.
inline constexpr int kResolutionHz = 25;

class RebowUIControl
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;
};

#include "RebowResolutionControl.h"