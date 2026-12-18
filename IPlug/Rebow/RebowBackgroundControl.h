#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "IControls.h"
#include "IRebowColours.h"
#include "RebowColors.h"

#if IPLUG_EDITOR
class RebowBackgroundControl final : public iplug::igraphics::IControl
{
public:
  RebowBackgroundControl(const iplug::igraphics::IRECT& bounds,
                         const IRebowColours<iplug::igraphics::IColor>& colours)
  : IControl(bounds)
  , mColours(colours)
  {
    SetIgnoreMouse(true);
  }

  void Draw(iplug::igraphics::IGraphics& graphics) override
  {
    graphics.FillRect(mColours.Background(), mRECT);
  }

private:
  const IRebowColours<iplug::igraphics::IColor>& mColours;
};
#endif
