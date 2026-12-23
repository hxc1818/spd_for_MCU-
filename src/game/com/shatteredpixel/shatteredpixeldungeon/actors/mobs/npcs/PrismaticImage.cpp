// SPD-MCU -- port of ...actors.mobs.npcs.PrismaticImage (SPN v4.0.3),
// implementation. PrismaticImage.h owns the scope and the seam notes.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/PrismaticImage.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PrismaticGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/PrismaticSprite.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace npcs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage";

const char* const kToxicGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.ToxicGas";
const char* const kCorrosiveGas =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kPrismaticGuardName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PrismaticGuard";

// Java: private static final String HEROID = "hero_id"; (:127)
// private static final String TIMER = "timer"; (:128)
const char* const HEROID = "hero_id";
const char* const TIMER = "timer";

}  // namespace

// Java's instance initializers (:49-63, :238-243).
PrismaticImage::PrismaticImage() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.PrismaticSprite";

	HP = HT = 10;
	defenseSkill_ = 1;

	alignment = Alignment::ALLY;
	intelligentAlly = true;
	state = HUNTING;

	WANDERING = spd::makeRef<Wandering>(*this);

	// before other mobs
	actPriority_ = MOB_PRIO + 1;

	immunities.add(spd::String(kToxicGas));
	immunities.add(spd::String(kCorrosiveGas));
	immunities.add(spd::String(kBurning));
	immunities.add(spd::String(kAllyBuff));
}

// Java: @Override protected boolean act() (:71-108).
bool PrismaticImage::act() {
	if (!isAlive()) {
		deathTimer--;

		if (deathTimer > 0) {
			// Java: sprite.alpha((deathTimer + 3) / 8f);
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->alpha(
					static_cast<float>(deathTimer + 3) / 8.0f);
			}
			spend(TICK);
		} else {
			destroy();
			// Java: sprite.die();
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->die();
			}
		}
		return true;
	}

	if (deathTimer != -1) {
		// Java: if (paralysed == 0) sprite.remove(CharSprite.State.PARALYSED);
		//       deathTimer = -1; sprite.resetColor();
		if (static_cast<Char&>(*this).sprite != nullptr) {
			if (paralysed == 0) {
				static_cast<Char&>(*this).sprite->remove(
					actors::sprites::CharSprite::State::PARALYSED);
			}
			static_cast<Char&>(*this).sprite->resetColor();
		}
		deathTimer = -1;
	}

	if (hero == nullptr) {
		const spd::Ref<Actor> found = Actor::findById(heroID);
		Char* const foundChar = found != nullptr ? found->asChar() : nullptr;
		hero = foundChar != nullptr ? foundChar->asHero() : nullptr;
		if (hero == nullptr) {
			destroy();
			// Java: sprite.die();
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->die();
			}
			return true;
		}
	}

	// Java: if (hero.tier() != armTier) { armTier = hero.tier();
	//     ((PrismaticSprite)sprite).updateArmor( armTier ); } (:102-105)
	if (hero->tier() != armTier) {
		armTier = hero->tier();
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<::spd::game::com::shatteredpixel::
			               shatteredpixeldungeon::actors::sprites::
			                   PrismaticSprite*>(
				static_cast<Char&>(*this).sprite)
				->updateArmor(armTier);
		}
	}

	return NPC::act();
}

// Java: @Override public void die(Object cause) (:110-120).
//
// CAUSE REDUCTION: Char::die() has no parameter in the port (Mob.h documents
// the same drop), so `cause == Chasm.class` cannot be tested. The port runs
// the else branch (the common, non-Chasm death) and the Chasm branch -- a
// plain super.die() -- is the documented difference.
void PrismaticImage::die() {
	if (deathTimer == -1) {
		deathTimer = 5;
		// Java: sprite.add(CharSprite.State.PARALYSED);
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->add(
				actors::sprites::CharSprite::State::PARALYSED);
		}
	}
}

// Java: @Override public boolean isActive() (:122-125) -- a C++ shadow.
bool PrismaticImage::isActive() const {
	return isAlive() || deathTimer > 0;
}

// Java: @Override public void storeInBundle( Bundle bundle ) (:130-135).
void PrismaticImage::storeInBundle(spd::Bundle& bundle) const {
	NPC::storeInBundle(bundle);
	bundle.putInt(HEROID, heroID);
	bundle.putInt(TIMER, deathTimer);
}

// Java: @Override public void restoreFromBundle( Bundle bundle ) (:137-142).
void PrismaticImage::restoreFromBundle(spd::Bundle& bundle) {
	NPC::restoreFromBundle(bundle);
	heroID = bundle.getInt(HEROID);
	deathTimer = bundle.getInt(TIMER);
}

// Java: public void duplicate( Hero hero, int HP ) (:144-149).
void PrismaticImage::duplicate(hero::Hero& hero, int hp) {
	this->hero = &hero;
	heroID = this->hero->id();
	this->HP = hp;
	// Java: HT = PrismaticGuard.maxHP( hero );
	HT = buffs::PrismaticGuard::maxHP(hero);
}

// Java: @Override public int damageRoll() (:151-158).
int32_t PrismaticImage::damageRoll() {
	if (hero != nullptr) {
		return watabou::utils::Random::NormalIntRange(2 + hero->lvl / 4,
		                                             4 + hero->lvl / 2);
	}
	return watabou::utils::Random::NormalIntRange(2, 4);
}

