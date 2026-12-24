// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// EtherealChains (SPN v4.0.3), implementation. EtherealChains.h owns the
// port's scope, its guarded dependencies and the visibility note.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/EtherealChains.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Chains.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/tiles/DungeonTilemap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains";
const char* const kChainsRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"EtherealChains$chainsRecharge";

// Buffs the ported bodies name. MagicImmune is unported, Cripple IS ported,
// and LockedFloor (behind Regeneration.regenOn) IS ported.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";

// GuidingLight and Talent's SearingLightCooldown are ported.
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero."
	"Talent$SearingLightCooldown";

// Static-archive linkage anchor: Cripple is only named through a template and
// a dotted string here, so without a real reference its .cpp.obj (and its
// SPD_REGISTER_CLASS initialiser) could be dropped from a static link. The
// lambda is never invoked; the volatile read at the use site keeps it alive.
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<actors::buffs::Cripple>();
};

// Dungeon.level is a Ref in the port; Java dereferenced it directly.
levels::Level& dungeonLevelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Dungeon.level is null (Java NPE'd at Dungeon.level, "
			"EtherealChains.java)", where);
	}
	return *Dungeon::level;
}

// Java auto-unboxes Ballistica.collisionPos; the port's Integer is optional.
int32_t collisionPosOrThrow(const mechanics::Ballistica& chain,
                            const char* where) {
	if (!chain.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: Ballistica.collisionPos is null (Java NPE'd unboxing the "
			"Integer, EtherealChains.java)",
			where);
	}
	return *chain.collisionPos;
}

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

// Artifact.artifactProc(Char, int, int) (Artifact.java:158-180). The ported
// Artifact base does not carry it, so this is an exact file-local copy:
// GuidingLight$Illuminated and Talent$SearingLightCooldown are ported, so
// every branch runs for real.
void artifactProc(actors::Char& target, int32_t artifLevel,
                  int32_t chargesUsed) {
	(void)artifLevel;
	(void)chargesUsed;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"artifactProc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.subClass, Artifact.java:159)");
	}

	if (Dungeon::hero->subClass == actors::hero::HeroSubClass::PRIEST &&
	    target.buff(kIlluminated) != nullptr) {
		target.buff(kIlluminated)->detach();
		target.damage(
			5 + Dungeon::hero->lvl,
			actors::Char::DamageSource(
				actors::hero::spells::GuidingLight::INSTANCE.messageClass()
					->name));
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SEARING_LIGHT) &&
	    Dungeon::hero->buff(kSearingLightCooldown) == nullptr) {
		actors::buffs::Buff::affect<
			actors::hero::spells::GuidingLight::Illuminated>(
			target.shared_from_this(), kIlluminated);
		actors::buffs::Buff::affect<
			actors::hero::talent::SearingLightCooldown>(
			Dungeon::hero->shared_from_this(), kSearingLightCooldown, 20.0f);
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SUNRAY)) {
		// 15/25% chance
		if (com::watabou::utils::Random::Int(20) <
		    1 + 2 * Dungeon::hero->pointsInTalent(
		            actors::hero::Talent::SUNRAY)) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				target.shared_from_this(), kBlindness, 4.0f);
		}
	}
}

// Java's anonymous CellSelector.Listener caster (:122-151). Kept as a named
// local class because C++ has no anonymous subclasses.
class CastListener : public scenes::CellSelector::Listener {
public:
	explicit CastListener(spd::Ref<EtherealChains> chains)
	    : chains_(std::move(chains)) {}

	void onSelect(std::optional<int32_t> cell) override {
		// Java's onSelect(Integer target): `target != null` becomes the int
		// parameter the selector guarantees.
		if (cell.has_value()) chains_->castAt(*cell);
	}

	std::string prompt() override { return chains_->prompt().c_str(); }

private:
	spd::Ref<EtherealChains> chains_;
};

// The Chains effect only wants a completion hook; the pull's state changes run
// inline below (Pushing is visual-only), so the hook is empty.
class ChainAnimationDone : public watabou::utils::Callback {
public:
	void call() override {}
};

}  // namespace

