#ifndef __SEEDPACKET_H__
#define __SEEDPACKET_H__

#include "GameObject.h"
#include "../GameConstants.h"

constexpr const int SLOT_MACHINE_TIME = 400;
constexpr const int CONVEYOR_SPEED = 4;

class HitResult;
class SeedPacket : public GameObject
{
public:
    int                 mRefreshCounter;                            //+0x24
    int                 mRefreshTime;                               //+0x28
    int                 mIndex;                                     //+0x2C
    int                 mOffsetX;                                   //+0x30
    SeedType            mPacketType;                                //+0x34
    SeedType            mImitaterType;                              //+0x38
    int                 mSlotMachineCountDown;                      //+0x3C
    SeedType            mSlotMachiningNextSeed;                     //+0x40
    float               mSlotMachiningPosition;                     //+0x44
    bool                mActive;                                    //+0x48
    bool                mRefreshing;                                //+0x49
    int                 mTimesUsed;                                 //+0x4C
    int                 mConveyorSpawnCounter;          //+0x50
	bool                mHasBeenSpawned;                                   //+0x54

public:
    SeedPacket();

    void                Update();
    void                Draw(Graphics* g);
    void                MouseDown(int x, int y, int theClickCount);
    bool                MouseHitTest(int theX, int theY, HitResult* theHitResult);
    void                Deactivate();
    void                Activate();
    /*inline*/ void     SetActivate(bool theActivate);
    void                PickNextSlotMachineSeed();
    void                WasPlanted();
    /*inline*/ void     SlotMachineStart();
    void                FlashIfReady();
    bool                CanPickUp();
    void                SetPacketType(SeedType theSeedType, SeedType theImitaterType = SeedType::SEED_NONE);
    void                WasUsed();
    bool                IsVisibleInConveyor() const;  // Forward declaration only
    bool         IsSelectableByKeybind() const;
};

class SeedBank : public GameObject
{
public:
    int				    mNumPackets;                    //+0x24
    SeedPacket		    mSeedPackets[SEEDBANK_MAX];     //+0x28
    int				    mCutSceneDarken;                //+0x348
    int				    mConveyorBeltCounter;           //+0x34C

public:
    SeedBank();

    void			    Draw(Graphics* g);
    bool			    MouseHitTest(int x, int y, HitResult* theHitResult);
    inline void		    Move(int x, int y) { mX = x; mY = y; }
    bool			    ContainsPoint(int theX, int theY);
    // Modify the AddSeed method declaration to accept optional spawn delay parameter
    void			    AddSeed(SeedType theSeedType, bool thePlaceOnLeft = false, int theSpawnCounter = 120);
    void			    RemoveSeed(int theIndex);
    int				    GetNumSeedsOnConveyorBelt();
    /*inline*/ int		CountOfTypeOnConveyorBelt(SeedType theSeedType);
    void			    UpdateConveyorBelt();
    void			    UpdateWidth();
    void			    RefreshAllPackets();
};

void				    SeedPacketDrawSeed(Graphics* g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float theOffsetX, float theOffsetY, float theScale);
void				    DrawSeedPacket(Graphics* g, float x, float y, SeedType theSeedType, SeedType theImitaterType, float thePercentDark, int theGrayness, bool theDrawCost, bool theUseCurrentCost);


#endif