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
#include <initializer_list>
#include <functional>
#include <array>
#include "../RebowOutputParameters.h"

#include "IRebowColours.h"

// The control header includes the real iPlug2 headers; neutralize them so it compiles
// against the stand-ins defined below instead.
#define IPlug_include_in_plug_hdr_h
#define IControls_h
#define RebowPlugin_h

namespace iplug
{
class IControl;
class IControl;

namespace igraphics
{
struct IRECT
{
  float L = 0.0f, T = 0.0f, R = 0.0f, B = 0.0f;
  float W() const { return R - L; }
  float H() const { return B - T; }
  bool Contains(float x, float y) const { return x >= L && x < R && y >= T && y < B; }
  float MW() const { return (L + R) * 0.5f; }
  float MH() const { return (T + B) * 0.5f; }
  IRECT GetPadded(float padding) const
  {
    return {L + padding, T + padding, R - padding, B - padding};
  }
  IRECT GetReducedFromRight(float amount) const
  {
    return {L, T, R - amount, B};
  }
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
enum class EVAlign { Top, Middle, Bottom };

struct IMouseMod
{
  bool L = true;
  IMouseMod() = default;
  explicit IMouseMod(bool left) : L(left) {}
};

struct IText
{
  float size = 0.0f;
  IColor color;
  const char* font = "";
  EAlign align = EAlign::Near;
  EVAlign valign = EVAlign::Middle;
  IText(float fontSize, const IColor& textColor, const char* fontName, EAlign alignment = EAlign::Near)
  : size(fontSize), color(textColor), font(fontName), align(alignment) {}
  IText(float fontSize, const IColor& textColor, const char* fontName,
        EAlign alignment, EVAlign alignmentV)
  : size(fontSize), color(textColor), font(fontName), align(alignment), valign(alignmentV) {}
  IText WithFont(const char* fontName) const
  {
    IText copy = *this;
    copy.font = fontName;
    return copy;
  }
};

struct DrawCall
{
  enum class Kind { None, FillRect, DrawRect, DrawLine, FillCircle, DrawText } kind = Kind::None;
  IColor color;
  IRECT rect;
  std::string text;
};

// Records the drawing operations issued by a control so tests can assert on them.
class IGraphics
{
public:
  iplug::IControl* GetMouseCapture() const { return mMouseCapture; }
  void SetMouseCapture(iplug::IControl* control) { mMouseCapture = control; }
  void ReleaseMouseCapture() { mMouseCapture = nullptr; }
  void FillRect(const IColor& color, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::FillRect, color, rect, ""});
  }
  void DrawRect(const IColor& color, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::DrawRect, color, rect, ""});
  }
  void DrawRect(const IColor& color, const IRECT& rect, void*, float)
  {
    DrawRect(color, rect);
  }
  void DrawLine(const IColor& color, float x1, float y1, float x2, float y2,
                void*, float)
  {
    mCalls.push_back({DrawCall::Kind::DrawLine, color,
                      {x1, y1, x2, y2}, ""});
  }
  void FillCircle(const IColor& color, float x, float y, float radius)
  {
    mCalls.push_back({DrawCall::Kind::FillCircle, color,
                      {x - radius, y - radius, x + radius, y + radius}, ""});
  }
  void FillTriangle(const IColor&, float, float, float, float, float, float)
  {
    mCalls.push_back({DrawCall::Kind::None, IColor(), IRECT(), ""});
  }
  void DrawText(const IText& text, const char* string, const IRECT& rect)
  {
    mCalls.push_back({DrawCall::Kind::DrawText, text.color, rect, string ? string : ""});
  }

  const std::vector<DrawCall>& Calls() const { return mCalls; }
  void ResetCalls() { mCalls.clear(); }

