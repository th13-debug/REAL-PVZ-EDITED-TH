#include "Board.h"
#include "Plant.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "../GameConstants.h"
#include "../Sexy.TodLib/TodFoley.h"
#include "../Sexy.TodLib/TodDebug.h"
#include "../Sexy.TodLib/Reanimator.h"
#include "../Sexy.TodLib/Attachment.h"
#include "Widget/AchievementsScreen.h"
#include "../Sexy.TodLib/Trail.h"
#include "../Sexy.TodLib/EffectSystem.h"

static const int MAX_PIERCED = 4; // maximum distinct zombies pierced by PROJECTILE_PIERCED_SPIKE
static const int MAX_PIERCED_FOR_ACID = 2; // maximum distinct zombies pierced by PROJECTILE_ACID

ProjectileDefinition gProjectileDefinition[] = {  //0x69F1C0
	{ ProjectileType::PROJECTILE_PEA,           0,  20  },
	{ ProjectileType::PROJECTILE_SNOWPEA,       0,  20  },
	{ ProjectileType::PROJECTILE_CABBAGE,       0,  40  },
	{ ProjectileType::PROJECTILE_MELON,         0,  80  },
	{ ProjectileType::PROJECTILE_PUFF,          0,  20  },
	{ ProjectileType::PROJECTILE_WINTERMELON,   0,  80  },
	{ ProjectileType::PROJECTILE_FIREBALL,      0,  40  },
	{ ProjectileType::PROJECTILE_STAR,          0,  20  },
	{ ProjectileType::PROJECTILE_SPIKE,         0,  20  },
	{ ProjectileType::PROJECTILE_BASKETBALL,    0,  75  },
	{ ProjectileType::PROJECTILE_KERNEL,        0,  20  },
	{ ProjectileType::PROJECTILE_COBBIG,        0,  300 },
	{ ProjectileType::PROJECTILE_BUTTER,        0,  40  },
	{ ProjectileType::PROJECTILE_ZOMBIE_PEA,    0,  20  },
	{ ProjectileType::PROJECTILE_LETTUCE,       10,  40  },
	{ ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA, 0,  20  },
	{ ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM, 0, 20, },
	{ ProjectileType::PROJECTILE_PEPPER,       0,  50, },
	{ ProjectileType::PROJECTILE_PIERCED_SPIKE, 0,  20, },
	{ ProjectileType::PROJECTILE_SEA_PUFF,      0,  20, },
	{ ProjectileType::PROJECTILE_LIGHTNING,     0,  20,  },
	{ ProjectileType::PROJECTILE_ACID,         0,  40,   }
};

Projectile::Projectile()
{
}

Projectile::~Projectile()
{
	AttachmentDie(mAttachmentID);
}

//0x46C730
void Projectile::ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	int aGridX = mBoard->PixelToGridXKeepOnBoard(theX, theY);
	mProjectileType = theProjectileType;
	mPosX = theX;
	mPosY = theY;
	mCurveOriginX = mPosX;
	mCurveOriginY = mPosY;
	mPosZ = 0.0f;
	mVelX = 0.0f;
	mVelY = 0.0f;
	mVelZ = 0.0f;
	mAccZ = 0.0f;
	memset(mPiercedZombies, 0, sizeof(mPiercedZombies));
	mNumPierced = 0;
	mAcidSplashDone = false;
	mAcidScale = 1.0f;
	mShadowY =mBoard->GridToPixelY(aGridX, theRow) + 67.0f;
	mHitTorchwoodGridX = -1;
	mMotionType = ProjectileMotion::MOTION_STRAIGHT;
	mFrame = 0;
	mNumFrames = 1;
	mRow = theRow;
	mCobTargetX = 0.0f;
	mDamageRangeFlags = 0;
	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		// Zombie projectiles only hit mind-controlled zombies (EffectedByDamage rejects them otherwise)
		mDamageRangeFlags = (1 << DamageRangeFlags::DAMAGES_GROUND) | (1 << DamageRangeFlags::DAMAGES_FLYING) |
			(1 << DamageRangeFlags::DAMAGES_DOG) | (1 << DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED);
	}
	mDead = false;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mCobTargetRow = 0;
	mTargetZombieID = ZombieID::ZOMBIEID_NULL;
	mOnHighGround = mBoard->mGridSquareType[aGridX][theRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
	if (mBoard->StageHasRoof())
	{
		mShadowY -= 12.0f;
	}
	mRenderOrder = theRenderOrder;
	mRotation = 0.0f;
	mRotationSpeed = 0.0f;
	mWidth = 40;
	mHeight = 40;
	mProjectileAge = 0;
	mClickBackoffCounter = 0;
	mLightningBounces = 0;
	mAnimTicksPerFrame = 0;
	mHasImpactAnimation = false;
	mIsPlayingImpactAnimation = false;
	mAnimOffset = 0;
	// Initialize current damage from definition so lightning can reduce it per bounce
	mCurrentDamage = GetProjectileDef().mDamage;

	// If lightning projectile, initialize remaining bounces
	if (mProjectileType == ProjectileType::PROJECTILE_LIGHTNING)
	{
		mLightningBounces = MAX_LIGHTNING_BOUNCES;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE || mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		mRotation = -7 * PI / 25;  // DEG_TO_RAD(-50.4f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON)
	{
		mRotation = -2 * PI / 5;  // DEG_TO_RAD(-72.0f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mRotation = -2 * PI / 5;  // DEG_TO_RAD(-72.0f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
		Trail* aTrail = mApp->mEffectSystem->mTrailHolder->AllocTrail(305000, TrailType::TRAIL_ICE);
		AttachTrail(mAttachmentID, aTrail, 20.0f, 20.0f);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 18.0f, 23.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		mRotation = -2 * PI / 5;  // DEG_TO_RAD(-72.0f);
		mRotationSpeed = RandRangeFloat(-0.08f, -0.02f);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_FIRE_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 18.0f, 23.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		mRotation = 0.0f;
		mRotationSpeed = RandRangeFloat(-0.2f, -0.08f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		Trail* aTrail = mApp->mEffectSystem->mTrailHolder->AllocTrail(305000, TrailType::TRAIL_ICE);
		AttachTrail(mAttachmentID, aTrail, 8.0f, 13.0f);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA)
	{
		Trail* aTrail = mApp->mEffectSystem->mTrailHolder->AllocTrail(305000, TrailType::TRAIL_ICE);
		AttachTrail(mAttachmentID, aTrail, 8.0f, 13.0f);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		TOD_ASSERT();
		ConvertToFireball(mBoard->PixelToGridX(mPosX, mPosY));
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		TOD_ASSERT();
		ConvertToAcid(mBoard->PixelToGridX(mPosX, mPosY));
		Reanimation* aReanim = mApp->AddReanimation(mPosX, mPosY, 0, ReanimationType::REANIM_ACID);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_ACID_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
		if (mAcidSplashDone)
		{
			aParticle->OverrideScale(nullptr, 0.5f);
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		mWidth = IMAGE_REANIM_COBCANNON_COB->GetWidth();
		mHeight = IMAGE_REANIM_COBCANNON_COB->GetHeight();
		mRotation = PI / 2;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 13.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 13.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF)
	{
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 13.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SEASHROOM_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 13.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 13.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_PUFFSHROOM_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 13.0f, 13.0f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
	{
		mRotation = RandRangeFloat(0.0f, 2 * PI);
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		mShadowY += 15.0f;
		mRotationSpeed = RandRangeFloat(0.05f, 0.1f);
		if (Rand(2) == 0)
		{
			mRotationSpeed = -mRotationSpeed;
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_LETTUCE)
	{
		mHasImpactAnimation = true;
		mNumFrames = 8;
		mAnimTicksPerFrame = 12;
		Trail* aTrail = mApp->mEffectSystem->mTrailHolder->AllocTrail(305000, TrailType::TRAIL_ICE);
		AttachTrail(mAttachmentID, aTrail, 10.0f, 10.0f);
		TodParticleSystem* aParticle = mApp->AddTodParticle(mPosX + 8.0f, mPosY + 13.0f, 400000, ParticleEffect::PARTICLE_SNOWPEA_TRAIL);
		AttachParticle(mAttachmentID, aParticle, 8.0f, 13.0f);
	}

	mAnimCounter = 0;
	mX = (int)mPosX;
	mY = (int)mPosY;
}

//0x46CAA0
Plant* Projectile::FindCollisionTargetPlant()
{
	Rect aProjectileRect = GetProjectileRect();

	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mRow != mRow)
			continue;

		if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
		{
			if (aPlant->mSeedType == SeedType::SEED_PUFFSHROOM ||
				aPlant->mSeedType == SeedType::SEED_SEASHROOM || 
				aPlant->mSeedType == SeedType::SEED_SUNSHROOM ||
				aPlant->mSeedType == SeedType::SEED_POTATOMINE ||
				aPlant->mSeedType == SeedType::SEED_SPIKEWEED ||
				aPlant->mSeedType == SeedType::SEED_SPIKEROCK ||
				aPlant->mSeedType == SeedType::SEED_LILYPAD ||
				aPlant->mSeedType == SeedType::SEED_FLOWERPOT ||
				aPlant->mSeedType == SeedType::SEED_WATERPOT ||
				aPlant->mState == PlantState::STATE_SCAREDYSHROOM_SCARED
#ifdef DO_FIX_BUGS
				|| aPlant->mSeedType == SeedType::SEED_TANGLEKELP
#endif
				)  // 僵尸豌豆不能击中低矮植物
				continue;
		}

		Rect aPlantRect = aPlant->GetPlantRect();
		if (GetRectOverlap(aProjectileRect, aPlantRect) > 8)
		{
			// Additional check: ensure projectile Y position is reasonably close to plant Y position
			// This prevents hitting plants that are visually far away (e.g., on tilted roof tiles)
			float yDistance = abs((int)mPosY - aPlantRect.mY);
			if (yDistance > 40 && !(mProjectileType == ProjectileType::PROJECTILE_BASKETBALL))  // If Y difference is too large, don't hit
				continue;

			if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
			{
				Plant* aPlant2 = mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);

				if (aPlant2 && (aPlant2->mSeedType == SeedType::SEED_PUFFSHROOM ||
					aPlant2->mSeedType == SeedType::SEED_SUNSHROOM ||
					aPlant2->mSeedType == SeedType::SEED_SEASHROOM ||
					aPlant2->mSeedType == SeedType::SEED_POTATOMINE ||
					aPlant2->mSeedType == SeedType::SEED_SPIKEWEED ||
					aPlant2->mSeedType == SeedType::SEED_SPIKEROCK ||
					aPlant2->mSeedType == SeedType::SEED_LILYPAD ||
					aPlant2->mSeedType == SeedType::SEED_FLOWERPOT ||
					aPlant2->mSeedType == SeedType::SEED_WATERPOT ||
					aPlant2->mState == PlantState::STATE_SCAREDYSHROOM_SCARED
#ifdef DO_FIX_BUGS
					|| aPlant2->mSeedType == SeedType::SEED_TANGLEKELP
#endif
					))  // 僵尸豌豆不能击中低矮植物
					continue;

				return aPlant2;
			}
			else
			{
				Plant* aPlant2 = mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
				return aPlant2;
			}
		}
	}

	return nullptr;
}

//0x46CC30
bool Projectile::PeaAboutToHitTorchwood()
{
	if (mMotionType != ProjectileMotion::MOTION_STRAIGHT)
		return false;

	if (mProjectileType != ProjectileType::PROJECTILE_PEA && mProjectileType != ProjectileType::PROJECTILE_SNOWPEA)
		return false;

	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mSeedType == SeedType::SEED_TORCHWOOD && aPlant->mRow == mRow && !aPlant->NotOnGround() && mHitTorchwoodGridX != aPlant->mPlantCol)
		{
			Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
			Rect aProjectileRect = GetProjectileRect();
			aProjectileRect.mX += 40;

			if (GetRectOverlap(aPlantAttackRect, aProjectileRect) > 10)
			{
				bool result = true;

				Zombie* aZombie = nullptr;
				while (mBoard->IterateZombies(aZombie)) {
					if (aZombie->mRow == mRow && aZombie->mX < aPlantAttackRect.mX) {
						result = false;
						break;
					}
				}
				return result;
			}
		}
	}

	return false;
}

