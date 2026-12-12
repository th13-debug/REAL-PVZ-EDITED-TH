#include <windows.h>
#include <xinput.h>
#include <math.h>

#include "GamepadControls.h"
#include "../Board.h"
#include "../SeedPacket.h"
#include "../CursorObject.h"
#include "../../LawnApp.h"
#include "../../SexyAppFramework/Graphics.h"
#include "../../SexyAppFramework/WidgetManager.h"
#include "../../Sexy.TodLib/TodFoley.h"

#pragma comment(lib, "xinput.lib")

using namespace Sexy;

static const float CURSOR_SPEED = 7.0f;   // game pixels per tick at full stick deflection (~100 ticks per second)
static const float STICK_DEADZONE = 0.24f;

static float sCursorX = 0.0f;
static float sCursorY = 0.0f;
static int sLastMouseX = -1;               // where the mouse was when we last looked, to notice the real mouse moving
static int sLastMouseY = -1;
static LONG sRealX = 0;                      // where the Windows cursor was last tick: if it moves, the real mouse is in use
static LONG sRealY = 0;
static bool sHaveRealPos = false;
static bool sActive = false;               // true while the pad (not the mouse) is driving the cursor
static int sSelectedPacket = -1;           // index in the seed bank, -1 when nothing was selected yet
static WORD sPrevButtons = 0;
static bool sLeftHeld = false;
static bool sRightHeld = false;
static bool sXButtonHeld = false;
static bool sYButtonHeld = false;
static int sPlusButtonPressCount = 0;      // tracks consecutive presses of + button
static int sMinusButtonPressCount = 0;     // tracks consecutive presses of - button

static float ClampF(float v, float lo, float hi)
{
	return v < lo ? lo : (v > hi ? hi : v);
}

// The Home/Guide button is not reported by the public XInputGetState. Windows exports an undocumented
// XInputGetStateEx (ordinal 100) that reports it as button 0x0400, so use that when it is available.
#ifndef XINPUT_GAMEPAD_GUIDE
#define XINPUT_GAMEPAD_GUIDE 0x0400
#endif

typedef DWORD(WINAPI* XInputGetStateExFn)(DWORD, XINPUT_STATE*);

static XInputGetStateExFn GetXInputGetStateEx()
{
	static bool aTried = false;
	static XInputGetStateExFn aFunc = nullptr;
	if (!aTried)
	{
		aTried = true;
		const char* aDlls[] = { "xinput1_4.dll", "xinput1_3.dll" };
		for (int i = 0; i < 2 && aFunc == nullptr; i++)
		{
			HMODULE aModule = LoadLibraryA(aDlls[i]);
			if (aModule != nullptr)
				aFunc = (XInputGetStateExFn)GetProcAddress(aModule, (LPCSTR)100);
		}
	}
	return aFunc;
}

static bool GetPadState(XINPUT_STATE& theState)
{
	XInputGetStateExFn aGetStateEx = GetXInputGetStateEx();
	for (DWORD i = 0; i < XUSER_MAX_COUNT; i++)
	{
		DWORD aResult = aGetStateEx != nullptr ? aGetStateEx(i, &theState) : XInputGetState(i, &theState);
		if (aResult == ERROR_SUCCESS)
			return true;
	}
	return false;
}

