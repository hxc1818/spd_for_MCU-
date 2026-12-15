// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// LloydsBeacon (SPN v4.0.3), implementation. LloydsBeacon.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/LloydsBeacon.h"

#include <cstring>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.LloydsBeacon";
const char* const kBeaconRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"LloydsBeacon$beaconRecharge";

const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// Java (:76-77): private static final String DEPTH = "depth"; POS = "pos";
const char* const DEPTH = "depth";
const char* const POS = "pos";

// Regeneration.regenOn() (Regeneration.java:115-121), reproduced exactly:
// Regeneration itself is unported, but its whole static body is one
// LockedFloor consult, and LockedFloor IS ported (the CloakOfShadows rule).
bool regenerationOn() {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Regeneration.regenOn(): Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.buff, Regeneration.java:116)");
	}
	const spd::Ref<actors::buffs::Buff> lock =
		Dungeon::hero->buff(kLockedFloor);
	if (lock != nullptr &&
	    !static_cast<actors::buffs::LockedFloor*>(lock.get())->regenOn()) {
		return false;
	}
	return true;
}

// Java: `ch instanceof Mob`. Hero and Mob are the only direct Char subclasses
// in the Java tree and Hero has none, so on a non-null Char this is exactly
// "not a Hero" -- Char::asHero() is the port's hierarchy seam (the same helper
// FlashingTrap.cpp uses).
bool isMob(actors::Char& ch) {
	return ch.asHero() == nullptr;
}

}  // namespace

// Java (:64-74).
LloydsBeacon::LloydsBeacon() {
	// image = ItemSpriteSheet.ARTIFACT_BEACON -- an asset id, omitted.

	exp = 0;
	levelCap = 3;

	charge_ = 0;
	partialCharge = 0.0f;
	chargeCap = 3 + level();

	defaultAction_ = spd::String(AC_ZAP);
	usesTargeting = true;
}

// ---------------------------------------------------------------------------
// Save (:79-93).
// ---------------------------------------------------------------------------

// Java (:79-86).
void LloydsBeacon::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	bundle.putInt(DEPTH, returnDepth);
	if (returnDepth != -1) {
		bundle.putInt(POS, returnPos);
	}
}

// Java (:88-93). Java reads POS unconditionally; a missing key reads 0.
void LloydsBeacon::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	returnDepth = bundle.getInt(DEPTH);
	returnPos = bundle.getInt(POS);
}

// ---------------------------------------------------------------------------
// Actions (:95-188).
// ---------------------------------------------------------------------------

// Java (:95-104).
spd::ArrayList<spd::String> LloydsBeacon::actions(actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);
	actions.add(spd::String(AC_ZAP));
	actions.add(spd::String(AC_SET));
	if (returnDepth != -1) {
		actions.add(spd::String(AC_RETURN));
	}
	return actions;
}