//0x46CD40
Zombie* Projectile::FindCollisionTarget()
{

	// If pierced spike already reached its max targets, stop finding more targets.
	if (mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE && mNumPierced >= MAX_PIERCED)
		return nullptr;

	if (mProjectileType == ProjectileType::PROJECTILE_ACID && mNumPierced >= MAX_PIERCED_FOR_ACID)
		return nullptr;

	if (PeaAboutToHitTorchwood())  // “卡火炬”的原理，这段代码在两版内测版中均不存在
		return nullptr;

	Rect aProjectileRect = GetProjectileRect();
	Zombie* aBestZombie = nullptr;
	int aMinX = 0;
	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == mRow) && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			if ((mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM) && !aZombie->mMindControlled)
			{
				continue;
			}

			if (aZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL && mPosZ >= 45.0f)
			{
				continue;
			}

			if (mProjectileType == ProjectileType::PROJECTILE_STAR && mProjectileAge < 25 && mVelX >= 0.0f && aZombie->mZombieType == ZombieType::ZOMBIE_DIGGER)
			{
				continue;
			}
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) > 0)
			{
				// Skip zombies already recorded as hit/pierced by this projectile
				// (used by pierced spike, and by star projectiles spawned from
				// ExplodeMoreProjectiles to avoid re-hitting the zombie that
				// triggered the explosion).
				if (mNumPierced > 0)
				{
					unsigned int theZombieID = mBoard->mZombies.DataArrayGetID(aZombie);
					bool isAlreadyPierced = false;

					for (int i = 0; i < mNumPierced; i++)
					{
						if (mPiercedZombies[i] == theZombieID)
						{
							isAlreadyPierced = true;
							break;
						}
					}
					if (isAlreadyPierced)
						continue;
				}

				if (aBestZombie == nullptr || aZombie->mX < aMinX)
				{
					aBestZombie = aZombie;
					aMinX = aZombie->mX;
				}
			}
		}
		
	}

	return aBestZombie;
}

//0x46CE80
void Projectile::CheckForCollision()
{
	if (mMotionType == ProjectileMotion::MOTION_PUFF && mProjectileAge >= 75)
	{
		Die();
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM && mProjectileAge >= 75)
	{
		Die();
		return;
	}	

	if (mPosX > WIDE_BOARD_WIDTH || mPosX + mWidth < 0.0f)
	{
		Die();
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		Plant* aPlant = FindCollisionTargetPlant();
		if (aPlant)
		{
			const ProjectileDefinition& aProjectileDef = GetProjectileDef();
			aPlant->mPlantHealth -= aProjectileDef.mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);

			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddTodParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PUFF_SPLAT);
			Die();
		}

#ifdef DO_FIX_BUGS
		Zombie* aZombie = FindCollisionTarget();
		if (aZombie)
		{
			if (aZombie->mOnHighGround && CantHitHighGround())
			{
				return;
			}
			DoImpact(aZombie);
		}
#endif
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		if (aZombie && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			Rect aProjectileRect = GetProjectileRect();
			Rect aZombieRect = aZombie->GetZombieRect();
			if (GetRectOverlap(aProjectileRect, aZombieRect) >= 0 && mPosY > aZombieRect.mY&& mPosY < aZombieRect.mY + aZombieRect.mHeight)
			{
				DoImpact(aZombie);
			}
		}
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		Zombie* aZombie = FindCollisionTarget();
		if (aZombie)
		{
			DoImpact(aZombie);
			aZombie->Zombie::ApplyBurn();
		}
	}

	if (mProjectileType == ProjectileType::PROJECTILE_STAR && (mPosY > 600.0f || mPosY < 0.0f))
	{
		Die();
		return;
	}

	if ((mProjectileType == ProjectileType::PROJECTILE_PEA || mProjectileType == ProjectileType::PROJECTILE_STAR) && mShadowY - mPosY > 90.0f)
	{
		return;
	}

	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA)
	{
		Plant* aPlant = FindCollisionTargetPlant();
		if (aPlant)
		{
			const ProjectileDefinition& aProjectileDef = GetProjectileDef();
			aPlant->mPlantHealth -= aProjectileDef.mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
			aPlant->Plant::FreezePlant();

			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddTodParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_SNOWPEA_SPLAT);
			Die();
		}


