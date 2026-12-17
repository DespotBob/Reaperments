#include "RebowEngineTestSupport.h"

#include <vector>

void TestRetriggerModes()
{
  const std::vector<RebowEngine::MidiEvent> twoNotes = {
    {0, 0x90, 60, 100},
    {50, 0x90, 62, 100}
  };

  RebowEngine::Parameters parameters;
  RebowEngine soft;
  const auto softOutput = RebowTests::RunBlock(soft, parameters, 80, twoNotes);
  RebowTests::Check(softOutput.size() == 6,
                    "soft retrigger outputs a new CC pair and passes through both notes");
  RebowTests::Check(softOutput[3].data1 == 11 && softOutput[4].data1 == 1,
                    "soft retrigger emits the new curve at the retrigger offset");
  RebowTests::Check(softOutput[3].data2 == 20 && softOutput[4].data2 == 20,
                    "soft retrigger begins at the previous output level");

  parameters.expressionRetrigger = 1;
  parameters.dynamicsRetrigger = 1;
  RebowEngine hard;
  const auto hardOutput = RebowTests::RunBlock(hard, parameters, 80, twoNotes);
  RebowTests::Check(hardOutput[3].offset == 50 && hardOutput[3].data1 == 11 &&
                    hardOutput[3].data2 == 20,
                    "hard retrigger restarts the expression curve at its minimum");

  parameters.expressionRetrigger = 2;
  parameters.dynamicsRetrigger = 2;
  RebowEngine ignore;
  const auto ignoreOutput = RebowTests::RunBlock(ignore, parameters, 80, twoNotes);
  RebowTests::Check(ignoreOutput.size() == 4,
                    "ignore retrigger passes the new note without starting another curve");
  RebowTests::Check(ignoreOutput.back().status == 0x90 && ignoreOutput.back().data1 == 62,
                    "ignored retrigger note still passes through");
}

void TestIndependentRetriggerModes()
{
  const std::vector<RebowEngine::MidiEvent> twoNotes = {
    {0, 0x90, 60, 100},
    {50, 0x90, 62, 100}
  };

  RebowEngine::Parameters parameters;
  parameters.expressionRetrigger = 2;
  parameters.dynamicsRetrigger = 1;

  RebowEngine engine;
  const auto output = RebowTests::RunBlock(engine, parameters, 80, twoNotes);

  bool sawExpressionAtRetrigger = false;
  bool sawDynamicsAtRetrigger = false;
  for (const auto& event : output)
  {
    if (event.offset == 50 && (event.status & 0xF0) == 0xB0)
    {
      sawExpressionAtRetrigger |= event.data1 == 11;
      sawDynamicsAtRetrigger |= event.data1 == 1;
    }
  }
  RebowTests::Check(!sawExpressionAtRetrigger,
                    "expression ignore does not emit an expression CC at retrigger");
  RebowTests::Check(sawDynamicsAtRetrigger,
                    "dynamics hard retrigger emits a dynamics CC independently");
}

void TestLegatoRetriggerModes()
{
  const std::vector<RebowEngine::MidiEvent> heldKeys = {
    {0, 0x90, 60, 100},
    {50, 0x90, 62, 100}
  };

  RebowEngine::Parameters parameters;
  parameters.expressionRetrigger = 3;
  parameters.dynamicsRetrigger = 3;

  RebowEngine engine;
  const auto output = RebowTests::RunBlock(engine, parameters, 80, heldKeys);

  RebowTests::Check(output.size() == 4,
                    "legato retrigger emits no new pair when a held key is replaced");
  for (const auto& event : output)
  {
    if (event.offset == 50)
      RebowTests::Check(event.status == 0x90,
                        "legato retrigger passes the new note but preserves both output ages");
  }

  const std::vector<RebowEngine::MidiEvent> firstAfterGap = {
    {0, 0x90, 60, 100},
    {20, 0x80, 60, 0},
    {50, 0x90, 62, 100}
  };
  RebowEngine firstAfterGapEngine;
  const auto firstAfterGapOutput =
    RebowTests::RunBlock(firstAfterGapEngine, parameters, 80, firstAfterGap);
  RebowTests::Check(firstAfterGapOutput.size() == 7,
                    "legato after no held keys behaves like soft retrigger");
}
