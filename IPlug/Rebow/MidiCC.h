#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

// Value object describing a standard MIDI CC.
struct MidiCCInfo
{
  std::string Name;
  std::string ShortName;
  std::uint8_t CC;
};

// Standard MIDI CC names and descriptions, indexed by CC number (0-127).
class MidiCC
{
public:
  static const MidiCCInfo& Info(std::uint8_t cc)
  {
    return Table()[std::clamp(cc, std::uint8_t{0}, std::uint8_t{127})];
  }

  static const std::string& Name(std::uint8_t cc)
  {
    return Info(cc).Name;
  }

  static const std::string& ShortName(std::uint8_t cc)
  {
    return Info(cc).ShortName;
  }

  static std::string Description(std::uint8_t cc)
  {
    return std::string("Select the MIDI CC number to send: ") + Name(cc);
  }

private:
  static const std::array<MidiCCInfo, 128>& Table()
  {
    static const std::array<MidiCCInfo, 128> table{{
      {"Bank Select (MSB)", "Bank", 0},
      {"Modulation Wheel", "Mod", 1},
      {"Breath Controller", "Breath", 2},
      {"Undefined", "Undefined", 3},
      {"Foot Controller", "Foot", 4},
      {"Portamento Time", "Porta Time", 5},
      {"Data Entry (MSB)", "Data Entry", 6},
      {"Channel Volume", "Volume", 7},
      {"Balance", "Balance", 8},
      {"Undefined", "Undefined", 9},
      {"Pan (MSB)", "Pan", 10},
      {"Expression Controller", "Expr", 11},
      {"Effect Controller 1", "FX 1", 12},
      {"Effect Controller 2", "FX 2", 13},
      {"Undefined", "Undefined", 14},
      {"Undefined", "Undefined", 15},
      {"General Purpose 1", "GP1", 16},
      {"General Purpose 2", "GP2", 17},
      {"General Purpose 3", "GP3", 18},
      {"General Purpose 4", "GP4", 19},
      {"Undefined", "Undefined", 20},
      {"Undefined", "Undefined", 21},
      {"Undefined", "Undefined", 22},
      {"Undefined", "Undefined", 23},
      {"Undefined", "Undefined", 24},
      {"Undefined", "Undefined", 25},
      {"Undefined", "Undefined", 26},
      {"Undefined", "Undefined", 27},
      {"Undefined", "Undefined", 28},
      {"Undefined", "Undefined", 29},
      {"Undefined", "Undefined", 30},
      {"Undefined", "Undefined", 31},
      {"Bank Select (LSB)", "Bank LSB", 32},
      {"Modulation Wheel (LSB)", "Mod LSB", 33},
      {"Breath Controller (LSB)", "Breath LSB", 34},
      {"Undefined", "Undefined", 35},
      {"Foot Controller (LSB)", "Foot LSB", 36},
      {"Portamento Time (LSB)", "Porta Time LSB", 37},
      {"Data Entry (LSB)", "Data Entry LSB", 38},
      {"Channel Volume (LSB)", "Volume LSB", 39},
      {"Balance (LSB)", "Balance LSB", 40},
      {"Undefined", "Undefined", 41},
      {"Pan (LSB)", "Pan LSB", 42},
      {"Expression Controller (LSB)", "Expr LSB", 43},
      {"Effect Controller 1 (LSB)", "FX 1 LSB", 44},
      {"Effect Controller 2 (LSB)", "FX 2 LSB", 45},
      {"Undefined", "Undefined", 46},
      {"Undefined", "Undefined", 47},
      {"General Purpose 1 (LSB)", "GP1 LSB", 48},
      {"General Purpose 2 (LSB)", "GP2 LSB", 49},
      {"General Purpose 3 (LSB)", "GP3 LSB", 50},
      {"General Purpose 4 (LSB)", "GP4 LSB", 51},
      {"Undefined", "Undefined", 52},
      {"Undefined", "Undefined", 53},
      {"Undefined", "Undefined", 54},
      {"Undefined", "Undefined", 55},
      {"Undefined", "Undefined", 56},
      {"Undefined", "Undefined", 57},
      {"Undefined", "Undefined", 58},
      {"Undefined", "Undefined", 59},
      {"Undefined", "Undefined", 60},
      {"Undefined", "Undefined", 61},
      {"Undefined", "Undefined", 62},
      {"Undefined", "Undefined", 63},
      {"Sustain Pedal", "Sustain", 64},
      {"Portamento Switch", "Porta Sw", 65},
      {"Sostenuto", "Sost", 66},
      {"Soft Pedal", "Soft", 67},
      {"Legato Footswitch", "Legato", 68},
      {"Hold 2", "Hold 2", 69},
      {"Sound Variation", "Sound Var", 70},
      {"Timbre / Harmonic Intensity", "Timbre", 71},
      {"Release Time", "Release", 72},
      {"Attack Time", "Attack", 73},
      {"Brightness (Filter Cutoff)", "Brightness", 74},
      {"Decay Time", "Decay", 75},
      {"Vibrato Rate", "Vib Rate", 76},
      {"Vibrato Depth", "Vib Depth", 77},
      {"Vibrato Delay", "Vib Delay", 78},
      {"Undefined", "Undefined", 79},
      {"General Purpose 5", "GP5", 80},
      {"General Purpose 6", "GP6", 81},
      {"General Purpose 7", "GP7", 82},
      {"General Purpose 8", "GP8", 83},
      {"Portamento Control", "Porta Ctrl", 84},
      {"Undefined", "Undefined", 85},
      {"Undefined", "Undefined", 86},
      {"Undefined", "Undefined", 87},
      {"High-Resolution Velocity Prefix", "Hi-Res Vel", 88},
      {"Undefined", "Undefined", 89},
      {"Undefined", "Undefined", 90},
      {"Reverb Depth", "Reverb", 91},
      {"Tremolo Depth", "Tremolo", 92},
      {"Chorus Depth", "Chorus", 93},
      {"Detune Depth", "Detune", 94},
      {"Phaser Depth", "Phaser", 95},
      {"Data Increment", "Data Inc", 96},
      {"Data Decrement", "Data Dec", 97},
      {"NRPN (LSB)", "NRPN LSB", 98},
      {"NRPN (MSB)", "NRPN MSB", 99},
      {"RPN (LSB)", "RPN LSB", 100},
      {"RPN (MSB)", "RPN MSB", 101},
      {"Undefined", "Undefined", 102},
      {"Undefined", "Undefined", 103},
      {"Undefined", "Undefined", 104},
      {"Undefined", "Undefined", 105},
      {"Undefined", "Undefined", 106},
      {"Undefined", "Undefined", 107},
      {"Undefined", "Undefined", 108},
      {"Undefined", "Undefined", 109},
      {"Undefined", "Undefined", 110},
      {"Undefined", "Undefined", 111},
      {"Undefined", "Undefined", 112},
      {"Undefined", "Undefined", 113},
      {"Undefined", "Undefined", 114},
      {"Undefined", "Undefined", 115},
      {"Undefined", "Undefined", 116},
      {"Undefined", "Undefined", 117},
      {"Undefined", "Undefined", 118},
      {"Undefined", "Undefined", 119},
      {"All Sound Off", "All Snd Off", 120},
      {"Reset All Controllers", "Reset All", 121},
      {"Local Control On/Off", "Local Ctrl", 122},
      {"All Notes Off", "All Notes", 123},
      {"Omni Mode Off", "Omni Off", 124},
      {"Omni Mode On", "Omni On", 125},
      {"Mono Mode", "Mono", 126},
      {"Poly Mode", "Poly", 127}
    }};
    return table;
  }
};