#ifdef DO_FIX_BUGS
		Zombie* aZombie = FindCollisionTarget();
		if (aZombie)
		{
			if (aZombie->mOnHighGround && CantHitHighGround())
			{
				return;
			}
			DoImpact(aZombie);
			aZombie->ApplyChill(false);
		}
#endif
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		Plant* aPlant = FindCollisionTargetPlant();
		if (aPlant)
		{
			const ProjectileDefinition& aProjectileDef = GetProjectileDef();
			aPlant->mPlantHealth -= aProjectileDef.mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);

			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			mApp->AddTodParticle(mPosX - 3.0f, mPosY + 17.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PEA_SPLAT);
			Die();
		}
			

#ifdef DO_FIX_BUGS
		Zombie* aZombie = FindCollisionTarget();
		if (aZombie)
		{
			if (aZombie->mOnHighGround && CantHitHighGround())
			{
				return;
			}

			DoImpact(aZombie);
		}
#endif
		return;
	}

	Zombie* aZombie = FindCollisionTarget();
	if (aZombie)
	{
		if (aZombie->mOnHighGround && CantHitHighGround())
		{
			return;
		}

		DoImpact(aZombie);
	}
}

//0x46D090
bool Projectile::CantHitHighGround()
{
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS || mMotionType == ProjectileMotion::MOTION_HOMING)
		return false;

	return (
		mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_STAR ||
		mProjectileType == ProjectileType::PROJECTILE_PUFF ||
		mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF ||
		mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL || 
		mProjectileType == ProjectileType::PROJECTILE_ACID
		) && !mOnHighGround;
}

void Projectile::ExplodeMoreProjectiles(int theNumProjectiles, float theSpeed, Zombie* theZombie, ProjectileType theProjectileType, ProjectileMotion theMotion, float theX, float theY)
{
	const float angle = 360.0f / theNumProjectiles;

	mApp->PlayFoley(FoleyType::FOLEY_THROW);

	for (int i = 0; i < theNumProjectiles; i++)
	{
		float AngleRad = (i * angle) * (PI / 180.0f);
		float velX = cos(AngleRad) * theSpeed;
		float velY = sin(AngleRad) * theSpeed;

		Projectile* projectile = mBoard->AddProjectile(theX, theY, mRenderOrder - 1, mRow, theProjectileType);
		if (projectile != nullptr)
		{
			projectile->mVelY = velY;
			projectile->mVelX = velX;
			projectile->mMotionType = theMotion;
			projectile->mRotation = (i * angle);
			projectile->mDamageRangeFlags = mDamageRangeFlags;

			// Don't let the spawned projectile hit the same zombie whose
			// impact triggered this explosion.
			if (theZombie != nullptr)
			{
				projectile->mPiercedZombies[0] = mBoard->mZombies.DataArrayGetID(theZombie);
				projectile->mNumPierced = 1;
			}
		}
	}
}

//0x46D0D0
void Projectile::CheckForHighGround()
{
	float aShadowDelta = mShadowY - mPosY;

	if (mProjectileType == ProjectileType::PROJECTILE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL ||
		mProjectileType == ProjectileType::PROJECTILE_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_COBBIG ||
		mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		if (aShadowDelta < 28.0f)
		{
			DoImpact(nullptr);
			return;
		}
	}

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF && aShadowDelta < 0.0f)
	{
		DoImpact(nullptr);
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF && aShadowDelta < 0.0f)
	{
		DoImpact(nullptr);
		return;
	}

	if (mProjectileType == ProjectileType::PROJECTILE_STAR && aShadowDelta < 23.0f)
	{
		DoImpact(nullptr);
		return;
	}

	if (CantHitHighGround())
	{
		int aGridX = mBoard->PixelToGridXKeepOnBoard(mPosX + 30, mPosY);
		if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
		{
			DoImpact(nullptr);
		}
	}
}

//0x46D1F0
bool Projectile::IsSplashDamage(Zombie* theZombie)
{
	if (mProjectileType && theZombie && theZombie->IsFireResistant())
		return false;

	return 
		mProjectileType == ProjectileType::PROJECTILE_MELON || 
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON || 
		mProjectileType == ProjectileType::PROJECTILE_FIREBALL ||
		mProjectileType == ProjectileType::PROJECTILE_PEPPER;
}

//0x46D230
unsigned int Projectile::GetDamageFlags(Zombie* theZombie)
{
	unsigned int aDamageFlags = 0U;

	if (IsSplashDamage(theZombie))
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY, true);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY, true);
		mNumPierced += 1;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		// Zombie projectiles (fired backwards) must not ignore the shield of mind-controlled zombies
	}
	else if (mMotionType == ProjectileMotion::MOTION_LOBBED || mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD, true);
	}
	else if ((mMotionType == ProjectileMotion::MOTION_STAR || mMotionType == ProjectileMotion::MOTION_STAR_EXPLODE_CLOCKWISE || mMotionType == ProjectileMotion::MOTION_STAR_EXPLODE_COUNTER_CLOCKWISE) && mVelX < 0.0f)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_BYPASSES_SHIELD, true);
	}

	if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON || mProjectileType == ProjectileType::PROJECTILE_LETTUCE || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_FREEZE, true);
	}

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF || mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_POISON, true);
	}

	if (mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_ACID, true);
		if (theZombie->mShieldType)
		{
			SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY, true);
			mNumPierced += 1;
		}
	}

	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL || mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		SetBit(aDamageFlags, (int)DamageFlags::DAMAGE_BURN, true);
	}

	return aDamageFlags;
}

//0x46D2B0
bool Projectile::IsZombieHitBySplash(Zombie* theZombie)
{
	Rect aProjectileRect = GetProjectileRect();
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aProjectileRect.mWidth = 100;
	}

	int aRowDeviation = theZombie->mRow - mRow;
	Rect aZombieRect = theZombie->GetZombieRect();
	if (theZombie->IsFireResistant() && mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return false;
	}

	if (theZombie->mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		aRowDeviation = 0;
	}
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (aRowDeviation != 0)
		{
			return false;
		}
	}
	else if (aRowDeviation > 1 || aRowDeviation < -1)
	{
		return false;
	}

	return theZombie->EffectedByDamage((unsigned int)mDamageRangeFlags) && GetRectOverlap(aProjectileRect, aZombieRect) >= 0;
}

//0x46D390
void Projectile::DoSplashDamage(Zombie* theZombie)
{
	const ProjectileDefinition& aProjectileDef = GetProjectileDef();

	int aZombiesGetSplashed = 0;
	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (aZombie != theZombie && IsZombieHitBySplash(aZombie))
		{
			aZombiesGetSplashed++;
		}
	}

	int aOriginalDamage = aProjectileDef.mDamage;
	int aSplashDamage = aProjectileDef.mDamage / 3;
	int aMaxSplashDamageAmount = aSplashDamage * 7;
	if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aMaxSplashDamageAmount = aOriginalDamage;
	}
	int aSplashDamageAmount = aSplashDamage * aZombiesGetSplashed;
	if (aSplashDamageAmount > aMaxSplashDamageAmount)
	{
		//aSplashDamage *= aMaxSplashDamageAmount / aSplashDamage;
		aSplashDamage = aOriginalDamage * aMaxSplashDamageAmount / (aSplashDamageAmount * 3);
		aSplashDamage = max(aSplashDamage, 1);
	}

	aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (IsZombieHitBySplash(aZombie))
		{
			unsigned int aDamageFlags = GetDamageFlags(aZombie);
			if (aZombie == theZombie)
			{
				aZombie->TakeDamage(aOriginalDamage, aDamageFlags);
			}
			else
			{
				aZombie->TakeDamage(aSplashDamage, aDamageFlags);
			}
		}
	}
}

