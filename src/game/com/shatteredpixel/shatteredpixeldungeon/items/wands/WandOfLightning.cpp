// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfLightning (SPN v4.0.3), implementation. WandOfLightning.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfLightning.h"

#include <algorithm>
#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning";
const char* const kLightningChargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLightning$LightningCharge";
const char* const kDwarfKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";

// Java: BuffIndicator.IMBUE (:134). ui/BuffIndicator.h does not declare it
// yet; this is Java's exact value (BuffIndicator.java:108).
constexpr int32_t kBuffIndicatorImbue = 55;

// Static-archive linkage: arc() names LightningCharge by dotted string only.
// This never-invoked thunk keeps the class in the link.
spd::Ref<WandOfLightning::LightningCharge> (*volatile const
	kLinkLightningCharge)() = []() {
	return spd::makeRef<WandOfLightning::LightningCharge>();
};

}  // namespace

WandOfLightning::WandOfLightning() {
	image_ = sprites::ItemSpriteSheet::WAND_LIGHTNING;
}

// Java (:62-64).
int WandOfLightning::min(int32_t lvl) {
	return 5 + lvl;
}

// Java (:66-68).
int WandOfLightning::max(int32_t lvl) {
	return 10 + 5 * lvl;
}

// Java (:70-103).
void WandOfLightning::onZap(const mechanics::Ballistica& bolt) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::onZap: curUser is null (Java NPE'd at "
			"curUser.alignment, WandOfLightning.java:74)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::onZap: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.water, WandOfLightning.java:84)");
	}
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::onZap: bolt.collisionPos is null (Java "
			"unboxed it, WandOfLightning.java:74)");
	}

	// for (Char ch : affected.toArray(new Char[0])) -- the copy keeps the
	// removal below safe.
	const std::vector<actors::Char*> snapshot = affected.toArray();
	for (actors::Char* ch : snapshot) {
		if (ch != curUser && ch->alignment == curUser->alignment &&
		    ch->pos != *bolt.collisionPos) {
			affected.remove(ch);
		} else if (ch->buff(kLightningChargeName) != nullptr) {
			affected.remove(ch);
		}
	}

	const float multiplier = damageMultiplier(*bolt.collisionPos);

	for (actors::Char* ch : affected) {
		if (ch == Dungeon::hero.get()) {
			// Java: PixelScene.shake(2, 0.3f);
			scenes::PixelScene::shake(2.0f, 0.3f);
		}
		// Java: ch.sprite.centerEmitter().burst(SparkParticle.FACTORY, 3)
		// and ch.sprite.flash(). CharSprite/SparkParticle are not ported and
		// the headless sprite is null, so the visual is omitted.

		wandProc(*ch, chargesPerCast());

		if (ch == curUser && ch->isAlive()) {
			ch->damage(Math::round(damageRoll() * multiplier * 0.5f),
			           actors::Char::DamageSource(kName));
			if (!curUser->isAlive()) {
				Badges::validateDeathFromFriendlyMagic();
				Dungeon::fail(spd::findClass(kName));
				utils::GLog::n(messages::Messages::get(messageClass(),
				                                      "ondeath"));
			}
		} else {
			ch->damage(Math::round(damageRoll() * multiplier),
			           actors::Char::DamageSource(kName));
		}
	}
}

// Java (:105-122).
void WandOfLightning::onHit(actors::Char* attacker, actors::Char* defender,
                            int32_t damage) {
	(void)defender;
	(void)damage;
	if (attacker == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::onHit: attacker is null (Java NPE'd at "
			"attacker.sprite, WandOfLightning.java:117)");
	}

	// lvl 0 - 25%, lvl 1 - 40%, lvl 2 - 50%.
	const float procChance =
		(static_cast<float>(buffedLvl()) + 1.0f) /
		(static_cast<float>(buffedLvl()) + 4.0f) *
		procChanceMultiplier(*attacker);

	if (com::watabou::utils::Random::Float() < procChance) {
		const float powerMulti = Math::max(1.0f, procChance);

		// FlavourBuff.prolong(attacker, LightningCharge.class, ...). The port's
		// template takes the Ref that owns the target; a stack attacker has
		// none, which Java could not express (every Char is a heap object).
		const spd::Ref<actors::Char> target =
			attacker->weak_from_this().lock();
		if (!target) {
			spd::throwJavaException(
				"IllegalStateException",
				"WandOfLightning::onHit: unmanaged Char (%s); "
				"Buff::prolong needs the shared reference Java's GC always "
				"had", attacker->javaClassName());
		}
		actors::buffs::Buff::prolong<LightningCharge>(
			target, kLightningChargeName, powerMulti * LightningCharge::DURATION);

		// Java: attacker.sprite.centerEmitter().burst(...) and flash() --
		// CharSprite/SparkParticle are not ported (headless null sprite).
		// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING) -- audio is not
		// ported either.
	}
}

