#ifndef __PROJECTILE_H__
#define __PROJECTILE_H__

#include "../ConstEnums.h"
#include "GameObject.h"

constexpr int MAX_LIGHTNING_BOUNCES = 3;

class Plant;
class Zombie;
namespace Sexy
{
    class Graphics;
};
using namespace Sexy;

class ProjectileDefinition
{
public:
    ProjectileType          mProjectileType;
    int                     mImageRow;
    int                     mDamage;
};
extern ProjectileDefinition gProjectileDefinition[NUM_PROJECTILES];  //0x69F1C0

class Projectile : public GameObject
{
public:
    int                     mFrame;                 //+0x24
    int                     mNumFrames;             //+0x28
    int                     mAnimCounter;           //+0x2C
    float                   mPosX;                  //+0x30
    float                   mPosY;                  //+0x34
    float                   mPosZ;                  //+0x38
    float                   mVelX;                  //+0x3C
    float                   mVelY;                  //+0x40
    float                   mVelZ;                  //+0x44
    float                   mAccZ;                  //+0x48
    float                   mShadowY;               //+0x4C
    bool                    mDead;                  //+0x50
    int                     mAnimTicksPerFrame;     //+0x54
    ProjectileMotion        mMotionType;            //+0x58
    ProjectileType          mProjectileType;        //+0x5C
    int                     mProjectileAge;         //+0x60
    int                     mClickBackoffCounter;   //+0x64
    float                   mRotation;              //+0x68
    float                   mRotationSpeed;         //+0x6C
    bool                    mOnHighGround;          //+0x70
    int                     mDamageRangeFlags;      //+0x74
    int                     mHitTorchwoodGridX;     //+0x78
    AttachmentID            mAttachmentID;          //+0x7C
    float                   mCobTargetX;            //+0x80
    int                     mCobTargetRow;          //+0x84
    ZombieID                mTargetZombieID;        //+0x88
    int                     mLastPortalX;           //+0x8C
    int                     mLightningBounces;        //+0x90  // remaining bounces for lightning
    int                     mCurrentDamage;         //+0x94  // current damage value (halved each bounce)
    float mCurveOriginX;
    float mCurveOriginY;
    bool                    mHasImpactAnimation;
    bool                    mIsPlayingImpactAnimation;
    int                     mAnimOffset;   
    unsigned int            mPiercedZombies[4];
    int                     mNumPierced;
    bool                    mAcidSplashDone;        // acid projectile already did its first-impact splash
    float                   mAcidScale;             // visual size multiplier of acid projectile (0.5 after splash)
public:
    Projectile();
    ~Projectile();

    void                    ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType);
    void                    Update();
    void                    Draw(Graphics* g);
    void                    DrawShadow(Graphics* g);
    void                    Die();
    void                    DoImpact(Zombie* theZombie);
    void                    UpdateMotion();
    void                    CheckForCollision();
    Zombie*                 FindCollisionTarget();
    void                    UpdateLobMotion();
    void                    CheckForHighGround();
    bool                    CantHitHighGround();
	void                    ExplodeMoreProjectiles(int theNumProjectiles, float theSpeed, Zombie* theZombie, ProjectileType theProjectileType, ProjectileMotion theMotion, float theX, float theY);
    void                    DoSplashDamage(Zombie* theZombie);
    void                    DoAcidSplash(Zombie* theZombie);
    ProjectileDefinition&   GetProjectileDef();
    unsigned int            GetDamageFlags(Zombie* theZombie/* = nullptr*/);
    Rect                    GetProjectileRect();
    void                    UpdateNormalMotion();
    Plant*                  FindCollisionTargetPlant();
    void                    ConvertToFireball(int theGridX);
	void                    ConvertToAcid(int theGridX);
    void                    ConvertToPea(int theGridX);
    bool                    IsSplashDamage(Zombie* theZombie/* = nullptr*/);
    void                    PlayImpactSound(Zombie* theZombie);
    bool                    IsZombieHitBySplash(Zombie* theZombie);
    bool                    PeaAboutToHitTorchwood();

};

#endif