//0x46D490
void Projectile::UpdateLobMotion()
{
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG && mPosZ < -700.0f)
	{
		mVelZ = 8.0f;
		mRow = mCobTargetRow;
		mPosX = mCobTargetX;
		int aCobTargetCol = mBoard->PixelToGridXKeepOnBoard(mCobTargetX, 0);
		mPosY = mBoard->GridToPixelY(aCobTargetCol, mCobTargetRow);
		mShadowY = mPosY + 67.0f;
		mRotation = -PI / 2;
		mVelX = 0.f; //prevent x velocity
	}

	mVelZ += mAccZ;
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		mVelZ += mAccZ;
	}
	mPosX += mVelX;
	mPosY += mVelY;
	mPosZ += mVelZ;

	bool isRising = mVelZ < 0.0f;
	if (isRising && (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_COBBIG))
	{
		return;
	}
	if (mProjectileAge > 20)
	{
		if (isRising)
		{
			return;
		}

		float aMinCollisionZ = 0.0f;
		if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
		{
			aMinCollisionZ = -32.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
		{
			aMinCollisionZ = 60.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
		{
			aMinCollisionZ = -35.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
		{
			aMinCollisionZ = -30.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE || mProjectileType == ProjectileType::PROJECTILE_KERNEL || mProjectileType == ProjectileType::PROJECTILE_LETTUCE)
		{
			aMinCollisionZ = -30.0f;
		}
		else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
		{
			aMinCollisionZ = -60.0f;
		}
		if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
		{
			aMinCollisionZ += 40.0f;
		}

		if (mPosZ <= aMinCollisionZ)
		{
			return;
		}
	}

	Plant* aPlant = nullptr;
	Zombie* aZombie = nullptr;
	if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
#ifdef DO_FIX_BUGS
		if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM) aZombie = FindCollisionTarget();
#endif
		aPlant = FindCollisionTargetPlant();
	}
	else
	{
		aZombie = FindCollisionTarget();
	}

	float aGroundZ = 80.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aGroundZ = -40.0f;
	}
	bool hitGround = mPosZ > aGroundZ;
	if (aZombie == nullptr && aPlant == nullptr && !hitGround)
	{
		return;
	}

	if (aPlant)
	{
		Plant* aUmbrellaPlant = mBoard->FindUmbrellaPlant(aPlant->mPlantCol, aPlant->mRow);
		if (aUmbrellaPlant)
		{
			if (aUmbrellaPlant->mState == PlantState::STATE_UMBRELLA_REFLECTING)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
				int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
				mApp->AddTodParticle(mPosX + 20.0f, mPosY + 20.0f, aRenderPosition, ParticleEffect::PARTICLE_UMBRELLA_REFLECT);
				Die();
			}
			else if (aUmbrellaPlant->mState != PlantState::STATE_UMBRELLA_TRIGGERED)
			{
				mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);
				aUmbrellaPlant->DoSpecial();
			}
		}
		else
		{
			aPlant->mPlantHealth -= GetProjectileDef().mDamage;
			aPlant->mEatenFlashCountdown = max(aPlant->mEatenFlashCountdown, 25);
			mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
			Die();
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		int aBeforeGargantuarCount = mBoard->GetLiveGargantuarCount();
		mBoard->KillAllZombiesInRadius(mRow, mPosX + 80, mPosY + 40, 115, 1, true, mDamageRangeFlags);
		int aAfterGargantuarCount = mBoard->GetLiveGargantuarCount();
		int killedGargantuars = aBeforeGargantuarCount - aAfterGargantuarCount;
		if (killedGargantuars > 0) {
			mBoard->mGargantuarsKillsByCornCob += killedGargantuars;
		}

		if (mBoard->mGargantuarsKillsByCornCob >= 2) {
			ReportAchievement::GiveAchievement(mApp, PopcornParty, true);
		}

		DoImpact(nullptr);
	}
	else
	{
		DoImpact(aZombie);
	}
}

//0x46D890
void Projectile::UpdateNormalMotion()
{
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_HOMING)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mTargetZombieID);
		if (aZombie && aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			SexyVector2 aTargetCenter(aZombie->ZombieTargetLeadX(0.0f), aZombieRect.mY + aZombieRect.mHeight / 2);
			SexyVector2 aProjectileCenter(mPosX + mWidth / 2, mPosY + mHeight / 2);
			SexyVector2 aToTarget = (aTargetCenter - aProjectileCenter).Normalize();
			SexyVector2 aMotion(mVelX, mVelY);

			aMotion += aToTarget * (0.001f * mProjectileAge);
			aMotion = aMotion.Normalize();
			aMotion *= 2.0f;

			mVelX = aMotion.x;
			mVelY = aMotion.y;
			mRotation = -atan2(mVelY, mVelX);
		}

		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;
		mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR)
	{
		mPosY += mVelY;
		mPosX += mVelX;
		mShadowY += mVelY;

		if (mVelY != 0.0f)
		{
			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
		}
	}
	else if (mMotionType == ProjectileMotion::MOTION_STAR_EXPLODE_CLOCKWISE ||
		mMotionType == ProjectileMotion::MOTION_STAR_EXPLODE_COUNTER_CLOCKWISE)
	{
		const float aOutwardWeight = 0.35f;
		const float aTangentialWeight = 1.0f;

		float aSpeed = sqrtf(mVelX * mVelX + mVelY * mVelY);
		if (aSpeed <= 0.001f)
		{
			return;
		}

		float aFromOriginX = mPosX - mCurveOriginX;
		float aFromOriginY = mPosY - mCurveOriginY;
		float aDistance = sqrtf(
			aFromOriginX * aFromOriginX +
			aFromOriginY * aFromOriginY
		);

		float aRadialX;
		float aRadialY;

		if (aDistance > 0.001f)
		{
			aRadialX = aFromOriginX / aDistance;
			aRadialY = aFromOriginY / aDistance;
		}
		else
		{
			float aVelocityDirectionLength = sqrtf(
				mVelX * mVelX + mVelY * mVelY
			);

			aRadialX = mVelX / aVelocityDirectionLength;
			aRadialY = mVelY / aVelocityDirectionLength;
		}

		float aTangentialX;
		float aTangentialY;

		if (mMotionType == ProjectileMotion::MOTION_STAR_EXPLODE_CLOCKWISE)
		{
			aTangentialX = aRadialY;
			aTangentialY = -aRadialX;
		}
		else
		{
			aTangentialX = -aRadialY;
			aTangentialY = aRadialX;
		}

		float aNewVelX =
			aRadialX * aOutwardWeight +
			aTangentialX * aTangentialWeight;

		float aNewVelY =
			aRadialY * aOutwardWeight +
			aTangentialY * aTangentialWeight;

		float aNewSpeed = sqrtf(
			aNewVelX * aNewVelX +
			aNewVelY * aNewVelY
		);

		// Conserva la velocidad lineal original.
		mVelX = aNewVelX / aNewSpeed * aSpeed;
		mVelY = aNewVelY / aNewSpeed * aSpeed;

		mPosX += mVelX;
		mPosY += mVelY;
		mShadowY += mVelY;

		if (mVelY != 0.0f)
		{
			mRow = mBoard->PixelToGridYKeepOnBoard(mPosX, mPosY);
		}
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX += 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		if (mVelZ < 0.0f)
		{
			mVelZ += 0.002f;
			mVelZ = min(mVelZ, 0.0f);
			mPosY += mVelZ;
			mRotation = 0.3f - 0.7f * mVelZ * PI * 0.25f;
		}
		mPosX += 0.4f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		if (mProjectileAge < 60)
		{
			mPosY -= 0.5f;
		}
		mPosX -= 3.33f;
	}
	else if (mMotionType == ProjectileMotion::MOTION_THREEPEATER)
	{
		mPosX += 3.33f;
		mPosY += mVelY;
		mVelY *= 0.97f;
		mShadowY += mVelY;
	}
	else
	{
		mPosX += 3.33f;
	}

	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY)
	{
		if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
		{
			mVelZ += 0.004f;
		}
		else
		{
			mVelZ += 0.2f;
		}

		mPosY += mVelZ;
	}

	CheckForCollision();
	CheckForHighGround();
}

