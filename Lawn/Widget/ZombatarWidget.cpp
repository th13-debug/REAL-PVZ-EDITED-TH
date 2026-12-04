
/*#include "ZombatarWidget.h"
#include "../../Resources.h"
#include "../../LawnApp.h"
#include "../../Sexy.TodLib/TodCommon.h"
#include "../../SexyAppFramework/WidgetManager.h"
#include "GameSelector.h"
#include "GameButton.h"
#include "../../Sexy.TodLib/TodDebug.h"


Rect aMainMenuBackRect = Rect(278, 528, 210, 49);

// GOTY @Inliothixi
ZombatarWidget::ZombatarWidget(LawnApp* theApp) {
	mApp = theApp;
	mWidth = 800;
	mHeight = 600;
	mNavigationID = 0;
	//TodLoadResources("DelayLoad_Zombatar");

	mFinishButton = MakeNewButton(
		FinishButton,
		this,
		"",
		nullptr,
		Sexy::IMAGE_ZOMBATAR_FINISHED_BUTTON,
		Sexy::IMAGE_ZOMBATAR_FINISHED_BUTTON_HIGHLIGHT,
		Sexy::IMAGE_ZOMBATAR_FINISHED_BUTTON_HIGHLIGHT
	);
	mFinishButton->Resize(445, 472, IMAGE_ZOMBATAR_FINISHED_BUTTON->mWidth, IMAGE_ZOMBATAR_FINISHED_BUTTON->mHeight);
	mFinishButton->mClip = false;
}

ZombatarWidget::~ZombatarWidget() {
	if (mFinishButton)
		delete mFinishButton;
}

void ZombatarWidget::Update() {
	mFinishButton->MarkDirty();
}

void ZombatarWidget::Draw(Graphics* g) {
	g->DrawImage(IMAGE_ZOMBATAR_MAIN_BG, 0, 0);

	if (mApp->mGameSelector->mSlideCounter <= 0)
	{
		if (Rect(278, 528, 210, 49).Contains(mWidgetManager->mLastMouseX, mWidgetManager->mLastMouseY))
			g->DrawImage(IMAGE_ZOMBATAR_MAINMENUBACK_HIGHLIGHT, 278, 528);
	}

	g->DrawImage(IMAGE_ZOMBATAR_WIDGET_BG, 26, 25);
	g->DrawImage(IMAGE_ZOMBATAR_BACKGROUND_BLANK, 596, 116);
	g->DrawImage(IMAGE_ZOMBATAR_ZOMBIE_BLANK_SKIN, 630, 155);
	g->DrawImage(IMAGE_ZOMBATAR_ZOMBIE_BLANK, 630, 155);
	g->DrawImage(IMAGE_ZOMBATAR_WIDGET_INNER_BG, 152, 125);
	g->DrawImage(IMAGE_ZOMBATAR_DISPLAY_WINDOW, 5, 0);

	Image* navigationImg[27] = {
		IMAGE_ZOMBATAR_SKIN_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_SKIN_BUTTON,
		IMAGE_ZOMBATAR_SKIN_BUTTON,
		IMAGE_ZOMBATAR_HAIR_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_HAIR_BUTTON,
		IMAGE_ZOMBATAR_HAIR_BUTTON_OVER,
		IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON,
		IMAGE_ZOMBATAR_FACIAL_HAIR_BUTTON_OVER,
		IMAGE_ZOMBATAR_TIDBITS_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_TIDBITS_BUTTON,
		IMAGE_ZOMBATAR_TIDBITS_BUTTON_OVER,
		IMAGE_ZOMBATAR_EYEWEAR_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_EYEWEAR_BUTTON,
		IMAGE_ZOMBATAR_EYEWEAR_BUTTON_OVER,
		IMAGE_ZOMBATAR_CLOTHES_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_CLOTHES_BUTTON,
		IMAGE_ZOMBATAR_CLOTHES_BUTTON_OVER,
		IMAGE_ZOMBATAR_ACCESSORY_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_ACCESSORY_BUTTON,
		IMAGE_ZOMBATAR_ACCESSORY_BUTTON_OVER,
		IMAGE_ZOMBATAR_HATS_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_HATS_BUTTON,
		IMAGE_ZOMBATAR_HATS_BUTTON_OVER,
		IMAGE_ZOMBATAR_BACKDROPS_BUTTON_HIGHLIGHT,
		IMAGE_ZOMBATAR_BACKDROPS_BUTTON,
		IMAGE_ZOMBATAR_BACKDROPS_BUTTON_OVER
	};

	for (int i = 0; i < ZombatarNavigation::MAX_NAV; i++)
	{
		int imgMode = 0;
		if (mNavigationID != i)
		{
			imgMode++;
			if (Rect(58, 128 + (36 * i), 104, 36).Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
			{
				imgMode++;
			}
		}
		g->DrawImage(navigationImg[i * 3 + imgMode], 58, 128 + 36 * i);
	}


	g->DrawImage(IMAGE_ZOMBATAR_COLORS_BG, 221, 335);
	g->SetColorizeImages(true);
	for (int i = 0; i < 12; i++)
	{
		g->SetColor(Color::White);
		g->mColor.mAlpha = 127;
		g->mColor.mBlue -= 127;
		g->mColor.mGreen -= 127;
		g->DrawImage(IMAGE_ZOMBATAR_COLORPICKER, i % 9 * 25 + 238, i / 9 * 25 + 367);
	}

	
}

void ZombatarWidget::MouseUp(int x, int y, int theClickCount) {
	(void)theClickCount;
	if (mApp->mGameSelector->mSlideCounter > 0)
		return;
	
	Point aPos = Point(x, y);
	if (aMainMenuBackRect.Contains(aPos)) {
		mApp->mGameSelector->SlideTo(0, 0);
		mApp->mGameSelector->mWidgetManager->SetFocus(mApp->mGameSelector);
		mApp->mGameSelector->mAdventureButton->SetDisabled(false);
		mApp->mGameSelector->mMinigameButton->SetDisabled(false);
		mApp->mGameSelector->mPuzzleButton->SetDisabled(false);
		mApp->mGameSelector->mOptionsButton->SetDisabled(false);
		mApp->mGameSelector->mQuitButton->SetDisabled(false);
		mApp->mGameSelector->mHelpButton->SetDisabled(false);
		mApp->mGameSelector->mChangeUserButton->SetDisabled(false);
		mApp->mGameSelector->mStoreButton->SetDisabled(false);
		mApp->mGameSelector->mAlmanacButton->SetDisabled(false);
		mApp->mGameSelector->mSurvivalButton->SetDisabled(false);
		mApp->mGameSelector->mZenGardenButton->SetDisabled(false);
		mApp->mGameSelector->mZombatarButton->SetDisabled(false);
		mApp->mGameSelector->mAchievementsButton->SetDisabled(false);
	}

	for (int i = 0; i < ZombatarNavigation::MAX_NAV; i++)
	{
		if (Rect(58, 128 + (36 * i), 104, 36).Contains(aPos))
		{
			mNavigationID = i;
		}
	}
}

void ZombatarWidget::AddedToManager(WidgetManager* theWidgetManager)
{
	Widget::AddedToManager(theWidgetManager);
	this->AddWidget(mFinishButton);
}

//0x44BCA0
void ZombatarWidget::RemovedFromManager(WidgetManager* theWidgetManager)
{
	Widget::RemovedFromManager(theWidgetManager);

	this->RemoveWidget(mFinishButton);
}

//0x44BD80
void ZombatarWidget::OrderInManagerChanged()
{
	this->PutInfront(mFinishButton, this);
	this->PutBehind(mApp->mGameSelector->mOverlayWidget, this);
}

void ZombatarWidget::ButtonDepress(int theId)
{
	switch (theId)
	{
		case ZombatarWidget::FinishButton:
			break;
	}

}*/