static void SelectSeedPacket(LawnApp* theApp, int theDirection)
{
	Board* aBoard = theApp->mBoard;
	if (aBoard->mPaused || theApp->mGameScene != GameScenes::SCENE_PLAYING)
		return;

	// Only swap between packets: don't take over from a shovel, glove, etc. that is in the cursor.
	CursorType aCursorType = aBoard->mCursorObject->mCursorType;
	if (aCursorType != CursorType::CURSOR_TYPE_NORMAL && aCursorType != CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
		return;

	SeedBank* aSeedBank = aBoard->mSeedBank;
	int aNumPackets = aSeedBank->mNumPackets;
	if (aNumPackets <= 0)
		return;

	// Start from the packet held in the cursor (the mouse may have picked it), else from the last selection.
	int aIndex = sSelectedPacket;
	if (aCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
	{
		aIndex = aBoard->mCursorObject->mSeedBankIndex;
		aBoard->RefreshSeedPacketFromCursor();   // put it back so it can be refreshed/picked again
	}

	// Nothing selected yet: "next" starts at the first packet and "previous" at the last one.
	if (aIndex < 0 || aIndex >= aNumPackets)
		aIndex = theDirection > 0 ? -1 : 0;

	for (int i = 0; i < aNumPackets; i++)
	{
		aIndex = (aIndex + theDirection + aNumPackets) % aNumPackets;
		if (aSeedBank->mSeedPackets[aIndex].mPacketType != SeedType::SEED_NONE && aSeedBank->mSeedPackets[aIndex].IsSelectableByKeybind())
			break;
	}

	sSelectedPacket = aIndex;
	// Same call a mouse click on the packet makes: picks the seed up, or buzzes if it can't be used right now.
	aSeedBank->mSeedPackets[aIndex].MouseDown(0, 0, 1);
}

// Y once: put the held seed back (refreshing its packet) and take the shovel. Y again: put the shovel away.
static void ToggleShovel(LawnApp* theApp)
{
	Board* aBoard = theApp->mBoard;
	if (aBoard->mPaused)
		return;

	CursorType aCursorType = aBoard->mCursorObject->mCursorType;
	if (aCursorType == CursorType::CURSOR_TYPE_SHOVEL)
	{
		aBoard->ClearCursor();
		theApp->PlayFoley(FoleyType::FOLEY_DROP);
		return;
	}

	if (!aBoard->mShowShovel)
		return;   // this level has no shovel

	if (aCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
		aBoard->RefreshSeedPacketFromCursor();
	else if (aCursorType != CursorType::CURSOR_TYPE_NORMAL)
		return;   // some other tool is in the cursor

	aBoard->PickUpTool(GameObjectType::OBJECT_TYPE_SHOVEL);
}

// Send a left button press/release to the game window as a real Windows mouse message, so a gamepad click takes
// exactly the same path as a mouse click (event pump -> WidgetManager). Calling WidgetManager::MouseDown/MouseUp
// straight from the frame update is not the same: dialogs such as "Restart level" wait for their confirmation
// inside the click handler and need to be entered from the event loop.
static void PostMouseButton(LawnApp* theApp, bool theDown, int theGameX, int theGameY)
{
	WidgetManager* aWidgetManager = theApp->mWidgetManager;
	const Rect& aDest = aWidgetManager->mMouseDestRect;
	const Rect& aSrc = aWidgetManager->mMouseSourceRect;

	// Inverse of WidgetManager::RemapMouse: game coordinates back to window client coordinates
	int aClientX = theGameX;
	int aClientY = theGameY;
	if (aDest.mWidth != 0 && aDest.mHeight != 0)
	{
		aClientX = (theGameX - aDest.mX) * aSrc.mWidth / aDest.mWidth + aSrc.mX;
		aClientY = (theGameY - aDest.mY) * aSrc.mHeight / aDest.mHeight + aSrc.mY;
	}

	PostMessage(theApp->mHWnd, theDown ? WM_LBUTTONDOWN : WM_LBUTTONUP, theDown ? MK_LBUTTON : 0, MAKELPARAM((short)aClientX, (short)aClientY));
}

void GamepadControls_Update(LawnApp* theApp)
{	XINPUT_STATE aState;
	Board* aBoard = theApp->mBoard;
	if (!GetPadState(aState))
	{
		sPrevButtons = 0;
		sSelectedPacket = -1;
		sLeftHeld = sRightHeld = false;
		sYButtonHeld = false;
		sActive = false;
		sPlusButtonPressCount = 0;
		sMinusButtonPressCount = 0;
		return;
	}

	WORD aButtons = aState.Gamepad.wButtons;
	WORD aPressed = aButtons & ~sPrevButtons;
	WORD aReleased = sPrevButtons & ~aButtons;
	sPrevButtons = aButtons;

	// Left stick, radial dead zone with the remaining range stretched back to 0..1
	float aDX = aState.Gamepad.sThumbLX / 32768.0f;
	float aDY = -aState.Gamepad.sThumbLY / 32768.0f;   // XInput Y is up, the screen's is down
	float aLen = sqrtf(aDX * aDX + aDY * aDY);
	if (aLen < STICK_DEADZONE)
	{
		aDX = aDY = 0.0f;
	}
	else
	{
		float aScale = (aLen - STICK_DEADZONE) / (1.0f - STICK_DEADZONE) / aLen;
		aDX *= aScale;
		aDY *= aScale;
	}
	if (aButtons & XINPUT_GAMEPAD_DPAD_LEFT) aDX -= 1.0f;
	if (aButtons & XINPUT_GAMEPAD_DPAD_RIGHT) aDX += 1.0f;
	if (aButtons & XINPUT_GAMEPAD_DPAD_UP) aDY -= 1.0f;
	if (aButtons & XINPUT_GAMEPAD_DPAD_DOWN) aDY += 1.0f;

	WidgetManager* aWidgetManager = theApp->mWidgetManager;

	// The real mouse moved since we last looked: it takes over again.
	// Judged by the Windows cursor, not by the game's mouse position: the window captures the mouse on a click, and
	// Windows then sends a mouse move with the real cursor position, which must not hand control back to the mouse.
	POINT aRealPos;
	if (GetCursorPos(&aRealPos))
	{
		if (sActive && sHaveRealPos && (aRealPos.x != sRealX || aRealPos.y != sRealY))
			sActive = false;
		sRealX = aRealPos.x;
		sRealY = aRealPos.y;
		sHaveRealPos = true;
	}
	if (!sActive)
	{
		sCursorX = (float)aWidgetManager->mLastMouseX;
		sCursorY = (float)aWidgetManager->mLastMouseY;
		sLastMouseX = aWidgetManager->mLastMouseX;
		sLastMouseY = aWidgetManager->mLastMouseY;
	}

	bool aMoved = aDX != 0.0f || aDY != 0.0f;
	if (aMoved || aPressed != 0)
		sActive = true;
	if (!sActive)
		return;

	if (!theApp->mActive)
		return;

	// Match controls (seed packets, shovel, pause) only apply on the Board with no dialog on top of it.
	// Everything else (moving the cursor, clicking) works on every screen of the game.
	bool aInMatch = aBoard != nullptr && theApp->GetDialogCount() == 0;
	if (!aInMatch)
		sSelectedPacket = -1;

	if (aMoved)
	{
		sCursorX = ClampF(sCursorX + aDX * CURSOR_SPEED, 0.0f, (float)(aWidgetManager->mWidth - 1));
		sCursorY = ClampF(sCursorY + aDY * CURSOR_SPEED, 0.0f, (float)(aWidgetManager->mHeight - 1));
		aWidgetManager->MouseMove((int)sCursorX, (int)sCursorY);
		aWidgetManager->MarkAllDirty();   // redraw so the pointer follows on screens that don't repaint every frame
		sLastMouseX = aWidgetManager->mLastMouseX;
		sLastMouseY = aWidgetManager->mLastMouseY;
	}
	else if (aWidgetManager->mLastMouseX != (int)sCursorX || aWidgetManager->mLastMouseY != (int)sCursorY)
	{
		// Something moved the game's mouse position (e.g. the mouse move Windows sends after a click): put it back
		aWidgetManager->MouseMove((int)sCursorX, (int)sCursorY);
	}

	if (aInMatch && (aPressed & XINPUT_GAMEPAD_RIGHT_SHOULDER))
		SelectSeedPacket(theApp, +1);
	if (aInMatch && (aPressed & XINPUT_GAMEPAD_LEFT_SHOULDER))
		SelectSeedPacket(theApp, -1);

	// Handle + button (START) for speed up
	if (aPressed & XINPUT_GAMEPAD_START)
	{
		sPlusButtonPressCount++;
		if (sPlusButtonPressCount == 1)
		{
			theApp->ToggleFastMo();
		}
		else if (sPlusButtonPressCount >= 2)
		{
			theApp->ToggleFastMo();
			sPlusButtonPressCount = 0;
		}
	}
	if (aReleased & XINPUT_GAMEPAD_START)
	{
		// Reset counter if button is released without double-pressing
		if (sPlusButtonPressCount == 1)
		{
			// Keep the state, don't reset yet
		}
	}

	// Handle - button (BACK) for slow down
	if (aPressed & XINPUT_GAMEPAD_BACK)
	{
		sMinusButtonPressCount++;
		if (sMinusButtonPressCount == 1)
		{
			theApp->ToggleSlowMo();
		}
		else if (sMinusButtonPressCount >= 2)
		{
			theApp->ToggleSlowMo();
			sMinusButtonPressCount = 0;
		}
	}
	if (aReleased & XINPUT_GAMEPAD_BACK)
	{
		// Reset counter if button is released without double-pressing
		if (sMinusButtonPressCount == 1)
		{
			// Keep the state, don't reset yet
		}
	}

	// Handle Home/Guide button for menu
	if (aInMatch && (aPressed & XINPUT_GAMEPAD_GUIDE))
	{
		theApp->DoPauseDialog();
	}

	int aX = (int)sCursorX;
	int aY = (int)sCursorY;

	// Y: toggle shovel on/off. If shovel is held, press again to use it.
	if (aInMatch && (aPressed & XINPUT_GAMEPAD_Y))
	{
		CursorType aCursorType = aBoard->mCursorObject->mCursorType;

		if (aCursorType == CursorType::CURSOR_TYPE_SHOVEL)
		{
			// Shovel is in cursor: prepare to use it
			sYButtonHeld = true;
			aWidgetManager->MouseMove(aX, aY);
			PostMouseButton(theApp, true, aX, aY);
		}
		else
		{
			// Shovel not in cursor: toggle it on/off
			ToggleShovel(theApp);
		}
	}
	if (sYButtonHeld && (aReleased & XINPUT_GAMEPAD_Y))
	{
		PostMouseButton(theApp, false, aX, aY);
		sYButtonHeld = false;
	}

	// A: place plants only. If no plant in cursor, pick the selected seed packet.
	//    Outside a match (menus, dialogs, ...) it is a plain click.
	if (aPressed & XINPUT_GAMEPAD_A)
	{
		if (aInMatch)
		{
			CursorType aCursorType = aBoard->mCursorObject->mCursorType;

			// If cursor is empty (normal), pick the selected seed packet
			if (aCursorType == CursorType::CURSOR_TYPE_NORMAL)
			{
				SelectSeedPacket(theApp, +0);
			}
			else if (aCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
			{
				// Plant is in cursor: place it
				aWidgetManager->MouseMove(aX, aY);
				PostMouseButton(theApp, true, aX, aY);
				sLeftHeld = true;
			}
		}
		/*
		else
		{
			// Outside match: plain click on menus/dialogs
			aWidgetManager->MouseMove(aX, aY);
			PostMouseButton(theApp, true, aX, aY);
			sLeftHeld = true;
		}
		*/
	}
	if (sLeftHeld && (aReleased & XINPUT_GAMEPAD_A))
	{
		PostMouseButton(theApp, false, aX, aY);
		sLeftHeld = false;
	}

	// B: remove the seed/tool in cursor (refresh the seed packet back to seedbank or clear cursor)
	if (aInMatch && (aPressed & XINPUT_GAMEPAD_B))
	{
		CursorType aCursorType = aBoard->mCursorObject->mCursorType;

		if (aCursorType == CursorType::CURSOR_TYPE_PLANT_FROM_BANK)
		{
			// Put the seed back in the seedbank
			aBoard->RefreshSeedPacketFromCursor();
			theApp->PlayFoley(FoleyType::FOLEY_DROP);
		}
		else if (aCursorType != CursorType::CURSOR_TYPE_NORMAL)
		{
			// Clear any other tool from cursor
			aBoard->ClearCursor();
			theApp->PlayFoley(FoleyType::FOLEY_DROP);
		}
	}

	if (aPressed & XINPUT_GAMEPAD_X)
	{
		aWidgetManager->MouseMove(aX, aY);
		PostMouseButton(theApp, true, aX, aY);
		sXButtonHeld = true;
	}
	if (sXButtonHeld && (aReleased & XINPUT_GAMEPAD_X))
	{
		PostMouseButton(theApp, false, aX, aY);
		sXButtonHeld = false;
	}

	sLastMouseX = aWidgetManager->mLastMouseX;
	sLastMouseY = aWidgetManager->mLastMouseY;
}

static void DrawFrame(Graphics* g, int x, int y, int w, int h, int t)
{
	g->FillRect(x, y, w, t);
	g->FillRect(x, y + h - t, w, t);
	g->FillRect(x, y, t, h);
	g->FillRect(x + w - t, y, t, h);
}

void GamepadControls_Draw(Board* theBoard, Graphics* g)
{
	LawnApp* aApp = theBoard->mApp;
	if (!sActive || aApp->GetDialogCount() > 0)
		return;

	// Marker around the selected seed packet
	SeedBank* aSeedBank = theBoard->mSeedBank;
	if (sSelectedPacket >= 0 && sSelectedPacket < aSeedBank->mNumPackets && aApp->mGameScene == GameScenes::SCENE_PLAYING)
	{
		SeedPacket& aPacket = aSeedBank->mSeedPackets[sSelectedPacket];
		if (!aPacket.IsSelectableByKeybind())
			return;

		if (aPacket.mPacketType != SeedType::SEED_NONE)
		{
			int aX = aPacket.mX + aPacket.mOffsetX + 10;
			g->SetColor(Color(255, 230, 0));
			DrawFrame(g, aX, aPacket.mY - 1, aPacket.mWidth - 2, aPacket.mHeight + 1, 2);
		}
	}
}

// Crosshair at the virtual cursor. Called by WidgetManager::DrawScreen after every widget is drawn,
// so it is on the same top layer as the regular cursor (mouse space Graphics).
void GamepadControls_DrawCursor(Graphics* g)
{
	if (!sActive)
		return;

	int aCX = (int)sCursorX;
	int aCY = (int)sCursorY;
	g->SetColor(Color(0, 0, 0));
	g->FillRect(aCX - 11, aCY - 2, 23, 5);
	g->FillRect(aCX - 2, aCY - 11, 5, 23);
	g->SetColor(Color(255, 255, 255));
	g->FillRect(aCX - 10, aCY - 1, 21, 3);
	g->FillRect(aCX - 1, aCY - 10, 3, 21);
}