//0x46DC70
void Projectile::UpdateMotion()
{
	if (mAnimTicksPerFrame > 0)
	{
		mAnimCounter = (mAnimCounter + 1) % (mNumFrames * mAnimTicksPerFrame);
		mFrame = mAnimCounter / mAnimTicksPerFrame;
	}

	int aOldRow = mRow;
	float aOldY = mBoard->GetPosYBasedOnRow(mPosX, mRow);
	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		UpdateLobMotion();
	}
	else
	{
		UpdateNormalMotion();
	}

	float aSlopeHeightChange = mBoard->GetPosYBasedOnRow(mPosX, aOldRow) - aOldY;
#ifdef DO_FIX_BUGS
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aSlopeHeightChange = 0.0f;  // 修复“上界之风”
	}
#endif
	if (mMotionType == ProjectileMotion::MOTION_FLOAT_OVER)
	{
		mPosY += aSlopeHeightChange;
	}
	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		mPosY += aSlopeHeightChange;
		mPosZ -= aSlopeHeightChange;
	}
	mShadowY += aSlopeHeightChange;
	mX = (int)mPosX;
	mY = (int)(mPosY + mPosZ);
}

//0x46DD30
void Projectile::PlayImpactSound(Zombie* theZombie)
{
	bool aPlayHelmSound = true;
	bool aPlaySplatSound = true;
	if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		mApp->PlayFoley(FoleyType::FOLEY_KERNEL_SPLAT);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		mApp->PlayFoley(FoleyType::FOLEY_BUTTER);
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && IsSplashDamage(theZombie))
	{
		mApp->PlayFoley(FoleyType::FOLEY_IGNITE);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		mApp->PlayFoley(FoleyType::FOLEY_IGNITE);
		aPlayHelmSound = false;
		aPlaySplatSound = false;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mApp->PlayFoley(FoleyType::FOLEY_MELONIMPACT);
		aPlaySplatSound = false;
	}

	if (aPlayHelmSound && theZombie)
	{
		if (theZombie->mHelmType == HELMTYPE_BUCKET)
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
			aPlaySplatSound = false;
		}
		else if (theZombie->mHelmType == HELMTYPE_TRAFFIC_CONE || theZombie->mHelmType == HELMTYPE_DIGGER || theZombie->mHelmType == HELMTYPE_FOOTBALL)
		{
			mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
		}
	}

	if (aPlaySplatSound)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
	}
}

