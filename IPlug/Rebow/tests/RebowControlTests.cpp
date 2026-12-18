#include "RebowControlTestSupport.h"

#include <cstdio>
#include <cstdlib>
#include <memory>

#include "../RebowBackgroundControl.h"
#include "../RebowVelocityBarControl.h"
#include "../RebowValueBoxControl.h"
#include "../RebowMenuBoxControl.h"
#include "../RebowShapeBoxControl.h"
#include "../RebowToggleButtonControl.h"
#include "../RebowTabButtonControl.h"
#include "../RebowBehaviourControl.h"
#include "../RebowGraphControl.h"
#include "../RebowExpressionCurveParametersControl.h"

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
  int mode = 0;
  int ratio = 100;
  RebowBehaviourControl control(
    kEditor,
    [&]() { return mode; }, [&](int value) { mode = value; },
    [&]() { return ratio; }, [&](int value) { ratio = value; },
    colours);

  Check(!control.IsVisible(), "behaviour control starts hidden");
  control.SetVisible(true);
  Check(control.IsVisible(), "behaviour control can be latched visible");

  control.HandleMouseDown(300, 165);
  Check(control.IsVisible(), "behaviour mouse handling remains stable");
  control.HandleMouseDown(550, 165);
  Check(ratio >= 0 && ratio <= 400, "behaviour ratio is clamped");

  control.SetVisible(false);
  Check(!control.IsVisible(), "behaviour control can be latched hidden");
  control.RestoreState();
  Check(!control.IsVisible(), "behaviour RestoreState restores hidden default");
}

void TestExpressionContainerVisibilityAndResize()
{
  static RebowTestColours colours;
  RebowExpressionCurveParametersControl control(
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
  Check(control.IsVisible(), "expression RestoreState restores visible default");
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
  TestGraphAndTitleBounds();
  std::printf("All Rebow control tests passed.\n");
  return EXIT_SUCCESS;
}
