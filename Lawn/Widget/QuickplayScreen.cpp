#include "QuickplayScreen.h"
#include "GameButton.h"
#include "GameSelector.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../../SexyAppFramework/WidgetManager.h"
#include "../../Sexy.TodLib/TodFoley.h"
#include "../../Sexy.TodLib/TodDebug.h"
#include "../../SexyAppFramework/Dialog.h"

Rect aBackBtnRect = { 625, 442, 125, 60 };
Rect aQuickplayBtnRect = { 25, 377, 166, 144 };
Rect aMinigameBtnRect = { 45, 60, 250, 170 };
Rect aSurvialBtnRect = { 255, 180, 250, 130};
Rect aPuzzleBtnRect = { 420, 325, 200, 80 };

bool aOnBackBtn = false;

QuickPlayWidget::QuickPlayWidget(LawnApp* theApp) {
	mApp = theApp;
	mWidth = 800;
	mHeight = 600;
}

QuickPlayWidget::~QuickPlayWidget() {}

void QuickPlayWidget::Update() {
	if ((aBackBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) || 
		aQuickplayBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) || 
		aMinigameBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) ||
		aSurvialBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) && !aMinigameBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) ||
		aPuzzleBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY)) && mApp->mGameSelector->mSlideCounter <= 0)
	{
		if (!aOnBackBtn) {
			mApp->PlayFoley(FoleyType::FOLEY_BLEEP);
		}
		aOnBackBtn = true;
	}
	else
	{
		aOnBackBtn = false;
	}

}

void QuickPlayWidget::Draw(Graphics* g) {
	g->DrawImage(IMAGE_SELECTORSCREEN_MOREWAYSTOPLAY_BG, 0, 0);

	if (aBackBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) && mApp->mGameSelector->mSlideCounter <= 0)
	{
		g->DrawImage(IMAGE_QUICKPLAY_BACK_BUTTON_HIGHLIGHT, mApp->mWidth - 150, 455);
	}
	else
	{
		g->DrawImage(IMAGE_QUICKPLAY_BACK_BUTTON, mApp->mWidth - 150, 455);
	}


	if (!mApp->HasFinishedAdventure())
	{
		Graphics lockG(*g);
		lockG.SetColorizeImages(true);
		lockG.mColor = Color(128, 128, 128);

		lockG.DrawImage(IMAGE_QUICKPLAY_MINIGAMES_CLOUD, 15, 44);
		lockG.DrawImage(IMAGE_QUICKPLAY_MINIGAMES_BUTTON, 15, 44);
		lockG.DrawImage(IMAGE_QUICKPLAY_SURVIVAL_CLOUD, 132, 135);
		lockG.DrawImage(IMAGE_QUICKPLAY_SURVIVAL_BUTTON, 132, 135);
		lockG.DrawImage(IMAGE_QUICKPLAY_PUZZLES_CLOUD, 348, 285);
		lockG.DrawImage(IMAGE_QUICKPLAY_PUZZLES_BUTTON, 348, 285);

		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this)
		{
			lockG.SetDrawMode(1);
			lockG.mColor.mAlpha = 128;
			if (aMinigameBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
			{
				lockG.DrawImage(IMAGE_QUICKPLAY_MINIGAMES_CLOUD, 15, 44);
				lockG.DrawImage(IMAGE_QUICKPLAY_MINIGAMES_BUTTON, 15, 44);
			}
			else if (aSurvialBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
			{
				lockG.DrawImage(IMAGE_QUICKPLAY_SURVIVAL_CLOUD, 132, 135);
				lockG.DrawImage(IMAGE_QUICKPLAY_SURVIVAL_BUTTON, 132, 135);
			}
			else if (aPuzzleBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
			{
				lockG.DrawImage(IMAGE_QUICKPLAY_PUZZLES_CLOUD, 348, 285);
				lockG.DrawImage(IMAGE_QUICKPLAY_PUZZLES_BUTTON, 348, 285);
			}
		}


		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this && aQuickplayBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
		{
			g->DrawImage(IMAGE_QUICKPLAY_SIGN_HIGHLIGHT, 25, 377);
		}
		else
		{
			g->DrawImage(IMAGE_QUICKPLAY_SIGN, 25, 377);
		}
	}
	else
	{
		g->DrawImage(IMAGE_QUICKPLAY_MINIGAMES_CLOUD, 15, 44);
		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this && aMinigameBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
		{
			g->DrawImage(IMAGE_QUICKPLAY_MINIGAMES_BUTTON_HIGHLIGHT, 15, 44);
		}
		else
		{
			g->DrawImage(IMAGE_QUICKPLAY_MINIGAMES_BUTTON, 15, 44);
		}
		

		g->DrawImage(IMAGE_QUICKPLAY_SURVIVAL_CLOUD, 132, 135);
		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this && aSurvialBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY) && !aMinigameBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
		{
			g->DrawImage(IMAGE_QUICKPLAY_SURVIVAL_BUTTON_HIGHLIGHT, 132, 135);
		}
		else
		{
			g->DrawImage(IMAGE_QUICKPLAY_SURVIVAL_BUTTON, 132, 135);
		}

		g->DrawImage(IMAGE_QUICKPLAY_PUZZLES_CLOUD, 348, 285);
		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this && aPuzzleBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
		{
			g->DrawImage(IMAGE_QUICKPLAY_PUZZLES_BUTTON_HIGHLIGHT, 348, 285);
		}
		else
		{
			g->DrawImage(IMAGE_QUICKPLAY_PUZZLES_BUTTON, 348, 285);
		}

		if (mApp->mGameSelector->mSlideCounter <= 0 && mWidgetManager->mFocusWidget == this && aQuickplayBtnRect.Contains(mWidgetManager->mLastMouseX - mX, mWidgetManager->mLastMouseY - mY))
		{
			g->DrawImage(IMAGE_QUICKPLAY_SIGN_HIGHLIGHT, 25, 377);
		}
		else
		{
			g->DrawImage(IMAGE_QUICKPLAY_SIGN, 25, 377);
		}


	}
	

	//25, 337
}