//0x46E000
void Projectile::DoImpact(Zombie* theZombie)
{
	PlayImpactSound(theZombie);

	// Lightning special handling: apply damage, then bounce to a nearby zombie within 3x3 tiles of the just-hit zombie.
	if (mProjectileType == ProjectileType::PROJECTILE_LIGHTNING && theZombie != nullptr)
	{
		// Apply current damage to this zombie (first hit uses full mCurrentDamage)
		unsigned int aDamageFlags = GetDamageFlags(theZombie);
		int theDamage = theZombie->IsMetal() ? mCurrentDamage + mCurrentDamage/2 : mCurrentDamage;
		theZombie->TakeDamage(theDamage, aDamageFlags);

		// Record this zombie as hit so lightning never hits the same target twice
		unsigned int hitID = mBoard->mZombies.DataArrayGetID(theZombie);
		bool alreadyHit = false;
		for (int i = 0; i < mNumPierced; ++i)
		{
			if (mPiercedZombies[i] == hitID)
			{
				alreadyHit = true;
				break;
			}
		}
		if (!alreadyHit)
		{
			if (mNumPierced < (int)(sizeof(mPiercedZombies) / sizeof(mPiercedZombies[0])))
			{
				mPiercedZombies[mNumPierced++] = hitID;
			}
		}

		// If no bounces left, finish here.
		if (mLightningBounces <= 0)
		{
			Die();
			return;
		}

		// Find next nearby zombie within 3x3 tile area centered on the just-hit zombie (grid dx/dy <= 1).
		Rect srcRect = theZombie->GetZombieRect();
		int centerGridX = mBoard->PixelToGridXKeepOnBoard(srcRect.mX + srcRect.mWidth / 2, srcRect.mY);
		int centerRow = theZombie->mRow;

		Zombie* best = nullptr;
		float bestDistSq = FLT_MAX;
		Zombie* iter = nullptr;
		while (mBoard->IterateZombies(iter))
		{
			if (iter == nullptr || iter->IsDeadOrDying())
				continue;

			// Must be hittable by this projectile's damage mask
			if (!iter->EffectedByDamage((unsigned int)mDamageRangeFlags))
				continue;

			// Skip already hit zombies
			unsigned int iterID = mBoard->mZombies.DataArrayGetID(iter);
			bool wasHit = false;
			for (int i = 0; i < mNumPierced; ++i)
			{
				if (mPiercedZombies[i] == iterID)
				{
					wasHit = true;
					break;
				}
			}
			if (wasHit)
				continue;

			// Candidate must be inside 3x3 centered on the current hit (dx/dy <= 1)
			Rect candRect = iter->GetZombieRect();
			int candGridX = mBoard->PixelToGridXKeepOnBoard(candRect.mX + candRect.mWidth / 2, candRect.mY);
			int candRow = iter->mRow;
			int dx = abs(candGridX - centerGridX);
			int dy = abs(candRow - centerRow);
			if (dx <= 1 && dy <= 1)
			{
				// choose nearest by center distance to the current hit zombie
				float cx = candRect.mX + candRect.mWidth * 0.5f;
				float cy = candRect.mY + candRect.mHeight * 0.5f;
				float ox = srcRect.mX + srcRect.mWidth * 0.5f;
				float oy = srcRect.mY + srcRect.mHeight * 0.5f;
				float distSq = (cx - ox) * (cx - ox) + (cy - oy) * (cy - oy);
				if (distSq < bestDistSq)
				{
					bestDistSq = distSq;
					best = iter;
				}
			}
		}

		// If found a next target, consume one bounce, halve damage and retarget (homing).
		if (best != nullptr)
		{
			// consume bounce
			--mLightningBounces;

			// halve damage for subsequent hits (minimum 1)
			theDamage = max(1, theDamage / 2);

			if (mNumPierced < (int)(sizeof(mPiercedZombies) / sizeof(mPiercedZombies[0])))
			{
				// store as unsigned int id for pierced list
				unsigned int nextID = mBoard->mZombies.DataArrayGetID(best);
				mPiercedZombies[mNumPierced++] = nextID;
			}

			// retarget projectile to new zombie using homing motion
			// mTargetZombieID = nextID; // mismatched type (unsigned int -> ZombieID)
			mTargetZombieID = mBoard->ZombieGetID(best);
			mMotionType = ProjectileMotion::MOTION_HOMING;

			// set an initial velocity toward the new target to avoid teleporting behavior
			Rect targetRect = best->GetZombieRect();
			float targetX = best->ZombieTargetLeadX(0.0f);
			float targetY = targetRect.mY + targetRect.mHeight * 0.5f;
			float vx = targetX - (mPosX + mWidth * 0.5f);
			float vy = targetY - (mPosY + mHeight * 0.5f);
			float len = sqrtf(vx * vx + vy * vy);
			if (len > 1e-4f)
			{
				vx /= len;
				vy /= len;
				mVelX = vx * 2.0f;
				mVelY = vy * 2.0f;
			}
			else
			{
				mVelX = 2.0f;
				mVelY = 0.0f;
			}

			// reset projectile age so homing smoothing works predictably
			mProjectileAge = 1;

			// keep projectile alive for the next hit
			return;
		}

		// no next target found -> end projectile
		Die();
		return;
	}

	// For pierced spike: ensure each zombie is hit only once.
	if ((mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE || mProjectileType == ProjectileType::PROJECTILE_ACID) && theZombie != nullptr)
	{
		unsigned int theZombieID = mBoard->mZombies.DataArrayGetID(theZombie);
		// Already pierced this zombie? do nothing.
		for (int i = 0; i < mNumPierced; ++i)
		{
			if (mPiercedZombies[i] == theZombieID)
				return;
		}
		// Otherwise proceed to apply damage and then record the id below.
	}

	if (IsSplashDamage(theZombie))
	{
		if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL && theZombie)
		{
			theZombie->RemoveColdEffects();
		}
		if (mProjectileType == ProjectileType::PROJECTILE_PEPPER && theZombie)
		{
			theZombie->RemoveColdEffects();
		}
		DoSplashDamage(theZombie);
	}
	else if (theZombie)
	{
		unsigned int aDamageFlags = GetDamageFlags(theZombie);
		int aDamage = GetProjectileDef().mDamage;
		if (mProjectileType == ProjectileType::PROJECTILE_ACID && mAcidSplashDone)
		{
			aDamage = max(1, aDamage / 2);  // second impact deals half damage
		}
		theZombie->TakeDamage(aDamage, aDamageFlags);
	}

	// First impact of an acid projectile: acidify nearby zombies and shrink the projectile.
	if (mProjectileType == ProjectileType::PROJECTILE_ACID && theZombie != nullptr && !mAcidSplashDone)
	{
		DoAcidSplash(theZombie);
	}

	// If this was a pierced spike and we hit a zombie, record it and enforce max targets.
	if (mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE && theZombie != nullptr)
	{
		unsigned int theZombieID = mBoard->mZombies.DataArrayGetID(theZombie);
		if (mNumPierced < MAX_PIERCED)
		{
			mPiercedZombies[mNumPierced] = theZombieID;
			mNumPierced++;
		}
		// Once we've hit MAX_PIERCED distinct zombies, end the projectile.
		if (mNumPierced >= MAX_PIERCED)
		{
			Die();
			return;
		}
	}
	if (mProjectileType == ProjectileType::PROJECTILE_ACID && theZombie != nullptr)
	{
		unsigned int theZombieID = mBoard->mZombies.DataArrayGetID(theZombie);
		if (mNumPierced < MAX_PIERCED_FOR_ACID)
		{
			mPiercedZombies[mNumPierced] = theZombieID;
			mNumPierced++;
		}
		// Once we've hit MAX_PIERCED distinct zombies, end the projectile.
		if (mNumPierced >= MAX_PIERCED_FOR_ACID)
		{
			Die();
			return;
		}
	}

	float aLastPosX = mPosX - mVelX;
	float aLastPosY = mPosY + mPosZ - mVelY - mVelZ;
	ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
	float aSplatPosX = mPosX + 12.0f;
	float aSplatPosY = mPosY + 12.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_MELON)
	{
		mApp->AddTodParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MELONSPLASH);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		mApp->AddTodParticle(aLastPosX + 30.0f, aLastPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_WINTERMELON);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GROUND, mCobTargetRow, 2);
		mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, aRenderOrder, ParticleEffect::PARTICLE_BLASTMARK);
		mApp->AddTodParticle(mPosX + 80.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_POPCORNSPLASH);
		mApp->PlaySample(SOUND_DOOMSHROOM);
		mBoard->ShakeBoard(3, -4);
		ExplodeMoreProjectiles(8, 1.5f, theZombie, ProjectileType::PROJECTILE_WINTERMELON, ProjectileMotion::MOTION_STAR_EXPLODE_CLOCKWISE, mPosX + 70.0f, mPosY);
		ExplodeMoreProjectiles(8, 1.0f, theZombie, ProjectileType::PROJECTILE_WINTERMELON, ProjectileMotion::MOTION_STAR_EXPLODE_COUNTER_CLOCKWISE, mPosX + 70.0f, mPosY);
		ExplodeMoreProjectiles(10, 2.0f, theZombie, ProjectileType::PROJECTILE_WINTERMELON, ProjectileMotion::MOTION_STAR, mPosX + 70.0f, mPosY);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEA)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_PEA_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_SNOWPEA_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		if (IsSplashDamage(theZombie))
		{
			Reanimation* aFireReanim = mApp->AddReanimation(mPosX + 38.0f, mPosY - 20.0f, mRenderOrder + 1, ReanimationType::REANIM_JALAPENO_FIRE);
			aFireReanim->mAnimTime = 0.25f;
			aFireReanim->mAnimRate = 24.0f;
			aFireReanim->OverrideScale(0.7f, 0.4f);
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_ACID_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		if (IsSplashDamage(theZombie))
		{
			Reanimation* aFireReanim = mApp->AddReanimation(mPosX + 38.0f, mPosY - 20.0f, mRenderOrder + 1, ReanimationType::REANIM_JALAPENO_FIRE);
			aFireReanim->mAnimTime = 0.25f;
			aFireReanim->mAnimRate = 24.0f;
			aFireReanim->OverrideScale(0.7f, 0.4f);
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		aEffect = ParticleEffect::PARTICLE_STAR_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF)
	{
		aSplatPosX -= 20.0f;
		aEffect = ParticleEffect::PARTICLE_PUFF_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF)
	{
		aSplatPosX -= 20.0f;
		aEffect = ParticleEffect::PARTICLE_SEA_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE)
	{
		aSplatPosX = aLastPosX - 38.0f;
		aSplatPosY = aLastPosY + 23.0f;
		aEffect = ParticleEffect::PARTICLE_CABBAGE_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		aSplatPosX = aLastPosX - 38.0f;
		aSplatPosY = aLastPosY + 23.0f;
		aEffect = ParticleEffect::PARTICLE_KERNEL_SPLAT;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		aSplatPosX = aLastPosX - 20.0f;
		aSplatPosY = aLastPosY + 63.0f;
		aEffect = ParticleEffect::PARTICLE_BUTTER_SPLAT;

		if (theZombie)
		{
			theZombie->ApplyButter();
		}
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE || mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE)
	{
		aSplatPosX -= 15.0f;
		aEffect = ParticleEffect::PARTICLE_SPIKE_SPLAT;
	}

	if (aEffect != ParticleEffect::PARTICLE_NONE)
	{
		if (theZombie && theZombie->mZombieType != ZOMBIE_BOSS)
		{
			float aPosX = aSplatPosX + 52.0f - theZombie->mX;
			float aPosY = aSplatPosY - theZombie->mY
#ifdef DO_FIX_BUGS
				+ theZombie->mAltitude
#endif
				;
			if (theZombie->mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || theZombie->mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
			{
				aPosY += 60.0f;
			}
			if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			{
				aPosX -= 80.0f;
			}
			else if (mPosX > theZombie->mX + 40 && mMotionType != ProjectileMotion::MOTION_LOBBED)
			{
				aPosX -= 60.0f;
			}

			aPosY = ClampFloat(aPosY, 20.0f, 100.0f);
			theZombie->AddAttachedParticle(aPosX, aPosY, aEffect);
		}
		else
		{
			mApp->AddTodParticle(aSplatPosX, aSplatPosY, mRenderOrder + 1, aEffect);
		}
	}

	if (theZombie && (mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE || mProjectileType == ProjectileType::PROJECTILE_ACID))
	{
		unsigned int theZombieID = mBoard->mZombies.DataArrayGetID(theZombie);
		bool isAlreadyPierced = false;

		if (mNumPierced > 0)
		{
			for (int i = 0; i < mNumPierced; i++)
			{
				if (mPiercedZombies[i] == theZombieID)
				{
					isAlreadyPierced = true;
					break;
				}
			}
		}

		if (isAlreadyPierced)
		{
			return;
		}
		else
		{
			mPiercedZombies[mNumPierced] = theZombieID;
		}
		return;
		mNumPierced++;
	}

	

	if (mHasImpactAnimation) {
		mIsPlayingImpactAnimation = true;
		AttachmentDie(mAttachmentID);

		mAnimCounter = 0;
		mNumFrames = 2;
		mAnimOffset = 8;
		if (mProjectileType == ProjectileType::PROJECTILE_LETTUCE)
		{
			mY -= 30.0f;
		}
	}
	else {
		Die();
	}

	if (theZombie && mProjectileType == ProjectileType::PROJECTILE_PEA &&
		theZombie->mZombieType == ZombieType::ZOMBIE_DOOR &&
		theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			return;
			float aOriginX = mPosX - 9.0f;
			float aOriginY = mPosY + 6.0f;

			//mApp->PlaySample(SOUND_BOING); // Boing sound woah


			Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
			aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
		
	}
	if (theZombie && mProjectileType == ProjectileType::PROJECTILE_SNOWPEA &&
		theZombie->mZombieType == ZombieType::ZOMBIE_DOOR &&
		theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			return;
		float aOriginX = mPosX - 8.75f;
		float aOriginY = mPosY + 6.0f;

		//mApp->PlaySample(SOUND_BOING); // Boing sound woah


		Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA);
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
	}
	if (theZombie && mProjectileType == ProjectileType::PROJECTILE_PUFF &&
		theZombie->mZombieType == ZombieType::ZOMBIE_DOOR &&
		theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			return;
		float aOriginX = mPosX - 9.0f;
		float aOriginY = mPosY + 6.0f;

		//mApp->PlaySample(SOUND_BOING); // Boing sound woah


		Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM);
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
	}
	if (theZombie && mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF &&
		theZombie->mZombieType == ZombieType::ZOMBIE_DOOR &&
		theZombie->mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
			return;
		float aOriginX = mPosX - 9.0f;
		float aOriginY = mPosY + 6.0f;

		//mApp->PlaySample(SOUND_BOING); // Boing sound woah


		Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_SEA_PUFF);
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
	}
}