// Java (:60-70).
EtherealChains::EtherealChains() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_CHAINS;
	// image = ItemSpriteSheet.ARTIFACT_CHAINS -- an asset id, omitted like
	// every other image in the headless port.

	levelCap = 5;
	exp = 0;

	charge_ = 5;

	defaultAction_ = spd::String(AC_CAST);
	usesTargeting = true;
}

// Java (:72-79).
spd::ArrayList<spd::String> EtherealChains::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);
	if (isEquipped(hero) && charge_ > 0 && !cursed &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_CAST));
	}
	return actions;
}

// Java (:81-83).
int32_t EtherealChains::targetingPos(actors::hero::Hero* user, int32_t dst) {
	(void)user;
	return dst;
}

// Java (:85-114).
void EtherealChains::execute(actors::hero::Hero* hero,
                            const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::execute: hero is null (Java NPE'd at "
			"hero.buff, EtherealChains.java:90)");
	}

	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_CAST)) {
		curUser = hero;

		if (!isEquipped(hero)) {
			// Java (:91): GLog.i(Messages.get(Artifact.class,
			// "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
			usesTargeting = false;
		} else if (charge_ < 1) {
			// Java (:93): GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
			usesTargeting = false;
		} else if (cursed) {
			// Java (:95): GLog.w(Messages.get(this, "cursed")).
			utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
			usesTargeting = false;
		} else {
			usesTargeting = true;
			// Java (:98): GameScene.selectCell(caster).
			scenes::GameScene::selectCell(spd::makeRef<CastListener>(
				std::static_pointer_cast<EtherealChains>(selfRef())));
		}
	}
}

// Java (:116-120). Artifact.resetForTrinity (Artifact.java:151-156) is not
// declared by this build's Artifact.h, so its exact body runs here.
void EtherealChains::resetForTrinity(int32_t visibleLevel) {
	level(spd::Math::round(
		static_cast<float>(visibleLevel * levelCap) / 10.0f));
	exp = std::numeric_limits<int32_t>::min();  // ensures no levelling
	charge_ = chargeCap;
	cooldown = 0;
	charge_ = 5 + (level() * 2);  // sets charge to soft cap
}

// Java (:281-284). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> EtherealChains::passiveBuff() {
	const spd::Ref<chainsRecharge> recharge = spd::makeRef<chainsRecharge>();
	recharge->chains_ = this;
	return recharge;
}

// Java (:286-298).
void EtherealChains::charge(actors::hero::Hero* target, float amount) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::charge: target is null (Java NPE'd at "
			"target.buff, EtherealChains.java:288)");
	}
	if (cursed || target->buff(kMagicImmune) != nullptr) return;
	const int32_t chargeTarget = 5 + (level() * 2);
	if (charge_ < chargeTarget * 2) {
		partialCharge += 0.5f * amount;
		while (partialCharge >= 1.0f) {
			partialCharge -= 1.0f;
			charge_++;
			Item::updateQuickslot();
		}
	}
}

// Java (:300-312).
spd::String EtherealChains::desc() {
	spd::String result = Item::desc();

	if (isEquipped(Dungeon::hero.get())) {
		result = result + "\n\n";
		if (cursed) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_cursed");
		} else {
			result = result +
			         messages::Messages::get(messageClass(), "desc_equipped");
		}
	}
	return result;
}

// ---------------------------------------------------------------------------
// The CellSelector.Listener (:122-151).
// ---------------------------------------------------------------------------

