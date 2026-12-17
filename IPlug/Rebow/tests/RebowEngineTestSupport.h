#pragma once

#include "../RebowEngine.h"

#include <cstdlib>
#include <iostream>
#include <vector>

namespace RebowTests
{
inline void Check(bool condition, const char* message)
{
  if (!condition)
  {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(EXIT_FAILURE);
  }
}

inline std::vector<RebowEngine::MidiEvent> RunBlock(
  RebowEngine& engine,
  const RebowEngine::Parameters& parameters,
  int samples,
  const std::vector<RebowEngine::MidiEvent>& input)
{
  std::vector<RebowEngine::MidiEvent> output;
  engine.ProcessBlock(parameters, 120.0, 4, 4, 1000.0, samples, input, output);
  return output;
}
}