//0x46E460
void Projectile::Update()
{
	mProjectileAge++;
	if (mApp->mGameScene != GameScenes::SCENE_PLAYING && !mBoard->mCutScene->ShouldRunUpsellBoard())
		return;

	int aTime = 20;
	if (mProjectileType == ProjectileType::PROJECTILE_PEA || 
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || 
		mProjectileType == ProjectileType::PROJECTILE_CABBAGE || 
		mProjectileType == ProjectileType::PROJECTILE_MELON || 
		mProjectileType == ProjectileType::PROJECTILE_WINTERMELON || 
		mProjectileType == ProjectileType::PROJECTILE_KERNEL || 
		mProjectileType == ProjectileType::PROJECTILE_BUTTER || 
		mProjectileType == ProjectileType::PROJECTILE_COBBIG || 
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA || 
		mProjectileType == ProjectileType::PROJECTILE_SPIKE ||
		mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		aTime = 0;
	}
	if (mProjectileAge > aTime)
	{
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
	}

	if (mClickBackoffCounter > 0)
	{
		mClickBackoffCounter--;
	}
	mRotation += mRotationSpeed;

	if (mIsPlayingImpactAnimation) {
		if (mAnimTicksPerFrame > 0)
		{
			mAnimCounter = (mAnimCounter + 1) % (mNumFrames * mAnimTicksPerFrame);
			mFrame = mAnimOffset + mAnimCounter / mAnimTicksPerFrame;
			
			if (mAnimCounter == 0) {
				Die();
			}
		}
	}
	else {
		UpdateMotion();
		AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY + mPosZ);
	}
}

//0x46E540
void Projectile::Draw(Graphics* g)
{
	const ProjectileDefinition& aProjectileDef = GetProjectileDef();

	Image* aImage;
	float aScale = 1.0f;
	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		aImage = IMAGE_REANIM_COBCANNON_COB;
		aScale = 0.9f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEA || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA)
	{
		aImage = IMAGE_PROJECTILEPEA;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SNOWPEA)
	{
		aImage = IMAGE_PROJECTILESNOWPEA;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA)
	{
		aImage = IMAGE_PROJECTILESNOWPEAFLIPPED;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PEPPER)
	{
		aImage = IMAGE_PROJECTILEPEPPER;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		aImage = nullptr;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		aImage = nullptr;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE || mProjectileType == ProjectileType::PROJECTILE_PIERCED_SPIKE)
	{
		aImage = IMAGE_PROJECTILECACTUS;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_STAR)
	{
		aImage = IMAGE_PROJECTILE_STAR;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_PUFF || mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		aImage = IMAGE_PUFFSHROOM_PUFF1;
		aScale = TodAnimateCurveFloat(0, 30, mProjectileAge, 0.3f, 1.0f, TodCurves::CURVE_LINEAR);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF)
	{
		aImage = IMAGE_PUFFSHROOM_PUFF4;
		aScale = TodAnimateCurveFloat(0, 30, mProjectileAge, 0.3f, 1.0f, TodCurves::CURVE_LINEAR);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BASKETBALL)
	{
		aImage = IMAGE_REANIM_ZOMBIE_CATAPULT_BASKETBALL;
		aScale = 1.1f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_CABBAGE)
	{
		aImage = IMAGE_REANIM_CABBAGEPULT_CABBAGE;
		aScale = 1.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_KERNEL)
	{
		aImage = IMAGE_REANIM_CORNPULT_KERNAL;
		aScale = 0.95f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_BUTTER)
	{
		aImage = IMAGE_REANIM_CORNPULT_BUTTER;
		aScale = 0.8f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON)
	{
		aImage = IMAGE_REANIM_MELONPULT_MELON;
		aScale = 1.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		aImage = IMAGE_REANIM_WINTERMELON_PROJECTILE;
		aScale = 1.0f;
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_LIGHTNING)
	{
		aImage = nullptr;
	}
	else
	{
		//TOD_ASSERT();
		aImage = IMAGE_PROJECTILE;
		aScale = 1.0f;
	}

	bool aMirror = false;
	if (mMotionType == ProjectileMotion::MOTION_BEE_BACKWARDS)
	{
		aMirror = true;
	}

	if (aImage)
	{
		TOD_ASSERT(aProjectileDef.mImageRow < aImage->mNumRows);
		TOD_ASSERT(mFrame < aImage->mNumCols);

		int aCelWidth = aImage->GetCelWidth();
		int aCelHeight = aImage->GetCelHeight();
		Rect aSrcRect(aCelWidth * mFrame, aCelHeight * aProjectileDef.mImageRow, aCelWidth, aCelHeight);
		if (FloatApproxEqual(mRotation, 0.0f) && FloatApproxEqual(aScale, 1.0f))
		{
			Rect aDestRect(0, 0, aCelWidth, aCelHeight);
			g->DrawImageMirror(aImage, aDestRect, aSrcRect, aMirror);
		}
		else
		{
			float aOffsetX = mPosX + aCelWidth * 0.5f;
			float aOffsetY = mPosZ + mPosY + aCelHeight * 0.5f;
			SexyTransform2D aTransform;
			TodScaleRotateTransformMatrix(aTransform, aOffsetX + mBoard->mX, aOffsetY + mBoard->mY, mRotation, aScale, aScale);
			TodBltMatrix(g, aImage, aTransform, g->mClipRect, Color::White, g->mDrawMode, aSrcRect);
		}
	}

	if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
	{
		Graphics theParticleGraphics(*g);
		MakeParentGraphicsFrame(&theParticleGraphics);
		AttachmentDraw(mAttachmentID, &theParticleGraphics, false);
	}
}

