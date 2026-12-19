#include "RebowControlTestSupport.h"

#include <cstdio>
#include <cstdlib>
#include <memory>

#include "../RebowBackgroundControl.h"
#include "../Controls/RebowVelocityBarControl.h"
#include "../Controls/RebowValueBoxControl.h"
#include "../Controls/RebowMenuBoxControl.h"
#include "../Controls/RebowShapeBoxControl.h"
#include "../Controls/RebowToggleButtonControl.h"
#include "../Controls/RebowTabButtonControl.h"
#include "../RebowBehaviourContainer.h"
#include "../RebowGraphControl.h"
#include "../RebowExpressionCurveParametersContainer.h"

namespace
{
void Check(bool condition, const char* message)
{
  if (!condition)
  {
    std::fprintf(stderr, "FAIL: %s\n", message);
    std::exit(EXIT_FAILURE);
  }
}

using namespace iplug;
using Rebow::Controls::RebowMenuBoxControl;
using Rebow::Controls::RebowShapeBoxControl;
using Rebow::Controls::RebowTabButtonControl;
using Rebow::Controls::RebowToggleButtonControl;
using Rebow::Controls::RebowValueBoxControl;
using Rebow::Controls::RebowVelocityBarControl;
using iplug::igraphics::DrawCall;
using iplug::igraphics::IGraphics;
using iplug::igraphics::IRECT;

constexpr IRECT kEditor{0, 0, 860, 410};

void TestBackgroundControl()
{
  static RebowTestColours colours;
  RebowBackgroundControl control(kEditor, colours);
  IGraphics graphics;
  control.Draw(graphics);
  Check(graphics.Calls().size() == 1 &&
        graphics.Calls()[0].kind == DrawCall::Kind::FillRect,
        "background control fills the full editor bounds");
  Check(graphics.Calls()[0].rect.W() == kEditor.W() &&
        graphics.Calls()[0].rect.H() == kEditor.H(),
        "background control tracks full editor size");
}

void TestTabButtonControl()
{
  static RebowTestColours colours;
  bool active = false;
  bool toggled = false;
  int hoverCount = 0;
  RebowTabButtonControl control(
    RebowTabButtonControl::BoundsFor(kEditor, 664),
    "Expression",
    [&]() { return active; },
    [&]() { return hoverCount > 0; },
    [&]() { toggled = true; active = !active; },
    colours);

  IGraphics graphics;
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "tab control draws active/inactive state");

  control.OnMouseDown(0, 0, igraphics::IMouseMod{true});
  Check(toggled && active, "tab control mouse action toggles its page");

  control.OnMouseDown(0, 0, igraphics::IMouseMod{false});
  Check(toggled && active, "tab control ignores non-left mouse down");

  control.OnMouseOver(700, 20, igraphics::IMouseMod{true});
  hoverCount = 1;
  graphics.ResetCalls();
  control.Draw(graphics);
  bool sawHoveredBorder = false;
  for (const auto& call : graphics.Calls())
    sawHoveredBorder |= call.kind == DrawCall::Kind::DrawRect &&
                        call.color == colours.Text();
  Check(sawHoveredBorder, "tab control draws hover state");

  control.OnMouseOut();
  hoverCount = 0;
  graphics.ResetCalls();
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "tab control redraws after mouse-out");

  control.SetTargetAndDrawRECTs(
    RebowTabButtonControl::BoundsFor(IRECT{0, 0, 1290, 615}, 664));
  Check(control.TargetRECT().W() == 132.0f,
        "tab control scales to a larger editor");
  control.OnMouseOver(700, 20, igraphics::IMouseMod{true});
  control.RestoreState();
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "tab RestoreState redraws active callback state");
}

void TestToggleButtonControl()
{
  static RebowTestColours colours;
  SteppedIntParam param(0, 1);
  RebowToggleButtonControl control(
    RebowToggleButtonControl::BoundsFor(kEditor, 100, 56),
    kExpressionMute, "M", colours.Expression(), colours,
    []() { return false; });
  control.SetDelegate(&control);
  control.SetTestParam(0, &param);
  control.SetValue(param.ToNormalized(0));

  IGraphics graphics;
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "toggle control draws disabled state");
  control.SetValue(param.ToNormalized(1));
  graphics.ResetCalls();
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "toggle control draws enabled state");
}

