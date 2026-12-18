#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "RebowOutputParameters.h"

class RebowEngine
{
public:
  struct Parameters
  {
    int expressionCC = 11;
    int expressionMin = 20;
    int expressionMax = 120;
    int dynamicsCC = 1;
    int dynamicsMin = 20;
    int dynamicsMax = 110;
    int expressionAttackMs = 350;
    int expressionDecayMs = 750;
    int noteLength = 8;
    int dynamicsAttackMs = 350;
    int dynamicsDecayMs = 750;
    int expressionRetrigger = 0;
    int dynamicsRetrigger = 0;
    int expressionBlendTimeMs = 300;
    int dynamicsBlendTimeMs = 300;
    int expressionBlendShape = 50;
    int dynamicsBlendShape = 50;
    int expressionAttackShape = 50;
    int expressionDecayShape = 50;
    int dynamicsAttackShape = 50;
    int dynamicsDecayShape = 50;
    int expressionVelocityToAttackShape = 50;
    int dynamicsVelocityToAttackShape = 50;
    int expressionVelocityToAttackTime = 0;
    int dynamicsVelocityToAttackTime = 0;
    int resolutionHz = 10;
    bool expressionMute = false;
    bool expressionSolo = false;
    bool dynamicsMute = false;
    bool dynamicsSolo = false;
    int velocityScaleMode = 0;
    int velocityScaleRatio = 100;
  };

  static RebowOutputParameters ExpressionOutput(const Parameters& parameters)
  {
    RebowOutputParameters output{
      parameters.expressionCC,
      parameters.expressionMin,
      parameters.expressionMax,
      parameters.expressionAttackMs,
      parameters.expressionDecayMs,
      parameters.expressionAttackShape,
      parameters.expressionDecayShape,
      parameters.expressionVelocityToAttackShape,
      parameters.expressionVelocityToAttackTime,
      parameters.expressionRetrigger,
      parameters.expressionBlendTimeMs,
      parameters.expressionBlendShape
    };
    output.velocityScaleMode = parameters.velocityScaleMode;
    output.velocityScaleRatio = parameters.velocityScaleRatio;
    return output;
  }

  static RebowOutputParameters DynamicsOutput(const Parameters& parameters)
  {
    RebowOutputParameters output{
      parameters.dynamicsCC,
      parameters.dynamicsMin,
      parameters.dynamicsMax,
      parameters.dynamicsAttackMs,
      parameters.dynamicsDecayMs,
      parameters.dynamicsAttackShape,
      parameters.dynamicsDecayShape,
      parameters.dynamicsVelocityToAttackShape,
      parameters.dynamicsVelocityToAttackTime,
      parameters.dynamicsRetrigger,
      parameters.dynamicsBlendTimeMs,
      parameters.dynamicsBlendShape
    };
    output.velocityScaleMode = parameters.velocityScaleMode;
    output.velocityScaleRatio = parameters.velocityScaleRatio;
    return output;
  }

  struct MidiEvent
  {
    int offset = 0;
    std::uint8_t status = 0;
    std::uint8_t data1 = 0;
    std::uint8_t data2 = 0;
  };

  struct DisplayChannel
  {
    bool active = false;
    double age = 0.0;
    bool expressionActive = false;
    bool dynamicsActive = false;
    double expressionAge = 0.0;
    double dynamicsAge = 0.0;
    double expression = 0.0;
    double dynamics = 0.0;
    double expressionVelocity = 0.0;
    double dynamicsVelocity = 0.0;
    bool expressionBlend = false;
    bool dynamicsBlend = false;
    double expressionBlendValue = 0.0;
    double dynamicsBlendValue = 0.0;
  };

  using DisplayState = std::array<DisplayChannel, 16>;

  DisplayState GetDisplayState() const
  {
    DisplayState state{};
    for (std::size_t channel = 0; channel < state.size(); ++channel)
    {
      state[channel].active = mChannels[channel].outputs[0].active ||
                              mChannels[channel].outputs[1].active;
      state[channel].expressionActive = mChannels[channel].outputs[0].active;
      state[channel].dynamicsActive = mChannels[channel].outputs[1].active;
      state[channel].age = mChannels[channel].outputs[0].age;
      state[channel].expressionAge = mChannels[channel].outputs[0].age;
      state[channel].dynamicsAge = mChannels[channel].outputs[1].age;
      state[channel].expression = mChannels[channel].outputs[0].current;
      state[channel].dynamics = mChannels[channel].outputs[1].current;
      state[channel].expressionVelocity = mChannels[channel].outputs[0].velocity;
      state[channel].dynamicsVelocity = mChannels[channel].outputs[1].velocity;
      state[channel].expressionBlend = mChannels[channel].outputs[0].blend;
      state[channel].dynamicsBlend = mChannels[channel].outputs[1].blend;
      state[channel].expressionBlendValue = mChannels[channel].outputs[0].blendValue;
      state[channel].dynamicsBlendValue = mChannels[channel].outputs[1].blendValue;
    }
    return state;
  }