//0x46E8C0
void Projectile::DrawShadow(Graphics* g)
{
	if (mProjectileType == ProjectileType::PROJECTILE_LIGHTNING)
		return;

	if (mIsPlayingImpactAnimation)	return;

	int aCelCol = 0;
	float aScale = 1.0f;
	float aStretch = 1.0f;
	float aOffsetX = mPosX - mX;
	float aOffsetY = mPosY - mY;

	int aGridX = mBoard->PixelToGridXKeepOnBoard(mX, mY);
	bool isHighGround = false;
	if (mBoard->mGridSquareType[aGridX][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND)
	{
		isHighGround = true;
	}
	if (mOnHighGround && !isHighGround)
	{
		aOffsetY += HIGH_GROUND_HEIGHT;
	}
	else if (!mOnHighGround && isHighGround)
	{
		aOffsetY -= HIGH_GROUND_HEIGHT;
	}

	if (mBoard->StageIsNight())
	{
		aCelCol = 1;
	}

	switch (mProjectileType)
	{
	case ProjectileType::PROJECTILE_PEA:
	case ProjectileType::PROJECTILE_ZOMBIE_PEA:
		aOffsetX += 3.0f;
		break;

	case ProjectileType::PROJECTILE_SNOWPEA:
	case ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA:
		aOffsetX += -1.0f;
		aScale = 1.3f;
		break;

	case ProjectileType::PROJECTILE_STAR:
		aOffsetX += 7.0f;
		break;

	case ProjectileType::PROJECTILE_CABBAGE:
	case ProjectileType::PROJECTILE_KERNEL:
	case ProjectileType::PROJECTILE_BUTTER:
	case ProjectileType::PROJECTILE_MELON:
	case ProjectileType::PROJECTILE_WINTERMELON:
	case ProjectileType::PROJECTILE_PEPPER:
		aOffsetX += 3.0f;
		aOffsetY += 10.0f;
		aScale = 1.6f;
		break;

	case ProjectileType::PROJECTILE_PUFF:
	case ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM:
	case ProjectileType::PROJECTILE_SEA_PUFF:
		return;

	case ProjectileType::PROJECTILE_COBBIG:
		aScale = 1.0f;
		aStretch = 3.0f;
		aOffsetX += 57.0f;
		break;

	case ProjectileType::PROJECTILE_FIREBALL:
		aScale = 1.4f;
	case ProjectileType::PROJECTILE_ACID:
		aScale = 1.8f * mAcidScale;
		aOffsetX -= 12.0f;
		break;
	}

	if (mMotionType == ProjectileMotion::MOTION_LOBBED)
	{
		float aHeight = ClampFloat(-mPosZ, 0.0f, 200.0f);
		aScale *= 200.0f / (aHeight + 200.0f);
	}

	if (mProjectileType == ProjectileType::PROJECTILE_COBBIG) {
		if (mVelZ > 0)	g->DrawImageF(IMAGE_COBCANNON_TARGET_SHADOW, aOffsetX - 15, (mShadowY - mPosY + aOffsetY) - 37);
		else return;
	}

	TodDrawImageCelScaledF(g, IMAGE_PEA_SHADOWS, aOffsetX, (mShadowY - mPosY + aOffsetY), aCelCol, 0, aScale * aStretch, aScale);
}

void Projectile::DoAcidSplash(Zombie* theZombie)
{
	mAcidSplashDone = true;

	// Apply acid to every zombie within 3 tiles of the impact, in the same row.
	const float aRange = 3.0f * 40.0f;
	float aImpactX = mPosX + mWidth * 0.5f;
	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (aZombie == theZombie || aZombie->mRow != mRow)
			continue;
		if (!aZombie->EffectedByDamage((unsigned int)mDamageRangeFlags))
			continue;

		Rect aRect = aZombie->GetZombieRect();
		float aCenterX = aRect.mX + aRect.mWidth * 0.5f;
		if (fabsf(aCenterX - aImpactX) <= aRange)
		{
			aZombie->ApplyAcid();
		}
	}

	// Shrink the projectile to half size for the second impact.
	mAcidScale = 0.5f;
	AttachmentOverrideScale(mAttachmentID, 0.5f);  // particle trail
	// The attachment only moves the reanimation's translation each frame (SetPosition), so the scale persists.
	// mOffset must stay a pure translation: it is applied to the projectile position as a point.
	Reanimation* aReanim = FindReanimAttachment(mAttachmentID);
	AttachEffect* aEffect = FindFirstAttachment(mAttachmentID);
	if (aReanim && aEffect && aEffect->mEffectType == EffectType::EFFECT_REANIM)
	{
		aReanim->OverrideScale(0.75f, 0.75f);
		aEffect->mOffset.m02 += 15.5f;  // keep the sprite centred while scaling
		aEffect->mOffset.m12 += 12.5f;
	}
}

//0x46EB20
void Projectile::Die()
{
	mDead = true;

	if (mProjectileType == ProjectileType::PROJECTILE_PUFF || mProjectileType == ProjectileType::PROJECTILE_SNOWPEA || mProjectileType == ProjectileType::PROJECTILE_SEA_PUFF)
	{
		AttachmentCrossFade(mAttachmentID, "FadeOut");
		AttachmentDetach(mAttachmentID);
	}
	else
	{
		AttachmentDie(mAttachmentID);
	}
}

//0x46EBC0
Rect Projectile::GetProjectileRect()
{
	if (mProjectileType == ProjectileType::PROJECTILE_PEA || 
		mProjectileType == ProjectileType::PROJECTILE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA ||
		mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PUFFSHROOM)
	{
		return Rect(mX - 15, mY, mWidth + 15, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_COBBIG)
	{
		return Rect(mX + mWidth / 2 - 115, mY + mHeight / 2 - 115, 230, 230);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_MELON || mProjectileType == ProjectileType::PROJECTILE_WINTERMELON)
	{
		return Rect(mX + 20, mY, 60, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_FIREBALL)
	{
		return Rect(mX, mY, mWidth - 10, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_ACID)
	{
		return Rect(mX, mY, mWidth - 10, mHeight);
	}
	else if (mProjectileType == ProjectileType::PROJECTILE_SPIKE)
	{
		return Rect(mX - 25, mY, mWidth + 25, mHeight);
	}
	else
	{
		return Rect(mX, mY, mWidth, mHeight);
	}
}

//0x46ECB0
void Projectile::ConvertToFireball(int theGridX)
{
	if (mHitTorchwoodGridX == theGridX)
		return;

	mProjectileType = ProjectileType::PROJECTILE_FIREBALL;
	mHitTorchwoodGridX = theGridX;
	mApp->PlayFoley(FoleyType::FOLEY_FIREPEA);

	float aOffsetX = -25.0f;
	float aOffsetY = -25.0f;
	Reanimation* aFirePeaReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FIRE_PEA);
	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		aFirePeaReanim->OverrideScale(-1.0f, 1.0f);
		aOffsetX += 80.0f;
	}

	aFirePeaReanim->SetPosition(mPosX + aOffsetX, mPosY + aOffsetY);
	aFirePeaReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aFirePeaReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
	AttachReanim(mAttachmentID, aFirePeaReanim, aOffsetX, aOffsetY);
}

void Projectile::ConvertToAcid(int theGridX)
{
	if (mHitTorchwoodGridX == theGridX)
		return;
	mProjectileType = ProjectileType::PROJECTILE_ACID;
	mHitTorchwoodGridX = theGridX;
	mApp->PlayFoley(FoleyType::FOLEY_THROW);
	float aOffsetX = -20.0f;
	float aOffsetY = -40.0f;
	Reanimation* aAcidPeaReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ACID);

	if (mMotionType == ProjectileMotion::MOTION_BACKWARDS)
	{
		aAcidPeaReanim->OverrideScale(-1.5f, 1.5f);
		aOffsetX += 80.0f;
	}
	aAcidPeaReanim->OverrideScale(1.5f, 1.5f);
	aAcidPeaReanim->SetPosition(mPosX + aOffsetX, mPosY + aOffsetY);
	aAcidPeaReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aAcidPeaReanim->mAnimRate = RandRangeFloat(50.0f, 80.0f);
	AttachReanim(mAttachmentID, aAcidPeaReanim, aOffsetX, aOffsetY);
}

//0x46EE00
void Projectile::ConvertToPea(int theGridX)
{
	if (mHitTorchwoodGridX == theGridX)
		return;

	AttachmentDie(mAttachmentID);
	mProjectileType = ProjectileType::PROJECTILE_PEA;
	mHitTorchwoodGridX = theGridX;
	mApp->PlayFoley(FoleyType::FOLEY_THROW);
}

ProjectileDefinition& Projectile::GetProjectileDef()
{
	ProjectileDefinition& aProjectileDef = gProjectileDefinition[(int)mProjectileType];
	TOD_ASSERT(aProjectileDef.mProjectileType == mProjectileType);

	return aProjectileDef;
}