void QuickPlayWidget::MouseDown(int x, int y, int theClickCount) {
	(void)theClickCount;

	if (mApp->mGameSelector->mSlideCounter > 0)
		return;
}

void QuickPlayWidget::MouseUp(int x, int y, int theClickCount) {
	(void)theClickCount;
	if (mApp->mGameSelector->mSlideCounter > 0)
		return;

	Point aPos = Point(x, y);
	if (aBackBtnRect.Contains(aPos)) {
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
		mApp->mGameSelector->mQuickPlayButton->SetDisabled(false);
		mApp->PlaySample(Sexy::SOUND_TAP);
		return;
	}

	if (!mApp->HasFinishedAdventure())
	{
		if (aQuickplayBtnRect.Contains(aPos)) {
			mApp->KillGameSelector();
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_QUICKPLAY);
		}
		else if (aMinigameBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, _S("[MODE_LOCKED]"), _S("[MINIGAME_LOCKED_MESSAGE]"), _S("[DIALOG_BUTTON_OK]"), _S(""), Dialog::BUTTONS_FOOTER);
		}
		else if (aSurvialBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, _S("[MODE_LOCKED]"), _S("[SURVIVAL_LOCKED_MESSAGE]"), _S("[DIALOG_BUTTON_OK]"), _S(""), Dialog::BUTTONS_FOOTER);
		}
		else if (aPuzzleBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->LawnMessageBox(Dialogs::DIALOG_MESSAGE, _S("[MODE_LOCKED]"), _S("[PUZZLE_LOCKED_MESSAGE]"), _S("[DIALOG_BUTTON_OK]"), _S(""), Dialog::BUTTONS_FOOTER);
		}
	}
	else
	{
		if (aQuickplayBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->KillGameSelector();
			mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_QUICKPLAY);
		}
		else if (aMinigameBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->KillGameSelector();
			mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_EXTRA_CHALLENGE);
		}
		else if (aSurvialBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->KillGameSelector();
			mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_EXTRA_SURVIVAL);
		}
		else if (aPuzzleBtnRect.Contains(aPos)) {
			mApp->PlaySample(Sexy::SOUND_TAP);
			mApp->KillGameSelector();
			mApp->ShowChallengeScreen(ChallengePage::CHALLENGE_PAGE_EXTRA_PUZZLE);
		}
	}
}