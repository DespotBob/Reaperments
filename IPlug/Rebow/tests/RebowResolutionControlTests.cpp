// Tests for RebowResolutionControl using the headless harness in
// RebowControlTestSupport.h. Mirrors the host lifecycle: construct, attach (delegate set),
// draw repeatedly, re-bounds on resize, and delete (shutdown).

#include "RebowControlTestSupport.h"

#include <cstdio>
#include <cstdlib>
#include <memory>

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

// Builds a control exactly like RebowPlugin::mLayoutFunc does, with a working delegate
// (param registered) and graphics context.
std::unique_ptr<RebowResolutionControl> MakeAttachedControl(SteppedIntParam& param,
                                                            const IRECT& bounds)
{
  static RebowTestColours colours;
  auto control = std::make_unique<RebowResolutionControl>(
    RebowResolutionControl::BoundsFor(bounds), colours);
  control->SetDelegate(control.get());
  control->SetTestParam(0, &param);
  return control;
}

void TestBoundsForMatchesDesignRegion()
{
  const IRECT bounds = RebowResolutionControl::BoundsFor(kEditor);
  // Design region is x=0..330, y=376..398 of the 860x410 design space.
  Check(std::abs(bounds.L - 0.0f) < 1e-4, "bounds start at the editor's left edge");
  Check(std::abs(bounds.T - 376.0f) < 1e-4, "bounds start at design y=376");
  Check(std::abs(bounds.R - 330.0f) < 1e-4, "bounds end at design x=330");
  Check(std::abs(bounds.B - 398.0f) < 1e-4, "bounds end at design y=398");
}

void TestIgnoresMouse()
{
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  Check(control->GetIgnoreMouse(), "the control ignores the mouse; RebowUIControl owns input");
}

void TestDrawsLabelAndTrack()
{
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  IGraphics graphics;
  control->SetValue(param.ToNormalized(10));

  control->Draw(graphics);

  bool sawLabel = false;
  bool sawTrack = false;
  bool sawValueText = false;
  for (const auto& call : graphics.Calls())
  {
    if (call.kind == DrawCall::Kind::DrawText && call.text == "RESOLUTION")
      sawLabel = true;
    if (call.kind == DrawCall::Kind::DrawText && call.text == "10 Hz")
      sawValueText = true;
    if (call.kind == DrawCall::Kind::DrawRect)
      sawTrack = true;
  }
  Check(sawLabel, "draws the RESOLUTION label");
  Check(sawTrack, "draws the slider track outline");
  Check(sawValueText, "draws the current value with its unit");
}

void TestFillFractionTracksValue()
{
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  IGraphics graphics;

  // Value 1 is the minimum: the progress fill has zero width, only the 2px thumb shows.
  control->SetValue(param.ToNormalized(1));
  control->Draw(graphics);
  int fillRects = 0;
  for (const auto& call : graphics.Calls())
    fillRects += call.kind == DrawCall::Kind::FillRect ? 1 : 0;
  Check(fillRects == 3, "minimum value draws a panel, progress fill, and thumb");

  // Value 20 is the maximum: progress spans the full track.
  graphics.ResetCalls();
  control->SetValue(param.ToNormalized(20));
  control->Draw(graphics);
  bool fullProgress = false;
  for (const auto& call : graphics.Calls())
  {
    static RebowTestColours colours;
    if (call.kind == DrawCall::Kind::FillRect && call.color == colours.Text().WithOpacity(0.25f))
      fullProgress = std::abs(call.rect.W() - 200.0f) < 1e-2f;
  }
  Check(fullProgress, "maximum value fills the whole track");
}

void TestResizeUpdatesTargetRect()
{
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  const IRECT resized{0, 0, 1290, 615};  // 1.5x scale, like dragging the editor larger.
  control->SetTargetAndDrawRECTs(RebowResolutionControl::BoundsFor(resized));

  Check(std::abs(control->TargetRECT().T - 564.0f) < 1e-3, "resize scales the top edge");
  Check(std::abs(control->TargetRECT().B - 597.0f) < 1e-3, "resize scales the bottom edge");
}

void TestDrawIsStableAcrossFrames()
{
  // The host draws every frame; repeated draws must not accumulate state or crash.
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  IGraphics graphics;
  control->SetValue(param.ToNormalized(7));

  for (int frame = 0; frame < 120; ++frame)
  {
    graphics.ResetCalls();
    control->Draw(graphics);
    Check(!graphics.Calls().empty(), "every frame issues draw calls");
  }
}

void TestShutdownAfterAttachedDraws()
{
  // Full attach/draw/teardown lifecycle: attach sets the delegate, several frames are
  // drawn (including re-bounds), then the control is deleted without any further draw.
  SteppedIntParam param(1, 20);
  {
    auto control = MakeAttachedControl(param, kEditor);
    IGraphics graphics;
    for (int frame = 0; frame < 10; ++frame)
    {
      graphics.ResetCalls();
      control->Draw(graphics);
    }
    control->SetTargetAndDrawRECTs(RebowResolutionControl::BoundsFor(IRECT{0, 0, 860, 410}));
  }
  Check(true, "deleting an attached, drawn control does not crash");
}

void TestDrawWithoutDelegateIsNullSafe()
{
  // Reproduces the shutdown/teardown hazard: once the host has torn the editor down, the
  // delegate is gone. Raw() must not dereference a null param. NOTE: with the real
  // IControl, GetParam() returns nullptr without a delegate, and Raw() would crash; this
  // test documents the expected behaviour so a guard can be added if needed.
  SteppedIntParam param(1, 20);
  auto control = MakeAttachedControl(param, kEditor);
  IGraphics graphics;
  control->SetValue(param.ToNormalized(10));
  control->ClearTestDelegate();

  // Expect no crash and no draw output rather than a null-deref.
  control->Draw(graphics);
  Check(graphics.Calls().empty(), "draw without a delegate produces nothing instead of crashing");
}
}  // namespace

int main()
{
  TestBoundsForMatchesDesignRegion();
  TestIgnoresMouse();
  TestDrawsLabelAndTrack();
  TestFillFractionTracksValue();
  TestResizeUpdatesTargetRect();
  TestDrawIsStableAcrossFrames();
  TestShutdownAfterAttachedDraws();
  TestDrawWithoutDelegateIsNullSafe();
  std::printf("All RebowResolutionControl tests passed.\n");
  return EXIT_SUCCESS;
}