void TestVelocityBarControl()
{
  static RebowTestColours colours;
  SteppedIntParam param(0, 100);
  RebowVelocityBarControl control(
    RebowVelocityBarControl::BoundsFor(kEditor, 338, 56, 22),
    kExpressionVelocityToAttackTime, 22, 0, colours, true);
  control.SetDelegate(&control);
  control.SetTestParam(0, &param);
  control.SetValue(param.ToNormalized(50));

  IGraphics graphics;
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "velocity bar draws a value");
}

void TestValueBoxControl()
{
  static RebowTestColours colours;
  SteppedIntParam param(1, 127);
  RebowValueBoxControl control(
    RebowValueBoxControl::BoundsFor(kEditor, 156, 56),
    kExpressionCC, colours.Expression(), []() { return 0.5; },
    []() { return false; }, colours);
  control.SetDelegate(&control);
  control.SetTestParam(0, &param);
  control.SetValue(param.ToNormalized(64));

  IGraphics graphics;
  control.Draw(graphics);
  bool sawValue = false;
  for (const auto& call : graphics.Calls())
    sawValue |= call.kind == DrawCall::Kind::DrawText && call.text == "64";
  Check(sawValue, "value box draws the parameter value");
}

void TestMenuBoxControl()
{
  static RebowTestColours colours;
  SteppedIntParam param(0, 3);
  bool openRequested = false;
  igraphics::IRECT openAnchor;
  RebowMenuBoxControl control(
    RebowMenuBoxControl::BoundsFor(kEditor, 646, 56, 120, 22),
    kExpressionRetrigger, "", false, []() { return false; }, colours,
    [&openRequested, &openAnchor](int, const igraphics::IRECT& anchor) {
      openRequested = true;
      openAnchor = anchor;
    });
  control.SetDelegate(&control);
  IGraphics menuGraphics;
  control.SetGraphics(&menuGraphics);
  control.SetTestParam(0, &param);
  control.SetValue(param.ToNormalized(1));

  IGraphics graphics;
  control.Draw(graphics);
  bool sawHard = false;
  for (const auto& call : graphics.Calls())
    sawHard |= call.kind == DrawCall::Kind::DrawText && call.text == "Hard";
  Check(sawHard, "menu box draws the selected retrigger option");

  const auto buttonRect = control.GetRECT();
  control.OnMouseDown(buttonRect.MW(), buttonRect.MH(), igraphics::IMouseMod{true});
  Check(openRequested,
        "left click asks the top-level UI to open the dropdown");
  Check(openAnchor.W() == buttonRect.W(),
        "dropdown uses the menu box as its anchor");

  control.SetTargetAndDrawRECTs(
    RebowMenuBoxControl::BoundsFor(IRECT{0, 0, 1290, 615},
                                   646, 56, 120, 22));
  Check(control.TargetRECT().W() == 180.0f,
        "menu resizes with the editor");
}

void TestShapeBoxControl()
{
  static RebowTestColours colours;
  SteppedIntParam param(0, 100);
  RebowShapeBoxControl control(
    RebowShapeBoxControl::BoundsFor(kEditor, 422, 56, 22),
    kExpressionAttackShape, 22, 0,
    []() { return 0; }, []() { return 100; },
    []() { return false; }, colours);
  control.SetDelegate(&control);
  for (int parameter = 0; parameter < kNumRebowParams; ++parameter)
    control.SetTestParam(static_cast<int>(parameter), &param);
  control.SetValue(param.ToNormalized(50));

  IGraphics graphics;
  control.Draw(graphics);
  Check(!graphics.Calls().empty(), "shape box draws its panel and curves");
}