// Java (:147-150).
spd::String EtherealChains::prompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java's onSelect(Integer target): `target != null` becomes the int parameter
// the selector guarantees. The visited/mapped gate and reachability run first.
void EtherealChains::castAt(int32_t target) {
	levels::Level& level = dungeonLevelOrThrow("EtherealChains::castAt");

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::castAt: curUser is null (Java NPE'd at "
			"curUser.pos, EtherealChains.java:130)");
	}

	if (level.visited[static_cast<size_t>(target)] != 0 ||
	    level.mapped[static_cast<size_t>(target)] != 0) {
		// chains cannot be used to go where it is impossible to walk to
		const com::watabou::utils::BoolArray passable =
			com::watabou::utils::BArray::or_(level.passable, level.avoid,
			                                nullptr);
		com::watabou::utils::PathFinder::buildDistanceMap(target, passable);
		// MiningLevel is unported, so `Dungeon.level instanceof MiningLevel`
		// can only be false; the reachability check is Java's remainder.
		if (com::watabou::utils::PathFinder::distance
		        [static_cast<size_t>(curUser->pos)] ==
		    std::numeric_limits<int32_t>::max()) {
			// Java: GLog.w(Messages.get(EtherealChains.class,
			//                           "cant_reach")).
			utils::GLog::w(
				messages::Messages::get(staticMessageClass(), "cant_reach"));
			return;
		}

		mechanics::Ballistica chain(curUser->pos, target,
		                            mechanics::Ballistica::STOP_TARGET);

		actors::Char* const found =
			actors::Actor::findChar(collisionPosOrThrow(
				chain, "EtherealChains::castAt"));
		if (found != nullptr) {
			chainEnemy(chain, curUser, found);
		} else {
			chainLocation(chain, curUser);
		}
	}
}

// ---------------------------------------------------------------------------
// The pulls (:153-279).
// ---------------------------------------------------------------------------

// Java (:153-213): pulls an enemy to a position along the chain's path, as
// close to the hero as possible.
void EtherealChains::chainEnemy(mechanics::Ballistica& chain,
                                actors::hero::Hero* hero,
                                actors::Char* enemy) {
	levels::Level& level =
		dungeonLevelOrThrow("EtherealChains::chainEnemy");
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::chainEnemy: hero is null (Java NPE'd at "
			"hero.busy, EtherealChains.java:185)");
	}
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::chainEnemy: enemy is null (Java NPE'd at "
			"enemy.properties, EtherealChains.java:156)");
	}

	if (enemy->properties().contains(actors::Char::Property::IMMOVABLE)) {
		// Java (:157): GLog.w( Messages.get(this, "cant_pull") ).
		utils::GLog::w(messages::Messages::get(messageClass(), "cant_pull"));
		return;
	}

	int32_t bestPos = -1;
	for (const int32_t i : chain.subPath(1, chain.dist)) {
		// prefer the earliest point on the path
		if (level.solid[static_cast<size_t>(i)] == 0 &&
		    actors::Actor::findChar(i) == nullptr &&
		    (!actors::Char::hasProp(enemy, actors::Char::Property::LARGE) ||
		     level.openSpace[static_cast<size_t>(i)] != 0)) {
			bestPos = i;
			break;
		}
	}

	if (bestPos == -1) {
		// Java (:173): GLog.i(Messages.get(this, "does_nothing")).
		utils::GLog::i(
			messages::Messages::get(messageClass(), "does_nothing"));
		return;
	}

	const int32_t pulledPos = bestPos;

	const int32_t chargeUse = level.distance(enemy->pos, pulledPos);
	if (chargeUse > charge_) {
		// Java (:181): GLog.w( Messages.get(this, "no_charge") ).
		utils::GLog::w(messages::Messages::get(messageClass(), "no_charge"));
		return;
	}

	hero->busy();
	// Java (:186-187): throwSound(); Sample.INSTANCE.play(CHAINS).
	throwSound();
	watabou::noosa::Sample::instance().play(Assets::Sounds::CHAINS);
	if (hero->sprite != nullptr && enemy->sprite != nullptr) {
		// Java (:188-212): hero.sprite.parent.add(new Chains(
		// hero.sprite.center(), enemy.sprite.center(),
		// Effects.Type.ETHEREAL_CHAIN, callback)). The callback's Pushing is
		// visual-only and its body runs inline below, so the animation is
		// added with an empty completion hook.
		hero->sprite->parent->add(spd::makeRef<effects::Chains>(
			hero->sprite->center(), enemy->sprite->center(),
			effects::Effects::Type::ETHEREAL_CHAIN,
			spd::makeRef<ChainAnimationDone>()));
	}

	// Java: Actor.add(new Pushing(enemy, enemy.pos, pulledPos, callback));
	//       hero.next(); -- inlined callback body:
	enemy->pos = pulledPos;

	charge_ -= chargeUse;
	actors::buffs::Invisibility::dispel(*hero);
	actors::hero::talent::onArtifactUsed();
	Item::updateQuickslot();

	level.occupyCell(*enemy);
	Dungeon::observe();
	// GameScene.updateFog() -- visual only.
	hero->spendAndNext(1.0f);

	artifactProc(*enemy, visiblyUpgraded(), chargeUse);

	hero->next();
}