// Java (:106-188). Java compares the action constants with ==; they are
// interned String literals, so equals() is the same test.
void LloydsBeacon::execute(actors::hero::Hero* hero,
                           const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LloydsBeacon::execute: hero is null (Java NPE'd at hero.pos, "
			"LloydsBeacon.java:111)");
	}

	if (action.equals(AC_SET) || action.equals(AC_RETURN)) {
		if (Dungeon::bossLevel() || !Dungeon::interfloorTeleportAllowed()) {
			hero->spend(LloydsBeacon::TIME_TO_USE);
			// GLog.w(Messages.get(this, "preventing")); -- log.
			return;
		}

		for (size_t i = 0; i < com::watabou::utils::PathFinder::NEIGHBOURS8.size();
		     i++) {
			const int32_t offset =
				com::watabou::utils::PathFinder::NEIGHBOURS8[i];
			actors::Char* const ch =
				actors::Actor::findChar(hero->pos + offset);
			if (ch != nullptr &&
			    ch->alignment == actors::Char::Alignment::ENEMY) {
				// GLog.w(Messages.get(this, "creatures")); -- log.
				return;
			}
		}
	}

	if (action.equals(AC_ZAP)) {
		curUser = hero;
		const int32_t chargesToUse = Dungeon::depth > 20 ? 2 : 1;

		if (!isEquipped(hero)) {
			// GLog.i(Messages.get(Artifact.class, "need_to_equip")); -- log.
			// QuickSlotButton.cancel(); -- quickslot UI, unported.
		} else if (charge_ < chargesToUse) {
			// GLog.i(Messages.get(this, "no_charge")); -- log.
			// QuickSlotButton.cancel(); -- quickslot UI, unported.
		} else {
			// Java: GameScene.selectCell(zapper); -- CellSelector is UI and
			// unported. The listener's body is onSelectZap() below.
			if (scenes::GameScene::scene != nullptr) {
				unportedMethod("LloydsBeacon::execute(ZAP)",
				               "CellSelector/GameScene.selectCell");
			}
		}
	} else if (action.equals(AC_SET)) {
		returnDepth = Dungeon::depth;
		returnPos = hero->pos;

		hero->spend(LloydsBeacon::TIME_TO_USE);
		hero->busy();

		if (hero->sprite != nullptr) {
			unportedMethod("LloydsBeacon::execute(SET)", "HeroSprite");
		}
		// Sample.INSTANCE.play(Assets.Sounds.BEACON) -- audio.
		// GLog.i(Messages.get(this, "return")); -- log.
	} else if (action.equals(AC_RETURN)) {
		if (returnDepth == Dungeon::depth) {
			items::scrolls::ScrollOfTeleportation::appear(*hero, returnPos);
			if (!Dungeon::level) {
				spd::throwJavaException(
					"NullPointerException",
					"LloydsBeacon::execute(RETURN): Dungeon.level is null "
					"(Java NPE'd at Dungeon.level.mobs, "
					"LloydsBeacon.java:162)");
			}
			for (const spd::Ref<actors::mobs::Mob>& m : Dungeon::level->mobs) {
				if (m->pos == hero->pos) {
					// displace mob
					for (const int32_t i :
					     com::watabou::utils::PathFinder::NEIGHBOURS8) {
						if (actors::Actor::findChar(m->pos + i) == nullptr &&
						    Dungeon::level->passable[static_cast<size_t>(
						        m->pos + i)] != 0) {
							m->pos += i;
							if (static_cast<actors::Char&>(*m).sprite !=
							    nullptr) {
								unportedMethod(
									"LloydsBeacon::execute(RETURN)",
									"CharSprite.point/worldToCamera");
							}
							break;
						}
					}
				}
			}
			Dungeon::level->occupyCell(*hero);
			Dungeon::observe();
			// GameScene.updateFog(); -- tilemap rendering.
		} else {
			levels::Level::beforeTransition();
			// InterlevelScene.mode = RETURN; returnDepth; returnPos;
			// Game.switchScene(InterlevelScene.class) -- InterlevelScene is
			// unported (and beforeTransition above is a loud stub).
			unportedMethod("LloydsBeacon::execute(RETURN)",
			               "InterlevelScene");
		}
	}
}

// Java (:190-268), the zapper body.
void LloydsBeacon::onSelectZap(std::optional<int32_t> target) {
	if (!target.has_value()) return;

	actors::buffs::Invisibility::dispel();
	charge_ -= Dungeon::scalingDepth() > 20 ? 2 : 1;
	Item::updateQuickslot();

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LloydsBeacon::onSelectZap: curUser is null (Java NPE'd at "
			"curUser.pos, LloydsBeacon.java:201)");
	}

	if (actors::Actor::findChar(*target) == curUser) {
		items::scrolls::ScrollOfTeleportation::teleportChar(*curUser);
		curUser->spendAndNext(1.0f);
	} else {
		mechanics::Ballistica bolt(curUser->pos, *target,
		                           mechanics::Ballistica::MAGIC_BOLT);
		if (!bolt.collisionPos.has_value()) {
			spd::throwJavaException(
				"NullPointerException",
				"LloydsBeacon::onSelectZap: Ballistica.collisionPos is null "
				"(Java unboxed it at Actor.findChar, LloydsBeacon.java:206)");
		}
		actors::Char* const ch = actors::Actor::findChar(*bolt.collisionPos);

		if (ch == curUser) {
			items::scrolls::ScrollOfTeleportation::teleportChar(*curUser);
			curUser->spendAndNext(1.0f);
		} else {
			// Sample.INSTANCE.play(Assets.Sounds.ZAP) -- audio.
			if (curUser->sprite != nullptr) {
				unportedMethod("LloydsBeacon::onSelectZap(zap)",
				               "CharSprite and MagicMissile");
			}
			curUser->busy();

			// Java: MagicMissile.boltFromChar(..., new Callback() { ... }).
			// The bolt is VFX; headless it completes instantly, so the
			// callback body runs here.
			teleportTargetTo(ch);
		}
	}
}

