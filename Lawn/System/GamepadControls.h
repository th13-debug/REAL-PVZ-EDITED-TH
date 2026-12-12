#ifndef __GAMEPADCONTROLS_H__
#define __GAMEPADCONTROLS_H__

namespace Sexy
{
	class Graphics;
}

class LawnApp;
class Board;

// Prototype controller support for the lawn, using XInput (Xbox pads, or a Switch Pro pad that is
// exposed as an Xbox pad through Steam Input / BetterJoy).
//
//   Left stick / D-pad  Move the virtual cursor
//   X (and A)           Universal interact: left click anywhere in the game, except placing plants / using the shovel
//   B                   Left click only to place the plant / use the shovel that is in the cursor
//   Y                   Shovel: first press puts the held seed back and takes the shovel, second press puts it away
//   R (right bumper)    Select the next seed packet of the seed bank (wraps around)
//   L (left bumper)     Select the previous seed packet of the seed bank (wraps around)
//
// Everything is turned into the same calls the real mouse makes, so the game logic is untouched.

// Poll the pad. Call once per game tick, before the widgets update (never from inside the update loop).
void GamepadControls_Update(LawnApp* theApp);
// Draw the selected packet marker, with Board space Graphics.
void GamepadControls_Draw(Board* theBoard, Sexy::Graphics* g);
// Draw the virtual cursor. Called by WidgetManager::DrawScreen after every widget, so it is on the top layer.
void GamepadControls_DrawCursor(Sexy::Graphics* g);

#endif