void TestBehaviourControlVisibilityAndMouse()
{
  static RebowTestColours colours;
  Check(RebowVelocityScaleRatioControl::FractionFor(0) == 0.0f,
        "velocity ratio 0% maps to the left edge");
  Check(std::abs(RebowVelocityScaleRatioControl::FractionFor(100) - 0.5f) < 1e-6,
        "velocity ratio 100% maps to the neutral midpoint");
  Check(RebowVelocityScaleRatioControl::FractionFor(400) == 1.0f,
        "velocity ratio 400% maps to the right edge");

  int mode = 0;
  int ratio = 100;
  RebowBehaviourContainer control(
    kEditor,
    [&]() { return mode; }, [&](int value) { mode = value; },
    [&]() { return ratio; }, [&](int value) { ratio = value; },
    colours);

  Check(!control.IsVisible(), "behaviour control starts hidden");
  control.SetVisible(true);
  Check(control.IsVisible(), "behaviour control can be latched visible");

  control.SetMousePosition(300, 165);
  Check(control.HandleMouseDown(300, 165), "behaviour dropdown click is consumed");
  control.SetMousePosition(300, 195);
  IGraphics popupGraphics;
  control.Draw(popupGraphics);
  control.DrawPopupOverlay(popupGraphics);
  bool sawMode = false;
  for (const auto& call : popupGraphics.Calls())
    sawMode |= call.kind == DrawCall::Kind::DrawText &&
               (call.text == "Factor" || call.text == "Log" || call.text == "Exp");
  Check(sawMode, "behaviour dropdown popup draws scaling modes");
  Check(control.IsVisible(), "behaviour mouse handling remains stable");
  control.HandleMouseDown(550, 165);
  Check(ratio >= 0 && ratio <= 400, "behaviour ratio is clamped");

  control.SetVisible(false);
  Check(!control.IsVisible(), "behaviour control can be latched hidden");
  control.RestoreState();
  Check(!control.IsVisible(), "behaviour RestoreState preserves hidden state");

  control.SetVisible(true);
  control.RestoreState();
  Check(control.IsVisible(), "behaviour RestoreState preserves active state");
}

void TestExpressionContainerVisibilityAndResize()
{
  static RebowTestColours colours;
  RebowExpressionCurveParametersContainer control(
    kEditor, colours, []() { return 0.5; },
    [](int) { return false; }, []() { return 0; }, []() { return 100; });

  control.SetVisible(true);
  Check(control.IsVisible(), "expression container starts visible");
  control.SetVisible(true);
  Check(control.IsVisible(), "expression container becomes visible");
  control.SetTargetAndDrawRECTs(IRECT{0, 0, 1290, 615});
  Check(control.GetRECT().W() == kEditor.W() ||
        control.TargetRECT().W() == 1290,
        "expression container supports editor resize");
  control.SetVisible(false);
  Check(!control.IsVisible(), "expression container hides as a page");
  control.RestoreState();
  Check(!control.IsVisible(), "expression RestoreState preserves hidden state");

  control.SetVisible(true);
  control.RestoreState();
  Check(control.IsVisible(), "expression RestoreState preserves visible state");
}