// Java (:220-255), the MagicMissile callback.
void LloydsBeacon::teleportTargetTo(actors::Char* ch) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"LloydsBeacon::teleportTargetTo: curUser is null (Java NPE'd at "
			"curUser.spendAndNext, LloydsBeacon.java:253)");
	}

	if (ch != nullptr) {
		if (!Dungeon::level) {
			spd::throwJavaException(
				"NullPointerException",
				"LloydsBeacon::teleportTargetTo: Dungeon.level is null "
				"(Java NPE'd at Dungeon.level.randomRespawnCell, "
				"LloydsBeacon.java:228)");
		}
		int32_t count = 10;
		int32_t pos = -1;
		do {
			pos = Dungeon::level->randomRespawnCell(ch);
			if (count-- <= 0) {
				break;
			}
		} while (pos == -1);

		if (pos == -1 || Dungeon::bossLevel()) {
			// GLog.w(Messages.get(ScrollOfTeleportation.class, "no_tele"));
			// -- log.
		} else if (actors::Char::hasProp(ch,
		                                 actors::Char::Property::IMMOVABLE)) {
			// GLog.w(Messages.get(LloydsBeacon.class, "tele_fail")); -- log.
		} else {
			ch->pos = pos;
			if (isMob(*ch) &&
			    static_cast<actors::mobs::Mob*>(ch)->state ==
			        static_cast<actors::mobs::Mob*>(ch)->HUNTING) {
				static_cast<actors::mobs::Mob*>(ch)->state =
					static_cast<actors::mobs::Mob*>(ch)->WANDERING;
			}
			if (ch->sprite != nullptr) {
				unportedMethod("LloydsBeacon::teleportTargetTo",
				               "CharSprite.place/visible");
			}
		}
	}
	curUser->spendAndNext(1.0f);
}

// ---------------------------------------------------------------------------
// Charge and level (:270-307).
// ---------------------------------------------------------------------------

// Java (:270-273). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> LloydsBeacon::passiveBuff() {
	const spd::Ref<beaconRecharge> buff = spd::makeRef<beaconRecharge>();
	buff->beacon_ = this;
	return buff;
}

// Java (:275-290).
void LloydsBeacon::charge(actors::hero::Hero* target, float amount) {
	if (charge_ < chargeCap) {
		partialCharge += 0.25f * amount;
		while (partialCharge >= 1.0f) {
			partialCharge -= 1.0f;
			charge_++;
		}
		if (charge_ >= chargeCap) {
			partialCharge = 0.0f;
			charge_ = chargeCap;
		}
		Item::updateQuickslot();
	}
	(void)target;
}

// Java (:292-298).
Item& LloydsBeacon::upgrade() {
	if (level() == levelCap) return *this;
	chargeCap++;
	// GLog.p(Messages.get(this, "levelup")); -- log.
	return Item::upgrade();
}

// Java (:300-307).
spd::String LloydsBeacon::desc() {
	spd::String result = Item::desc();
	if (returnDepth != -1) {
		result = result + "\n\n" +
		         messages::Messages::get(messageClass(), "desc_set",
		                                 returnDepth);
	}
	return result;
}

// Java (:264-267).
spd::String LloydsBeacon::prompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// ---------------------------------------------------------------------------
// beaconRecharge (:316-336).
// ---------------------------------------------------------------------------

// Java (:317-335).
bool LloydsBeacon::beaconRecharge::act() {
	if (beacon_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"beaconRecharge::act on a buff with no LloydsBeacon owner");
	}

	if (beacon_->charge_ < beacon_->chargeCap && !beacon_->cursed &&
	    regenerationOn()) {
		beacon_->partialCharge +=
			1.0f / (100.0f -
			        static_cast<float>(beacon_->chargeCap - beacon_->charge_) *
			            10.0f);

		while (beacon_->partialCharge >= 1.0f) {
			beacon_->partialCharge -= 1.0f;
			beacon_->charge_++;

			if (beacon_->charge_ == beacon_->chargeCap) {
				beacon_->partialCharge = 0.0f;
			}
		}
	}

	Item::updateQuickslot();
	spend(TICK);
	return true;
}

const char* LloydsBeacon::beaconRecharge::javaClassName() const {
	return kBeaconRechargeName;
}

bool LloydsBeacon::beaconRecharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBeaconRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* LloydsBeacon::beaconRecharge::messageClass()
	const {
	static const messages::MessageClass kChain{
		kBeaconRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* LloydsBeacon::javaClassName() const {
	return kName;
}

const messages::MessageClass* LloydsBeacon::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* LloydsBeacon::messageClass() const {
	return staticMessageClass();
}

bool LloydsBeacon::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// Every concrete Bundlable is registered (wave-29 policy): the artifact and
// the non-static member beaconRecharge (registry-built instances have
// beacon_ == null and refuse loudly in act()).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.LloydsBeacon",
	LloydsBeacon);
const bool kRegisteredBeaconRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"LloydsBeacon$beaconRecharge",
	LloydsBeacon::beaconRecharge);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