private:
  std::vector<DrawCall> mCalls;
  iplug::IControl* mMouseCapture = nullptr;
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
  virtual int NDisplayTexts() const { return 0; }
  virtual const char* GetDisplayText(int) const { return ""; }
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
  int NDisplayTexts() const override { return mMaximum - mMinimum + 1; }
  const char* GetDisplayText(int value) const override
  {
    static char text[16];
    std::snprintf(text, sizeof(text), "%d", mMinimum + value);
    return text;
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
  IControl(const igraphics::IRECT& bounds, int paramIdx)
  : mRECT(bounds), mTargetRECT(bounds)
  {
    mVals.push_back(Val{paramIdx, 0.0});
    mParams.push_back(nullptr);
  }
  IControl(const igraphics::IRECT& bounds)
  : mRECT(bounds), mTargetRECT(bounds)
  {
  }
  virtual ~IControl() = default;

  virtual void Draw(igraphics::IGraphics& graphics) = 0;
  virtual void OnMouseDown(float, float, const igraphics::IMouseMod&) {}
  virtual void OnMouseOver(float, float, const igraphics::IMouseMod&) {}
  virtual void OnMouseOut() {}
  virtual void OnResize() {}
  virtual void OnAttached() {}
  virtual void OnMsgFromDelegate(int, int, const void*) {}
  virtual bool IsHit(float x, float y) const { return mTargetRECT.Contains(x, y); }
  virtual void Hide(bool hide) { mHidden = hide; }
  bool IsHidden() const { return mHidden; }
  void SetDirty(bool) {}
  void SetValueFromUserInput(double normalized, int valIdx = 0) { SetValue(normalized, valIdx); }

  const igraphics::IRECT& GetRECT() const { return mRECT; }
  const igraphics::IRECT& TargetRECT() const { return mTargetRECT; }
  const igraphics::IRECT& GetTargetRECT() const { return mTargetRECT; }
  void SetTargetRECT(const igraphics::IRECT& bounds) { mTargetRECT = bounds; }
  int GetTag() const { return mTag; }
  void SetTestTag(int tag) { mTag = tag; }

  void SetTargetAndDrawRECTs(const igraphics::IRECT& bounds)
  {
    mRECT = mTargetRECT = bounds;
    OnResize();
  }

  void SetIgnoreMouse(bool ignore) { mIgnoreMouse = ignore; }
  bool GetIgnoreMouse() const { return mIgnoreMouse; }

  // Null until SetDelegate() is called, matching the real IControl (mDelegate defaults null).
  void SetDelegate(IControl* delegateOwner) { mDelegate = delegateOwner; }
  IControl* GetDelegate() const { return mDelegate; }
  void BeginInformHostOfParamChangeFromUI(int) {}
  void EndInformHostOfParamChangeFromUI(int) {}
  void SetGraphics(igraphics::IGraphics* graphics) { mGraphics = graphics; }
  igraphics::IGraphics* GetUI() const { return mGraphics; }

  // The control caches one normalized value per linked parameter (like the real mVals).
  void SetValue(double normalized, int valIdx = 0) { mVals[static_cast<std::size_t>(valIdx)].value = normalized; }
  double GetValue(int valIdx = 0) const { return mVals[static_cast<std::size_t>(valIdx)].value; }
  int GetParamIdx(int valIdx = 0) const { return mVals[static_cast<std::size_t>(valIdx)].idx; }
  int NVals() const { return static_cast<int>(mVals.size()); }

  void SetTestParam(int valIdx, const IParam* param) { SetParam(valIdx, param); }
  void ClearTestDelegate() { ClearDelegate(); }
  int TestValueInt(int valIdx = 0) const
  {
    const IParam* param = GetParam(valIdx);
    return param == nullptr ? 0 : static_cast<int>(std::lround(
      param->FromNormalized(GetValue(valIdx))));
  }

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
  bool mHidden = false;
  int mTag = -1;
  std::vector<Val> mVals;
  std::vector<const IParam*> mParams;
};

class IContainerBase : public IControl
{
public:
  using AttachFunc = std::function<void(IContainerBase*, const igraphics::IRECT&)>;
  using ResizeFunc = std::function<void(IContainerBase*, const igraphics::IRECT&)>;

  IContainerBase(const igraphics::IRECT& bounds, AttachFunc attachFunc,
                 ResizeFunc resizeFunc = nullptr)
  : IControl(bounds)
  , mAttachFunc(std::move(attachFunc))
  , mResizeFunc(std::move(resizeFunc))
  {
  }

  IContainerBase(const igraphics::IRECT& bounds)
  : IControl(bounds)
  {
  }

  IContainerBase(const igraphics::IRECT& bounds, int paramIdx)
  : IControl(bounds, paramIdx)
  {
  }

  void OnAttached() override
  {
    if (mAttachFunc)
      mAttachFunc(this, mRECT);
    OnResize();
  }

  void OnResize() override
  {
    if (mResizeFunc)
      mResizeFunc(this, mRECT);
  }

  void Hide(bool hide) override
  {
    IControl::Hide(hide);
    for (IControl* child : mChildren)
      child->Hide(hide);
  }

  IControl* AddChildControl(IControl* child, int tag = -1, const char* = "")
  {
    child->SetTestTag(tag);
    child->SetDelegate(this);
    child->SetGraphics(mGraphics);
    mChildren.push_back(child);
    mChildTags.push_back(tag);
    return child;
  }

  int NChildren() const { return static_cast<int>(mChildren.size()); }

  void ForAllChildrenFunc(std::function<void(int, IControl*)> func)
  {
    for (int i = 0; i < NChildren(); ++i)
      func(i, mChildren[static_cast<std::size_t>(i)]);
  }

protected:
  IControl* GetChildByTag(int tag) const
  {
    for (std::size_t i = 0; i < mChildTags.size(); ++i)
    {
      if (mChildTags[i] == tag)
        return mChildren[i];
    }
    return nullptr;
  }

private:
  AttachFunc mAttachFunc;
  ResizeFunc mResizeFunc;
  std::vector<IControl*> mChildren;
  std::vector<int> mChildTags;
};
}  // namespace iplug

namespace iplug::igraphics
{
using IControl = iplug::IControl;
using IContainerBase = iplug::IContainerBase;
}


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
  std::array<float, 16> expressionVelocity{};
  std::array<float, 16> dynamicsVelocity{};
  std::array<unsigned char, 16> expressionActive{};
  std::array<unsigned char, 16> dynamicsActive{};
  std::array<float, 16> expressionAge{};
  std::array<float, 16> dynamicsAge{};
  std::array<float, 16> expression{};
  std::array<float, 16> dynamics{};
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

inline RebowOutputParameters RebowGraphOutput(
  const std::function<int(int)>& raw, bool expression,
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

namespace iplug
{
class IByteStream
{
public:
  IByteStream(const void*, int) {}
  template<typename T>
  void Get(T*, int) {}
};

template<int N1, typename T>
struct ISenderData
{
  T vals[N1];
};

template<int N1, int N2, typename T>
struct ISender
{
  static constexpr int kUpdateMessage = 1;
};
}

class RebowUIControl
{
public:
  static constexpr float kDesignWidth = 860.0f;
  static constexpr float kDesignHeight = 410.0f;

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
};

#include "RebowResolutionControl.h"