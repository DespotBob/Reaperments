#include "RebowEngineTestSupport.h"

#include <cmath>

void TestDisplayReflectsPlayedCurves()
{
  RebowEngine engine;
  RebowEngine::Parameters parameters;
  parameters.expressionVelocityToAttackTime = 100;
  parameters.expressionVelocityToAttackShape = 100;
  parameters.expressionMute = true;
  RebowTests::RunBlock(engine, parameters, 150, {{0, 0x93, 60, 40}});
  auto state = engine.GetDisplayState();
  RebowTests::Check(engine.GetLastNoteChannel() == 3,
                    "display selects the most recent note channel");
  RebowTests::Check(std::abs(state[3].expressionVelocity - 40.0 / 127.0) < 1e-9,
                    "display retains note velocity even when output is muted");

  parameters.expressionMute = false;
  parameters.dynamicsRetrigger = 2;
  const auto retriggered = RebowTests::RunBlock(
    engine, parameters, 110, {{0, 0x93, 62, 120}});
  state = engine.GetDisplayState();
  RebowTests::Check(state[3].expressionBlend && state[3].expressionBlendValue > 20.0,
                    "soft retrigger exposes the previous level for the displayed blend");
  RebowTests::Check(std::abs(state[3].expressionVelocity - 120.0 / 127.0) < 1e-9,
                    "retrigger updates the velocity used by the displayed curve");
  const auto spec = RebowEngine::ExpressionOutput(parameters);
  RebowTests::Check(
    std::abs(spec.EvaluateBlended(0.0, state[3].expressionVelocity, 0.5,
                                  state[3].expressionBlend, state[3].expressionBlendValue) -
             state[3].expressionBlendValue) < 1e-9,
    "displayed soft-retrigger curve begins at the actual blend level");
  RebowTests::Check(std::abs(state[3].dynamicsVelocity - 40.0 / 127.0) < 1e-9,
                    "display retains each output's own velocity when retrigger modes differ");
  const int expectedTick = static_cast<int>(std::floor(
    spec.EvaluateBlended(0.1, state[3].expressionVelocity, 0.5,
                         state[3].expressionBlend, state[3].expressionBlendValue) + 0.5));
  bool matchedTick = false;
  for (const auto& event : retriggered)
    matchedTick |= event.offset == 100 && event.status == 0xB3 &&
                   event.data1 == 11 && event.data2 == expectedTick;
  RebowTests::Check(matchedTick,
                    "display curve evaluates to the actual velocity-shaped blended CC");

  parameters.expressionRetrigger = 2;
  RebowTests::RunBlock(engine, parameters, 10, {{0, 0x93, 64, 10}});
  state = engine.GetDisplayState();
  RebowTests::Check(std::abs(state[3].expressionVelocity - 120.0 / 127.0) < 1e-9 &&
                    !state[3].expressionBlend,
                    "ignored retrigger displays the engine's unchanged velocity and blend state");
  RebowTests::RunBlock(engine, parameters, 600, {});
  RebowTests::Check(std::abs(engine.GetDisplayState()[3].expressionVelocity -
                             120.0 / 127.0) < 1e-9,
                    "display retains the last played curve after the envelope finishes");
  engine.Reset();
  RebowTests::Check(engine.GetLastNoteChannel() == -1,
                    "reset clears the last displayed note");
}
