// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// LloydsBeacon (SPN v4.0.3), implementation. LloydsBeacon.h owns the port's
// scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/LloydsBeacon.h"

#include <cstring>
#include <string>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/InterlevelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/QuickSlotButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PathFinder.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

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

// Java's anonymous CellSelector.Listener zapper (:190-268). Kept as a named
// local class because C++ has no anonymous subclasses.
class ZapListener : public scenes::CellSelector::Listener {
public:
	explicit ZapListener(spd::Ref<LloydsBeacon> beacon)
	    : beacon_(std::move(beacon)) {}

	void onSelect(std::optional<int32_t> cell) override {
		beacon_->onSelectZap(cell);
	}

	std::string prompt() override { return beacon_->prompt().c_str(); }

private:
	spd::Ref<LloydsBeacon> beacon_;
};

// Java's anonymous Callback around the MagicMissile bolt (:220-255). Holds
// Refs so the beacon and the target survive the animation, like Java's
// captured references.
class BeaconMissileCallback : public watabou::utils::Callback {
public:
	BeaconMissileCallback(spd::Ref<LloydsBeacon> beacon,
	                      spd::Ref<actors::Char> ch)
	    : beacon_(std::move(beacon)), ch_(std::move(ch)) {}

	void call() override { beacon_->teleportTargetTo(ch_.get()); }

private:
	spd::Ref<LloydsBeacon> beacon_;
	spd::Ref<actors::Char> ch_;
};

}  // namespace

// Java (:64-74).
LloydsBeacon::LloydsBeacon() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_BEACON;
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
			// Java (:115): GLog.w(Messages.get(this, "preventing")).
			utils::GLog::w(
				messages::Messages::get(messageClass(), "preventing"));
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
				// Java (:122): GLog.w(Messages.get(this, "creatures")).
				utils::GLog::w(
					messages::Messages::get(messageClass(), "creatures"));
				return;
			}
		}
	}

	if (action.equals(AC_ZAP)) {
		curUser = hero;
		const int32_t chargesToUse = Dungeon::depth > 20 ? 2 : 1;

		if (!isEquipped(hero)) {
			// Java (:134-135): GLog.i(Messages.get(Artifact.class,
			// "need_to_equip")); QuickSlotButton.cancel().
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
			ui::QuickSlotButton::cancel();
		} else if (charge_ < chargesToUse) {
			// Java (:138-139): GLog.i(Messages.get(this, "no_charge"));
			// QuickSlotButton.cancel().
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
			ui::QuickSlotButton::cancel();
		} else {
			// Java (:142): GameScene.selectCell(zapper).
			scenes::GameScene::selectCell(spd::makeRef<ZapListener>(
				std::static_pointer_cast<LloydsBeacon>(selfRef())));
		}
	} else if (action.equals(AC_SET)) {
		returnDepth = Dungeon::depth;
		returnPos = hero->pos;

		hero->spend(LloydsBeacon::TIME_TO_USE);
		hero->busy();

		if (hero->sprite != nullptr) {
			// Java (:153): hero.sprite.operate( hero.pos ).
			hero->sprite->operate(hero->pos);
		}
		// Java (:154): Sample.INSTANCE.play( Assets.Sounds.BEACON ).
		watabou::noosa::Sample::instance().play(Assets::Sounds::BEACON);
		// Java (:156): GLog.i(Messages.get(this, "return")).
		utils::GLog::i(messages::Messages::get(messageClass(), "return"));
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
								// Java (:168): m.sprite.point(
								// m.sprite.worldToCamera(m.pos)).
								actors::sprites::CharSprite* const
									sprite =
										static_cast<actors::Char&>(*m)
											.sprite;
								watabou::utils::PointF camera =
									sprite->worldToCamera(m->pos);
								sprite->point(camera);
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
			// Java (:180-183): InterlevelScene.mode = RETURN; returnDepth;
			// returnPos; Game.switchScene(InterlevelScene.class).
			scenes::InterlevelScene::mode =
				scenes::InterlevelScene::Mode::RETURN;
			scenes::InterlevelScene::returnDepth = returnDepth;
			scenes::InterlevelScene::returnPos = returnPos;
			watabou::noosa::Game::switchScene(
				scenes::InterlevelScene::createScene);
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
			// Java (:212-255).
			watabou::noosa::Sample::instance().play(Assets::Sounds::ZAP);
			const spd::Ref<BeaconMissileCallback> callback =
				spd::makeRef<BeaconMissileCallback>(
					std::static_pointer_cast<LloydsBeacon>(selfRef()),
					ch != nullptr ? ch->shared_from_this() : nullptr);
			if (curUser->sprite != nullptr) {
				// Java (:213-220): curUser.sprite.zap(bolt.collisionPos);
				// curUser.busy(); MagicMissile.boltFromChar(
				// curUser.sprite.parent, MagicMissile.BEACON,
				// curUser.sprite, bolt.collisionPos, new Callback() ...).
				curUser->sprite->zap(*bolt.collisionPos);
				curUser->busy();
				effects::MagicMissile::boltFromChar(
					*curUser->sprite->parent,
					effects::MagicMissile::BEACON, curUser->sprite,
					*bolt.collisionPos, callback);
			} else {
				// Headless: no sprite, so the bolt is VFX-only and its callback
				// runs synchronously.
				curUser->busy();
				callback->call();
			}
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
			// Java (:236): GLog.w(Messages.get(ScrollOfTeleportation.class,
			// "no_tele")).
			utils::GLog::w(messages::Messages::get(
				items::scrolls::ScrollOfTeleportation::staticMessageClass(),
				"no_tele"));
		} else if (actors::Char::hasProp(ch,
		                                 actors::Char::Property::IMMOVABLE)) {
			// Java (:240): GLog.w(Messages.get(LloydsBeacon.class,
			// "tele_fail")).
			utils::GLog::w(
				messages::Messages::get(staticMessageClass(), "tele_fail"));
		} else {
			ch->pos = pos;
			if (isMob(*ch) &&
			    static_cast<actors::mobs::Mob*>(ch)->state ==
			        static_cast<actors::mobs::Mob*>(ch)->HUNTING) {
				static_cast<actors::mobs::Mob*>(ch)->state =
					static_cast<actors::mobs::Mob*>(ch)->WANDERING;
			}
			if (ch->sprite != nullptr) {
				// Java (:248-249): ch.sprite.place(ch.pos);
				// ch.sprite.visible = Dungeon.level.heroFOV[pos].
				ch->sprite->place(ch->pos);
				ch->sprite->visible =
					Dungeon::level->heroFOV[static_cast<size_t>(pos)] != 0;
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
	// Java (:296): GLog.p(Messages.get(this, "levelup")).
	utils::GLog::p(messages::Messages::get(messageClass(), "levelup"));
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