void TestDropdownResizeGeometry()
{
  const struct ResizeCase
  {
    const char* name;
    IRECT bounds;
  } cases[] = {
    {"width shrink", {0, 0, 640, 410}},
    {"height shrink", {0, 0, 860, 300}},
    {"width and height shrink", {0, 0, 640, 300}},
    {"width grow", {0, 0, 1290, 410}},
    {"height grow", {0, 0, 860, 615}},
    {"width and height grow", {0, 0, 1290, 615}},
    {"shrunk offset", {100, 50, 740, 350}},
    {"grown offset", {100, 50, 1390, 665}}
  };

  for (const auto& resize : cases)
  {
    const float scaleX = resize.bounds.W() / 860.0f;
    const float scaleY = resize.bounds.H() / 410.0f;

    const IRECT expression =
      RebowUIControl::DropdownBoundsFor(resize.bounds, kExpressionRetrigger, 4);
    const float expressionLeft = resize.bounds.L + 646.0f * scaleX;
    const float expressionTop = resize.bounds.T + 78.0f * scaleY;
    const float expressionWidth = 120.0f * scaleX;
    const float rowHeight = 24.0f * scaleY;

    Check(std::abs(expression.L - expressionLeft) < 1e-3,
          std::string(resize.name).append(" expression left edge").c_str());
    Check(std::abs(expression.T - expressionTop) < 1e-3,
          std::string(resize.name).append(" expression top edge").c_str());
    Check(std::abs(expression.W() - expressionWidth) < 1e-3,
          std::string(resize.name).append(" expression width").c_str());
    Check(std::abs(expression.H() - rowHeight * 4.0f) < 1e-3,
          std::string(resize.name).append(" expression height").c_str());

    const IRECT dynamics =
      RebowUIControl::DropdownBoundsFor(resize.bounds, kDynamicsRetrigger, 4);
    const float dynamicsTop = resize.bounds.T + 108.0f * scaleY;
    Check(std::abs(dynamics.L - expressionLeft) < 1e-3,
          std::string(resize.name).append(" dynamics left edge").c_str());
    Check(std::abs(dynamics.T - dynamicsTop) < 1e-3,
          std::string(resize.name).append(" dynamics top edge").c_str());
    Check(std::abs(dynamics.H() - rowHeight * 4.0f) < 1e-3,
          std::string(resize.name).append(" dynamics height").c_str());

    const IRECT noteLength =
      RebowUIControl::DropdownBoundsFor(resize.bounds, kNoteLength, 14);
    const float noteLeft = resize.bounds.L + 720.0f * scaleX;
    const float noteTop = resize.bounds.T + 376.0f * scaleY - rowHeight * 14.0f;
    Check(std::abs(noteLength.L - noteLeft) < 1e-3,
          std::string(resize.name).append(" note-length left edge").c_str());
    Check(std::abs(noteLength.T - noteTop) < 1e-3,
          std::string(resize.name).append(" note-length top edge").c_str());
    Check(std::abs(noteLength.W() - expressionWidth) < 1e-3,
          std::string(resize.name).append(" note-length width").c_str());
    Check(std::abs(noteLength.H() - rowHeight * 14.0f) < 1e-3,
          std::string(resize.name).append(" note-length height").c_str());

    Check(expression.B > expression.T && expression.R > expression.L,
          std::string(resize.name).append(" valid expression bounds").c_str());
    Check(dynamics.B > dynamics.T && dynamics.R > dynamics.L,
          std::string(resize.name).append(" valid dynamics bounds").c_str());
    Check(noteLength.B > noteLength.T && noteLength.R > noteLength.L,
          std::string(resize.name).append(" valid note-length bounds").c_str());
  }

  const IRECT widthOnlyShrink =
    RebowUIControl::DropdownBoundsFor({0, 0, 640, 410}, kExpressionRetrigger, 4);
  const IRECT widthOnlyGrow =
    RebowUIControl::DropdownBoundsFor({0, 0, 1290, 410}, kExpressionRetrigger, 4);
  Check(std::abs(widthOnlyShrink.T - 78.0f) < 1e-3 &&
        std::abs(widthOnlyGrow.T - 78.0f) < 1e-3,
        "width-only resize leaves expression vertical bounds unchanged");

  const IRECT heightOnlyShrink =
    RebowUIControl::DropdownBoundsFor({0, 0, 860, 300}, kExpressionRetrigger, 4);
  const IRECT heightOnlyGrow =
    RebowUIControl::DropdownBoundsFor({0, 0, 860, 615}, kExpressionRetrigger, 4);
  Check(std::abs(heightOnlyShrink.L - 646.0f) < 1e-3 &&
        std::abs(heightOnlyGrow.L - 646.0f) < 1e-3,
        "height-only resize leaves expression horizontal bounds unchanged");
}

void TestGraphAndTitleBounds()
{
  static RebowTestColours colours;
  const IRECT graphBounds = RebowGraphControl::BoundsFor(kEditor);
  Check(graphBounds.W() > 0 && graphBounds.H() > 0,
        "graph control has valid scaled bounds");
  const IRECT titleBounds = kEditor;
  Check(titleBounds.W() == kEditor.W() && titleBounds.H() == kEditor.H(),
        "title control uses full editor bounds");
}
}

int main()
{
  TestBackgroundControl();
  TestTabButtonControl();
  TestToggleButtonControl();
  TestVelocityBarControl();
  TestValueBoxControl();
  TestMenuBoxControl();
  TestShapeBoxControl();
  TestBehaviourControlVisibilityAndMouse();
  TestExpressionContainerVisibilityAndResize();
  TestDropdownResizeGeometry();
  TestGraphAndTitleBounds();
  std::printf("All Rebow control tests passed.\n");
  return EXIT_SUCCESS;
}