// Java (:215-279): pulls the hero along the chain to the collisionPos, if
// possible.
void EtherealChains::chainLocation(mechanics::Ballistica& chain,
                                   actors::hero::Hero* hero) {
	levels::Level& level =
		dungeonLevelOrThrow("EtherealChains::chainLocation");
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"EtherealChains::chainLocation: hero is null (Java NPE'd at "
			"hero.rooted, EtherealChains.java:219)");
	}

	const int32_t collision =
		collisionPosOrThrow(chain, "EtherealChains::chainLocation");

	// don't pull if rooted
	if (hero->rooted) {
		// Java (:220): PixelScene.shake( 1, 1f ) -- visual only.
		// Java (:221): GLog.w( Messages.get(EtherealChains.class, "rooted") ).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "rooted"));
		return;
	}

	// don't pull if the collision spot is in a wall
	if (level.solid[static_cast<size_t>(collision)] != 0 ||
	    !(level.passable[static_cast<size_t>(collision)] != 0 ||
	      level.avoid[static_cast<size_t>(collision)] != 0)) {
		// Java (:228): GLog.i( Messages.get(this, "inside_wall") ).
		utils::GLog::i(
			messages::Messages::get(messageClass(), "inside_wall"));
		return;
	}

	// don't pull if there are no solid objects next to the pull location
	bool solidFound = false;
	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS8) {
		if (level.solid[static_cast<size_t>(collision + i)] != 0) {
			solidFound = true;
			break;
		}
	}
	if (!solidFound) {
		// Java (:241): GLog.i( Messages.get(EtherealChains.class, "nothing_to_grab") ).
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "nothing_to_grab"));
		return;
	}

	const int32_t newHeroPos = collision;

	const int32_t chargeUse = level.distance(hero->pos, newHeroPos);
	if (chargeUse > charge_) {
		// Java (:249): GLog.w( Messages.get(EtherealChains.class, "no_charge") ).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "no_charge"));
		return;
	}

	hero->busy();
	// Java (:254-255): throwSound(); Sample.INSTANCE.play(CHAINS).
	throwSound();
	watabou::noosa::Sample::instance().play(Assets::Sounds::CHAINS);
	if (hero->sprite != nullptr) {
		// Java (:256-278): hero.sprite.parent.add(new Chains(
		// hero.sprite.center(), DungeonTilemap.raisedTileCenterToWorld(
		// newHeroPos), Effects.Type.ETHEREAL_CHAIN, callback)). The callback's
		// Pushing is visual-only and its body runs inline below, so the
		// animation is added with an empty completion hook.
		hero->sprite->parent->add(spd::makeRef<effects::Chains>(
			hero->sprite->center(),
			tiles::DungeonTilemap::raisedTileCenterToWorld(newHeroPos),
			effects::Effects::Type::ETHEREAL_CHAIN,
			spd::makeRef<ChainAnimationDone>()));
	}

	// Java: Actor.add(new Pushing(hero, hero.pos, newHeroPos, callback));
	//       hero.next(); -- inlined callback body:
	hero->pos = newHeroPos;

	charge_ -= chargeUse;
	actors::buffs::Invisibility::dispel(*hero);
	actors::hero::talent::onArtifactUsed();
	Item::updateQuickslot();

	level.occupyCell(*hero);
	hero->spendAndNext(1.0f);
	Dungeon::observe();
	// GameScene.updateFog() -- visual only.

	hero->next();
}

