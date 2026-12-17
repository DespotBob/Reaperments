#include "RebowEngineTestSupport.h"

void TestMuteAndSolo()
{
  for (int mask = 0; mask < 16; ++mask)
  {
    RebowEngine::Parameters parameters;
    parameters.expressionMute = (mask & 1) != 0;
    parameters.expressionSolo = (mask & 2) != 0;
    parameters.dynamicsMute = (mask & 4) != 0;
    parameters.dynamicsSolo = (mask & 8) != 0;
    const bool anySolo = parameters.expressionSolo || parameters.dynamicsSolo;
    const bool expressionOn = !parameters.expressionMute && (!anySolo || parameters.expressionSolo);
    const bool dynamicsOn = !parameters.dynamicsMute && (!anySolo || parameters.dynamicsSolo);

    RebowEngine engine;
    const auto output = RebowTests::RunBlock(engine, parameters, 600,
                                              {{7, 0x92, 60, 100}, {10, 0xB2, 74, 64}});
    int expressionCCs = 0;
    int dynamicsCCs = 0;
    bool notePassed = false;
    bool ccPassed = false;
    for (const auto& event : output)
    {
      expressionCCs += event.status == 0xB2 && event.data1 == 11;
      dynamicsCCs += event.status == 0xB2 && event.data1 == 1;
      notePassed |= event.status == 0x92 && event.data1 == 60;
      ccPassed |= event.status == 0xB2 && event.data1 == 74 && event.data2 == 64;
    }
    RebowTests::Check(expressionCCs == (expressionOn ? 6 : 0),
                      "expression mute and solo gate all generated CCs");
    RebowTests::Check(dynamicsCCs == (dynamicsOn ? 6 : 0),
                      "dynamics mute and solo gate all generated CCs");
    RebowTests::Check(notePassed && ccPassed,
                      "mute and solo preserve incoming MIDI");
  }

  RebowEngine engine;
  RebowEngine::Parameters parameters;
  parameters.expressionMute = true;
  RebowTests::RunBlock(engine, parameters, 60, {{0, 0x90, 60, 100}});
  parameters.expressionMute = false;
  const auto resumed = RebowTests::RunBlock(engine, parameters, 60, {});
  bool sawResumedTick = false;
  for (const auto& event : resumed)
    sawResumedTick |= event.status == 0xB0 && event.data1 == 11 &&
                      event.offset == 40 && event.data2 > 20;
  RebowTests::Check(sawResumedTick,
                    "unmuting resumes the running envelope at its next scheduled tick");
}