// Java (:143-170). Private in Java; protected in the port for the Probe tests.
void WandOfLightning::arc(actors::Char& ch) {
	(void)kLinkLightningCharge;
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::arc: curUser is null (Java NPE'd at "
			"curUser.buff, WandOfLightning.java:147)");
	}
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::arc: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level.water, WandOfLightning.java:145)");
	}

	// Water and an active LightningCharge both widen the arc by one cell.
	int dist = Dungeon::level->water[static_cast<size_t>(ch.pos)] ? 2 : 1;
	if (curUser->buff(kLightningChargeName) != nullptr) {
		dist++;
	}

	spd::ArrayList<actors::Char*> hitThisArc;

	com::watabou::utils::PathFinder::buildDistanceMap(
		ch.pos, com::watabou::utils::BArray::not_(Dungeon::level->solid),
		dist);

	for (int i = 0; i < static_cast<int>(
	                     com::watabou::utils::PathFinder::distance.size());
	     i++) {
		if (com::watabou::utils::PathFinder::distance[static_cast<size_t>(i)] <
		    INT32_MAX) {
			actors::Char* n = actors::Actor::findChar(i);
			if (n == Dungeon::hero.get() &&
			    com::watabou::utils::PathFinder::distance[static_cast<size_t>(i)] >
			        1) {
				// the hero is only zapped if they are adjacent
				continue;
			} else if (n != nullptr && !affected.contains(n)) {
				hitThisArc.add(n);
			}
		}
	}

	affected.addAll(hitThisArc);
	for (actors::Char* hit : hitThisArc) {
		// Java: arcs.add(new Lightning.Arc(ch.sprite.center(),
		// hit.sprite.center())) -- the Lightning effect is not ported and the
		// arc list is purely visual.
		arc(*hit);
	}
}

// Java (:172-198).
void WandOfLightning::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	affected.clear();

	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::fx: Dungeon.level is null (Java NPE'd at "
			"Dungeon.level, WandOfLightning.java:180)");
	}
	if (!bolt.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::fx: bolt.collisionPos is null (Java unboxed "
			"it, WandOfLightning.java:178)");
	}

	const int32_t cell = *bolt.collisionPos;

	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr) {
		// Java (:182-184): if (ch instanceof DwarfKing)
		//   Statistics.qualifiedForBossChallengeBadge = false;
		// Char has no isInstanceOf seam; DwarfKing's nested mobs extend other
		// mobs, so the exact runtime name is Java's instanceof test.
		if (std::strcmp(ch->javaClassName(), kDwarfKingName) == 0) {
			Statistics::qualifiedForBossChallengeBadge = false;
		}

		affected.add(ch);
		// Java also adds the curUser -> ch Lightning.Arc here (visual).
		arc(*ch);
	} else {
		// Java: arcs.add(...DungeonTilemap.raisedTileCenterToWorld...) and
		// CellEmitter.center(cell).burst(SparkParticle.FACTORY, 3). Both are
		// unported visuals; nothing gameplay-visible happens on an empty cell.
	}

	// Java: curUser.sprite.parent.addToFront( new Lightning( arcs, null ) );
	// Sample.INSTANCE.play( Assets.Sounds.LIGHTNING ); -- the arc layer is
	// VFX, the sound is real.
	watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
	// Java: callback.call() -- do not wait for the effect before processing
	// damage.
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:200-213).
void WandOfLightning::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0xFFFFFF);
	particle.am = 0.6f;
	particle.setLifespan(0.6f);
	particle.acc.set(0, 10);
	particle.speed.polar(
		-watabou::utils::Random::Float(3.1415926f), 6.0f);
	particle.setSize(0.0f, 1.5f);
	particle.sizeJitter = 1.0f;
	particle.shuffleXY(1.0f);
	const float dst = watabou::utils::Random::Float(1.0f);
	particle.x -= dst;
	particle.y += dst;
}

// Java (:82-84), extracted. 0.4 + 0.6/size, or full damage when the collision
// cell is water.
float WandOfLightning::damageMultiplier(int32_t collisionPos) {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfLightning::damageMultiplier: Dungeon.level is null");
	}
	if (collisionPos < 0 || collisionPos >= Dungeon::level->length()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"WandOfLightning::damageMultiplier: water[%d], length %d",
			collisionPos, Dungeon::level->length());
	}
	float multiplier =
		0.4f + (0.6f / static_cast<float>(affected.size()));
	if (Dungeon::level->water[static_cast<size_t>(collisionPos)]) {
		multiplier = 1.0f;
	}
	return multiplier;
}

// ---------------------------------------------------------------------------
// LightningCharge (:124-141)
// ---------------------------------------------------------------------------

// Java's instance initializer (:126-128).
WandOfLightning::LightningCharge::LightningCharge() {
	type = buffType::POSITIVE;
}

// Java (:132-135).
int32_t WandOfLightning::LightningCharge::icon() {
	return kBuffIndicatorImbue;
}

// Java (:137-140).
void WandOfLightning::LightningCharge::tintIcon(
	watabou::noosa::Image& icon) {
	icon.hardlight(1.0f, 1.0f, 0.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfLightning::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfLightning::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfLightning::messageClass() const {
	return staticMessageClass();
}

bool WandOfLightning::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

const char* WandOfLightning::LightningCharge::javaClassName() const {
	return kLightningChargeName;
}

bool WandOfLightning::LightningCharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kLightningChargeName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
WandOfLightning::LightningCharge::messageClass() const {
	static const messages::MessageClass kChain{
		kLightningChargeName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// The registry drops its unportedClass() stubs for these names when these
// registrations exist (tools/gen_class_registry.py). LightningCharge is a
// static member class with a no-arg constructor, so Java's Bundle can restore
// it and so can the port.
namespace {

const bool kRegisteredWandOfLightning = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfLightning",
	WandOfLightning);

const bool kRegisteredLightningCharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfLightning$LightningCharge",
	WandOfLightning::LightningCharge);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
