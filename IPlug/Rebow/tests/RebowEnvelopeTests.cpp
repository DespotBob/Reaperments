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
