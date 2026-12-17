#include "RebowEngineTestSupport.h"

#include <cmath>

void TestNoteLength()
{
  RebowTests::Check(std::abs(RebowEngine::NoteLengthSeconds(8, 120.0, 4, 4) - 0.5) < 1e-9,
                    "quarter note uses host tempo");
  RebowTests::Check(std::abs(RebowEngine::NoteLengthSeconds(0, 120.0, 3, 4) - 6.0) < 1e-9,
                    "four bars use the host time signature");
  RebowTests::Check(std::abs(RebowEngine::NoteLengthSeconds(8, 0.0, 4, 4) - 0.5) < 1e-9,
                    "invalid tempo falls back to 120 BPM");
}

void TestSampleAccurateOutputAndPassThrough()
{
  RebowEngine engine;
  RebowEngine::Parameters parameters;
  const auto output = RebowTests::RunBlock(engine, parameters, 600,
                                            {{7, 0x90, 60, 100}});

  RebowTests::Check(output.size() == 13,
                    "note-on produces both CC curves, scheduled ticks, and passes through");
  RebowTests::Check(output[0].offset == 7 && output[0].status == 0xB0 &&
                    output[0].data1 == 11 && output[0].data2 == 20,
                    "expression starts at the configured minimum at the note offset");
  RebowTests::Check(output[1].offset == 7 && output[1].data1 == 1 && output[1].data2 == 20,
                    "dynamics starts at the configured minimum at the note offset");
  RebowTests::Check(output[2].offset == 7 && output[2].status == 0x90 &&
                    output[2].data1 == 60 && output[2].data2 == 100,
                    "incoming note-on is passed through");

  int expressionCCs = 0;
  bool sawTickAtExpectedOffset = false;
  bool sawEndAtExpectedOffset = false;
  for (const auto& event : output)
  {
    if ((event.status & 0xF0) == 0xB0 && event.data1 == 11)
    {
      ++expressionCCs;
      sawTickAtExpectedOffset |= event.offset == 107;
      sawEndAtExpectedOffset |= event.offset == 507 && event.data2 == 20;
    }
  }
  RebowTests::Check(expressionCCs == 6,
                    "expression sends at note-on, four resolution ticks, and envelope end");
  RebowTests::Check(sawTickAtExpectedOffset,
                    "resolution tick preserves sample offset");
  RebowTests::Check(sawEndAtExpectedOffset,
                    "envelope ends at its sample-accurate endpoint");
}
