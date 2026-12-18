#pragma once

template<typename TColour>
class IRebowColours
{
public:
  virtual ~IRebowColours() = default;

  virtual const TColour& Background() const = 0;
  virtual const TColour& Panel() const = 0;
  virtual const TColour& Grid() const = 0;
  virtual const TColour& Border() const = 0;
  virtual const TColour& Text() const = 0;
  virtual const TColour& Muted() const = 0;
  virtual const TColour& MutedDark() const = 0;
  virtual const TColour& Expression() const = 0;
  virtual const TColour& Dynamics() const = 0;
};