// ---------------------------------------------------------------------------
// EtherealChains$chainsRecharge (:314-362).
// ---------------------------------------------------------------------------

// Java (:316-341).
bool EtherealChains::chainsRecharge::act() {
	if (chains_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"chainsRecharge::act on a buff with no EtherealChains owner");
	}

	const int32_t chargeTarget = 5 + (chains_->level() * 2);

	bool magicImmune = false;
	if (chains_->charge_ < chargeTarget && !chains_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"chainsRecharge::act: target is null (Java NPE'd at "
				"target.buff, EtherealChains.java:321)");
		}
		magicImmune = target->buff(kMagicImmune) != nullptr;
	}

	if (chains_->charge_ < chargeTarget && !chains_->cursed &&
	    !magicImmune && regenerationOn()) {
		// gains a charge in 40 - 2*missingCharge turns
		float chargeGain =
			1.0f / (40.0f -
			        static_cast<float>(chargeTarget - chains_->charge_) *
			            2.0f);
		chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
		chains_->partialCharge += chargeGain;
	} else if (chains_->cursed &&
	           com::watabou::utils::Random::Int(100) == 0) {
		// Buff.prolong(target, Cripple.class, 10f)
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"chainsRecharge::act(cursed): target is null (Java NPE'd at "
				"Buff.prolong, EtherealChains.java:328)");
		}
		actors::buffs::Buff::prolong<actors::buffs::Cripple>(
			target->shared_from_this(), kCripple, 10.0f);
		(void)kLinkCripple;
	}

	while (chains_->partialCharge >= 1.0f) {
		chains_->partialCharge -= 1.0f;
		chains_->charge_++;
	}

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

// Java (:343-361).
void EtherealChains::chainsRecharge::gainExp(float levelPortion) {
	if (chains_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"chainsRecharge::gainExp on a buff with no EtherealChains "
			"owner");
	}
	if (chains_->cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"chainsRecharge::gainExp: target is null (Java NPE'd at "
			"target.buff, EtherealChains.java:344)");
	}
	if (target->buff(kMagicImmune) != nullptr || levelPortion == 0.0f) {
		return;
	}

	chains_->exp += spd::Math::round(levelPortion * 100.0f);

	// past the soft charge cap, gaining charge from leveling is slowed.
	if (chains_->charge_ > 5 + (chains_->level() * 2)) {
		levelPortion *=
			static_cast<float>(5 + (chains_->level() * 2)) /
			static_cast<float>(chains_->charge_);
	}
	chains_->partialCharge += levelPortion * 6.0f;

	if (chains_->exp > 100 + chains_->level() * 100 &&
	    chains_->level() < chains_->levelCap) {
		chains_->exp -= 100 + chains_->level() * 100;
		// Java: GLog.p(Messages.get(this, "levelup")).
		utils::GLog::p(
			messages::Messages::get(messageClass(), "levelup"));
		// Java: Catalog.countUses(EtherealChains.class, 2).
		const spd::Class* const cls =
			spd::findClass(chains_->javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUses(cls, 2);
		}
		chains_->upgrade();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* EtherealChains::chainsRecharge::javaClassName() const {
	return kChainsRechargeName;
}

bool EtherealChains::chainsRecharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kChainsRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* EtherealChains::chainsRecharge::messageClass()
	const {
	static const messages::MessageClass kChain{
		kChainsRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* EtherealChains::javaClassName() const {
	return kName;
}

const messages::MessageClass* EtherealChains::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* EtherealChains::messageClass() const {
	return staticMessageClass();
}

bool EtherealChains::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). chainsRecharge is a
// non-static member class in Java, so Java's registry skips it; it is
// registered here like every other concrete Bundlable in this batch.
namespace {

const bool kRegisteredChains = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains",
	EtherealChains);
const bool kRegisteredRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.EtherealChains$chainsRecharge", EtherealChains::chainsRecharge);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