  int GetLastNoteChannel() const { return mLastNoteChannel; }

  void Reset()
  {
    mChannels = {};
    mLastNoteChannel = -1;
  }

  static double NoteLengthSeconds(int noteLength, double tempo, int numerator, int denominator)
  {
    const double barBeats = denominator > 0 ? numerator * 4.0 / denominator : 4.0;
    static constexpr std::array<double, 14> beatCounts = {
      0.0, 0.0, 0.0, 0.0, 3.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0,
      0.75, 0.5, 1.0 / 3.0, 0.25
    };

    noteLength = Clamp(noteLength, 0, 13);
    const double beats = noteLength <= 3
      ? barBeats * (4 - noteLength)
      : beatCounts[static_cast<std::size_t>(noteLength)];
    const double bpm = tempo > 0.0 ? tempo : 120.0;
    return std::max(0.01, beats * 60.0 / bpm);
  }

  void ProcessBlock(const Parameters& parameters,
                    double tempo,
                    int numerator,
                    int denominator,
                    double sampleRate,
                    int sampleCount,
                    const std::vector<MidiEvent>& input,
                    std::vector<MidiEvent>& output)
  {
    output.clear();
    if (sampleCount <= 0)
    {
      output.insert(output.end(), input.begin(), input.end());
      return;
    }

    mSampleRate = std::max(1.0, sampleRate);
    mSampleCount = sampleCount;
    mLengthSeconds = NoteLengthSeconds(parameters.noteLength, tempo, numerator, denominator);
    int cursor = 0;

    for (const MidiEvent& message : input)
    {
      const int offset = Clamp(message.offset, cursor, sampleCount - 1);
      AdvanceEnvelopes(cursor, offset, parameters, output);
      cursor = offset;

      const int status = message.status & 0xF0;
      const int channel = message.status & 0x0F;

      if (status == 0x90 && message.data2 > 0)
      {
        mLastNoteChannel = channel;
        Channel& state = mChannels[static_cast<std::size_t>(channel)];
        const std::array<RebowOutputParameters, 2> outputs{
          ExpressionOutput(parameters),
          DynamicsOutput(parameters)
        };
        const bool hadHeldKey = state.heldNoteCount > 0;
        const int note = Clamp(message.data1, 0, 127);
        if (!state.heldNotes[note])
        {
          state.heldNotes[note] = true;
          state.heldNoteCount++;
        }

        std::array<bool, 2> sendAtNote{};
        for (std::size_t index = 0; index < outputs.size(); ++index)
        {
          OutputState& outputState = state.outputs[index];
          if (!outputState.active)
          {
            outputState.active = true;
            outputState.age = 0.0;
            outputState.velocity = message.data2 / 127.0;
            outputState.nextTick = 1.0 / std::max(1, parameters.resolutionHz);
            outputState.blend = false;
            sendAtNote[index] = true;
          }
          else if (!hadHeldKey)
          {
            outputState.age = 0.0;
            outputState.velocity = message.data2 / 127.0;
            outputState.nextTick = 1.0 / std::max(1, parameters.resolutionHz);
            outputState.blend = false;
            sendAtNote[index] = true;
          }
          else if (outputs[index].retrigger == 0)
          {
            outputState.blend = true;
            outputState.blendValue = outputState.current;
            outputState.age = 0.0;
            outputState.velocity = message.data2 / 127.0;
            outputState.nextTick = 1.0 / std::max(1, parameters.resolutionHz);
            sendAtNote[index] = true;
          }
          else if (outputs[index].retrigger == 1)
          {
            outputState.blend = false;
            outputState.age = 0.0;
            outputState.velocity = message.data2 / 127.0;
            outputState.nextTick = 1.0 / std::max(1, parameters.resolutionHz);
            sendAtNote[index] = true;
          }
          else if (outputs[index].retrigger == 2)
          {
            outputState.blend = false;
            outputState.age = outputState.age;
          }
          else if (outputs[index].retrigger == 3)
          {
            outputState.blend = false;
          }
        }

        for (std::size_t index = 0; index < sendAtNote.size(); ++index)
        {
          if (sendAtNote[index])
            SendOutputLevels(offset, channel, index,
                             state.outputs[index].age, parameters, output);
        }
      }

      if (status == 0x80 || (status == 0x90 && message.data2 == 0))
      {
        Channel& state = mChannels[static_cast<std::size_t>(channel)];
        const int note = Clamp(message.data1, 0, 127);
        if (state.heldNotes[note])
        {
          state.heldNotes[note] = false;
          state.heldNoteCount = std::max(0, state.heldNoteCount - 1);
        }
      }

      output.push_back(message);
    }

    AdvanceEnvelopes(cursor, sampleCount, parameters, output);
  }

private:
  struct OutputState
  {
    bool active = false;
    bool blend = false;
    double age = 0.0;
    double velocity = 0.0;
    double nextTick = 0.0;
    double blendValue = 0.0;
    double current = 0.0;
  };

