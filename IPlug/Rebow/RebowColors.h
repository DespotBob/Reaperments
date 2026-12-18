#pragma once

#include "IControls.h"
#include "IRebowColours.h"

// Rebow UI palette.
class Colours
{
public:
  static inline const iplug::igraphics::IColor Background{255, 20, 23, 26};
  static inline const iplug::igraphics::IColor Panel{255, 9, 10, 13};
  static inline const iplug::igraphics::IColor Grid{178, 64, 69, 77};
  static inline const iplug::igraphics::IColor Border{255, 140, 145, 153};
  static inline const iplug::igraphics::IColor Text{255, 240, 242, 247};
  static inline const iplug::igraphics::IColor Muted{255, 140, 145, 153};
  static inline const iplug::igraphics::IColor MutedDark{255, 184, 188, 199};
  static inline const iplug::igraphics::IColor Expression{255, 77, 209, 189};
  static inline const iplug::igraphics::IColor Dynamics{255, 255, 161, 77};
};

class RebowColours final : public IRebowColours<iplug::igraphics::IColor>
{
public:
  RebowColours()
  : mBackground{255, 20, 23, 26}
  , mPanel{255, 9, 10, 13}
  , mGrid{178, 64, 69, 77}
  , mBorder{255, 140, 145, 153}
  , mText{255, 240, 242, 247}
  , mMuted{255, 140, 145, 153}
  , mMutedDark{255, 184, 188, 199}
  , mExpression{255, 77, 209, 189}
  , mDynamics{255, 255, 161, 77}
  {
  }

  const iplug::igraphics::IColor& Background() const override { return mBackground; }
  const iplug::igraphics::IColor& Panel() const override { return mPanel; }
  const iplug::igraphics::IColor& Grid() const override { return mGrid; }
  const iplug::igraphics::IColor& Border() const override { return mBorder; }
  const iplug::igraphics::IColor& Text() const override { return mText; }
  const iplug::igraphics::IColor& Muted() const override { return mMuted; }
  const iplug::igraphics::IColor& MutedDark() const override { return mMutedDark; }
  const iplug::igraphics::IColor& Expression() const override { return mExpression; }
  const iplug::igraphics::IColor& Dynamics() const override { return mDynamics; }

private:
  iplug::igraphics::IColor mBackground;
  iplug::igraphics::IColor mPanel;
  iplug::igraphics::IColor mGrid;
  iplug::igraphics::IColor mBorder;
  iplug::igraphics::IColor mText;
  iplug::igraphics::IColor mMuted;
  iplug::igraphics::IColor mMutedDark;
  iplug::igraphics::IColor mExpression;
  iplug::igraphics::IColor mDynamics;
};