// Java: @Override public int attackSkill( Char target ) (:160-168).
int32_t PrismaticImage::attackSkill(Char* target) {
	(void)target;
	if (hero != nullptr) {
		// same base attack skill as hero, benefits from accuracy ring.
		// RingOfAccuracy.accuracyMultiplier is 1 with no ring, the only
		// representable gear state in this build.
		return static_cast<int32_t>(static_cast<float>(9 + hero->lvl) * 1.0f);
	}
	return 0;
}

// Java: @Override public int defenseSkill(Char enemy) (:170-185).
int32_t PrismaticImage::defenseSkill(Char* enemy) {
	if (hero != nullptr) {
		const int32_t baseEvasion = 4 + hero->lvl;
		int32_t heroEvasion =
			static_cast<int32_t>(static_cast<float>(4 + hero->lvl) * 1.0f);
		if (hero->belongings.armor() != nullptr) {
			heroEvasion = static_cast<int32_t>(
				hero->belongings.armor()->evasionFactor(
					*this, static_cast<float>(heroEvasion)));
		}

		// if the hero has more/less evasion, 50% of it is applied
		// includes ring of evasion and armor boosts
		return Mob::defenseSkill(enemy) * (baseEvasion + heroEvasion) / 2;
	}
	return 0;
}

// Java: @Override public int drRoll() (:187-195).
int32_t PrismaticImage::drRoll() {
	const int32_t dr = Char::drRoll();
	if (hero != nullptr) {
		return dr + hero->drRoll();
	}
	return dr;
}

// Java: @Override public int defenseProc(Char enemy, int damage)
// (:197-203).
int32_t PrismaticImage::defenseProc(Char* enemy, int32_t damage) {
	if (hero != nullptr && hero->belongings.armor() != nullptr) {
		damage = hero->belongings.armor()->proc(enemy, this, damage);
	}
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public int glyphLevel(Class<? extends Armor.Glyph> cls)
// (:205-212).
int32_t PrismaticImage::glyphLevel(const char* glyphClassName) {
	if (hero != nullptr) {
		const int32_t base = Mob::glyphLevel(glyphClassName);
		const int32_t heroLevel = hero->glyphLevel(glyphClassName);
		return base > heroLevel ? base : heroLevel;
	}
	return Mob::glyphLevel(glyphClassName);
}

// Java: @Override public int attackProc( Char enemy, int damage ) (:214-222).
int32_t PrismaticImage::attackProc(Char* enemy, int32_t damage) {
	if (enemy->asHero() == nullptr) {  // enemy instanceof Mob
		static_cast<Mob*>(enemy)->aggro(this);
	}
	return Char::attackProc(enemy, damage);
}

const char* PrismaticImage::javaClassName() const {
	return kName;
}

// Java: @Override public CharSprite sprite() (:224-236).
actors::sprites::CharSprite* PrismaticImage::sprite() {
	actors::sprites::CharSprite* const s = Mob::sprite();

	const spd::Ref<Actor> found = Actor::findById(heroID);
	Char* const foundChar = found != nullptr ? found->asChar() : nullptr;
	hero = foundChar != nullptr ? foundChar->asHero() : nullptr;
	if (hero != nullptr) {
		armTier = hero->tier();
	} else {
		armTier = 1;
	}
	if (s != nullptr) {
		static_cast<::spd::game::com::shatteredpixel::shatteredpixeldungeon::
		                actors::sprites::PrismaticSprite*>(s)
			->updateArmor(armTier);
	}
	return s;
}

// ---------------------------------------------------------------------------
// Wandering
// ---------------------------------------------------------------------------

PrismaticImage::Wandering::Wandering(PrismaticImage& image)
	: Mob::Wandering(image), image_(image) {}

// Java: @Override public boolean act(boolean enemyInFOV, boolean justAlerted)
// (:248-259).
bool PrismaticImage::Wandering::act(bool enemyInFOV, bool justAlerted) {
	if (!enemyInFOV) {
		if (image_.hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"PrismaticImage$Wandering::act(): hero is null (Java NPE'd at "
				"Buff.affect(hero, ...), PrismaticImage.java:250)");
		}
		// Java: Buff.affect(hero, PrismaticGuard.class).set(
		//           PrismaticImage.this);
		if (image_.hero->weak_from_this().expired()) {
			spd::throwJavaException(
				"IllegalStateException",
				"PrismaticImage$Wandering::act(): the hero has no shared "
				"owner, so Buff::affect cannot take a Ref<Char> "
				"(PrismaticImage.java:250)");
		}
		buffs::Buff::affect<buffs::PrismaticGuard>(
			image_.hero->shared_from_this(), kPrismaticGuardName)
			->set(image_);
		image_.destroy();
		// Java: CellEmitter.get(pos).start( Speck.factory(Speck.LIGHT),
		//       0.2f, 3 );
		effects::CellEmitter::get(image_.pos)->start(
			effects::Speck::factory(effects::Speck::LIGHT), 0.2f, 3);
		// Java: sprite.die();
		if (static_cast<Char&>(image_).sprite != nullptr) {
			static_cast<Char&>(image_).sprite->die();
		}
		// Java: Sample.INSTANCE.play( Assets.Sounds.TELEPORT );
		watabou::noosa::Sample::instance().play(Assets::Sounds::TELEPORT);
		return true;
	}
	return Mob::Wandering::act(enemyInFOV, justAlerted);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.PrismaticImage",
	PrismaticImage);

}  // namespace

}  // namespace npcs
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