  struct Channel
  {
    std::array<OutputState, 2> outputs{};
    std::array<bool, 128> heldNotes{};
    int heldNoteCount = 0;
  };

  static int Clamp(int value, int minimum, int maximum)
  {
    return std::max(minimum, std::min(maximum, value));
  }

  static double Clamp(double value, double minimum, double maximum)
  {
    return std::max(minimum, std::min(maximum, value));
  }

  void TickOutputSends(int channel,
                       std::size_t outputIndex,
                       int fromOffset,
                       double age,
                       double span,
                       const Parameters& parameters,
                       std::vector<MidiEvent>& output)
  {
    Channel& channelState = mChannels[static_cast<std::size_t>(channel)];
    OutputState& state = channelState.outputs[outputIndex];
    if (!state.active)
      return;

    const double interval = 1.0 / std::max(1, parameters.resolutionHz);
    double tick = std::max(state.nextTick, age);
    while (tick <= age + span && tick < mLengthSeconds)
    {
      const int offset = fromOffset + static_cast<int>(std::floor((tick - age) * mSampleRate));
      SendOutputLevels(Clamp(offset, 0, mSampleCount - 1), channel, outputIndex, tick,
                       parameters, output);
      tick += interval;
    }
    state.nextTick = tick;
  }

  void AdvanceEnvelopes(int fromOffset,
                       int toOffset,
                       const Parameters& parameters,
                       std::vector<MidiEvent>& output)
  {
    const double delta = std::max(0, toOffset - fromOffset) / mSampleRate;
    for (int channel = 0; channel < 16; ++channel)
    {
      Channel& state = mChannels[static_cast<std::size_t>(channel)];
      for (std::size_t index = 0; index < state.outputs.size(); ++index)
      {
        OutputState& outputState = state.outputs[index];
        if (!outputState.active)
          continue;

        const double remaining = mLengthSeconds - outputState.age;
        if (delta >= remaining)
        {
          TickOutputSends(channel, index, fromOffset, outputState.age, remaining,
                          parameters, output);
          int finishOffset = fromOffset + static_cast<int>(std::ceil(remaining * mSampleRate));
          finishOffset = std::max(fromOffset, std::min(toOffset, std::min(mSampleCount - 1, finishOffset)));
          SendOutputLevels(finishOffset, channel, index, 1000000000.0, parameters, output);
          outputState.active = false;
          outputState.age = 0.0;
        }
        else
        {
          TickOutputSends(channel, index, fromOffset, outputState.age, delta,
                          parameters, output);
          outputState.age += delta;
        }
      }
    }
  }

  void SendLevels(int offset,
                  int channel,
                  const Parameters& parameters,
                  std::vector<MidiEvent>& output)
  {
    for (std::size_t index = 0; index < 2; ++index)
      SendOutputLevels(offset, channel, index, mChannels[static_cast<std::size_t>(channel)].outputs[index].age,
                       parameters, output);
  }

  void SendOutputLevels(int offset,
                        int channel,
                        std::size_t outputIndex,
                        double age,
                        const Parameters& parameters,
                        std::vector<MidiEvent>& output)
  {
    Channel& channelState = mChannels[static_cast<std::size_t>(channel)];
    OutputState& state = channelState.outputs[outputIndex];
    const RebowOutputParameters spec = outputIndex == 0
      ? ExpressionOutput(parameters)
      : DynamicsOutput(parameters);

    const double value = spec.EvaluateBlended(age, state.velocity, mLengthSeconds,
                                              state.blend, state.blendValue);
    state.current = value;
    const bool muted = outputIndex == 0 ? parameters.expressionMute : parameters.dynamicsMute;
    const bool solo = outputIndex == 0 ? parameters.expressionSolo : parameters.dynamicsSolo;
    if (!muted && (!(parameters.expressionSolo || parameters.dynamicsSolo) || solo))
      output.push_back({offset, static_cast<std::uint8_t>(0xB0 | channel),
                        static_cast<std::uint8_t>(Clamp(spec.cc, 0, 127)),
                        static_cast<std::uint8_t>(Clamp(static_cast<int>(std::floor(value + 0.5)), 0, 127))});
  }

  std::array<Channel, 16> mChannels{};
  double mSampleRate = 44100.0;
  double mLengthSeconds = 0.5;
  int mSampleCount = 0;
  int mLastNoteChannel = -1;
};
