#include "RebowEngineTestSupport.h"

#include <cmath>

void TestVelocityShortensAttack()
{
  RebowEngine::Parameters parameters;
  parameters.expressionAttackMs = 200;
  parameters.expressionVelocityToAttackTime = 100;
  parameters.resolutionHz = 20;

  RebowEngine softHit;
  const auto softOutput = RebowTests::RunBlock(softHit, parameters, 60,
                                                {{0, 0x90, 60, 1}});
  RebowEngine hardHit;
  const auto hardOutput = RebowTests::RunBlock(hardHit, parameters, 60,
                                                {{0, 0x90, 60, 127}});

  int softAtTick = -1;
  int hardAtTick = -1;
  for (const auto& event : softOutput)
    if (event.offset == 50 && event.status == 0xB0 && event.data1 == 11)
      softAtTick = event.data2;
  for (const auto& event : hardOutput)
    if (event.offset == 50 && event.status == 0xB0 && event.data1 == 11)
      hardAtTick = event.data2;

  RebowTests::Check(softAtTick >= 0 && hardAtTick > softAtTick,
                    "higher note velocity shortens the attack when configured");
}

void TestOutputParametersClass()
{
  RebowOutputParameters output(12, 30, 100, 200, 400, 50, 50, 50, 100, 0, 300, 50);
  RebowTests::Check(std::abs(output.EffectiveAttack(0.0, 1.0) - 200.0) < 1e-9,
                    "output parameters preserve a full attack for soft velocity");
  RebowTests::Check(output.EffectiveAttack(1.0, 1.0) == 1.0,
                    "output parameters apply velocity to the attack time");
  RebowTests::Check(std::abs(output.Evaluate(0.0, 1.0, 1.0) - 30.0) < 1e-9,
                    "output parameters evaluate the configured minimum at age zero");
}

void TestBehaviorVelocityScaling()
{
  RebowOutputParameters output(11, 20, 120, 400, 500, 50, 50, 100, 100, 0, 300, 50);

  output.velocityScaleMode = 0;
  output.velocityScaleRatio = 100;
  const double factorVelocity = output.AppliedVelocity(0.5);
  RebowTests::Check(std::abs(factorVelocity - 0.5) < 1e-9,
                    "factor scaling preserves linear velocity at 100 percent");

  output.velocityScaleRatio = 400;
  RebowTests::Check(output.AppliedVelocity(0.5) >= 0.99,
                    "factor scaling applies the configured ratio");

  output.velocityScaleMode = 1;
  output.velocityScaleRatio = 100;
  const double logVelocity = output.AppliedVelocity(0.5);
  RebowTests::Check(logVelocity > 0.5,
                    "log scaling makes lower velocities have more effect");

  output.velocityScaleMode = 2;
  output.velocityScaleRatio = 100;
  RebowTests::Check(std::abs(output.AppliedVelocity(0.5) - 0.5) < 1e-9,
                    "exp scaling preserves linear velocity at 100 percent");

  output.velocityScaleRatio = 400;
  RebowTests::Check(output.AppliedVelocity(0.5) >= 0.99,
                    "exp ratio applies the configured maximum");

  RebowEngine::Parameters parameters;
  parameters.expressionAttackMs = 400;
  parameters.expressionVelocityToAttackTime = 100;
  parameters.velocityScaleMode = 0;
  parameters.velocityScaleRatio = 100;
  const RebowOutputParameters engineOutput = RebowEngine::ExpressionOutput(parameters);
  RebowTests::Check(engineOutput.EffectiveAttack(0.5, 1.0) == 200.0,
                    "behavior scaling reaches both engine velocity time and shape");
}
