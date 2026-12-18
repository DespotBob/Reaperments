#pragma once

#include <algorithm>
#include <cmath>

class RebowOutputParameters
{
public:
  RebowOutputParameters() = default;

  RebowOutputParameters(int cc,
                        int minimum,
                        int maximum,
                        int attackMs,
                        int decayMs,
                        int attackShape,
                        int decayShape,
                        int velocityToAttackShape,
                        int velocityToAttackTime,
                        int retrigger,
                        int blendTimeMs,
                        int blendShape)
  : cc(cc)
  , minimum(minimum)
  , maximum(maximum)
  , attackMs(attackMs)
  , decayMs(decayMs)
  , attackShape(attackShape)
  , decayShape(decayShape)
  , velocityToAttackShape(velocityToAttackShape)
  , velocityToAttackTime(velocityToAttackTime)
  , retrigger(retrigger)
  , blendTimeMs(blendTimeMs)
  , blendShape(blendShape)
  {
  }

  int cc = 11;
  int minimum = 20;
  int maximum = 120;
  int attackMs = 350;
  int decayMs = 750;
  int attackShape = 50;
  int decayShape = 50;
  int velocityToAttackShape = 50;
  int velocityToAttackTime = 0;
  int retrigger = 0;
  int blendTimeMs = 300;
  int blendShape = 50;
  int velocityScaleMode = 0;
  int velocityScaleRatio = 100;

  double AppliedVelocity(double velocity) const
  {
    const double clampedVelocity = std::clamp(velocity, 0.0, 1.0);
    const double ratio = std::clamp(static_cast<double>(velocityScaleRatio), 0.0, 400.0) / 100.0;
    double scaled = clampedVelocity;
    if (velocityScaleMode == 1)
      scaled = std::log1p(clampedVelocity * 9.0) / std::log(10.0);
    else if (velocityScaleMode == 2)
      scaled = std::pow(clampedVelocity, 2.0 - ratio);
    return std::clamp(scaled * (velocityScaleMode == 2 ? 1.0 : ratio), 0.0, 1.0);
  }

  double EffectiveAttack(double velocity, double lengthSeconds) const
  {
    const double clampedVelocity = AppliedVelocity(velocity);
    const double amount = std::clamp(static_cast<double>(velocityToAttackTime), 0.0, 100.0);
    const double attack = attackMs * (1.0 - amount / 100.0 * clampedVelocity);
    return std::clamp(attack, 1.0, std::max(1.0, lengthSeconds * 1000.0));
  }

  double EffectiveAttackShape(double velocity) const
  {
    const double clampedVelocity = AppliedVelocity(velocity);
    return std::clamp(static_cast<double>(attackShape) -
                      (velocityToAttackShape - 50) * clampedVelocity,
                      0.0, 100.0);
  }

  double ShapePower(double shape) const
  {
    const double clampedShape = std::clamp(shape, 0.0, 100.0);
    return std::pow(4.0, (clampedShape - 50.0) / 50.0);
  }

  double Curve(double age, double velocity, double lengthSeconds) const
  {
    age = std::max(0.0, age);
    const double peak = std::min(EffectiveAttack(velocity, lengthSeconds) / 1000.0,
                                 std::max(0.01, lengthSeconds));
    const double fall = std::max(1, decayMs) / 1000.0;
    const auto smooth = [](double value) {
      value = std::clamp(value, 0.0, 1.0);
      return value * value * (3.0 - 2.0 * value);
    };

    if (age <= peak)
      return std::pow(smooth(age / peak), ShapePower(EffectiveAttackShape(velocity)));
    if (age < peak + fall)
      return 1.0 - std::pow(smooth((age - peak) / fall),
                            ShapePower(static_cast<double>(decayShape)));
    return 0.0;
  }

  double Evaluate(double age, double velocity, double lengthSeconds) const
  {
    const int low = std::min(minimum, maximum);
    const int high = std::max(minimum, maximum);
    return low + (high - low) * Curve(age, velocity, lengthSeconds);
  }

  double EvaluateBlended(double age, double velocity, double lengthSeconds,
                         bool blend, double blendValue) const
  {
    const double value = Evaluate(age, velocity, lengthSeconds);
    if (!blend)
      return value;
    const double x = std::clamp(age * 1000.0 / std::max(1, blendTimeMs), 0.0, 1.0);
    const double weight = std::pow(x, ShapePower(blendShape));
    return blendValue * (1.0 - weight) + value * weight;
  }
};
