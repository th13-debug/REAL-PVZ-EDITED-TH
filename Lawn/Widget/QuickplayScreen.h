#ifndef __QUICKPLAYSCREEN_H__
#define __QUICKPLAYSCREEN_H__

#include "../../ConstEnums.h"
#include "../../SexyAppFramework/Widget.h"

class LawnApp;

using namespace Sexy;

class QuickPlayWidget : public Widget {
public:
	LawnApp* mApp;

	QuickPlayWidget(LawnApp* theApp);
	virtual ~QuickPlayWidget();

	virtual void                Update();
	virtual void                Draw(Graphics* g);
	virtual void                MouseDown(int x, int y, int theClickCount);
	virtual void                MouseUp(int x, int y, int theClickCount);
};

#endif