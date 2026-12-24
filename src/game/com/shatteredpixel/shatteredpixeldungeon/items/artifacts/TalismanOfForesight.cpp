// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// TalismanOfForesight (SPN v4.0.3), implementation. TalismanOfForesight.h
// owns the port's scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/TalismanOfForesight.h"

#include <cstring>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/traps/Trap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight";
const char* const kForesightName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$Foresight";
const char* const kCharDetectTrackerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharDetectTracker";
const char* const kCharAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness";
const char* const kHeapAwarenessName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$HeapAwareness";

// Classes the ported bodies name. MagicImmune is ported (Wave 30A), so the
// buff() checks are real; the Mimic family is queried by dotted name because
// Char has no isInstanceOf seam.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kTenguDartTrap =
	"com.shatteredpixel.shatteredpixeldungeon.levels.traps.TenguDartTrap";
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java (:272): private static final String WARN = "warn";
const char* const WARN = "warn";

// Java (:389): private static final String CHAR_ID = "char_id";
const char* const CHAR_ID = "char_id";

// Java (:418-420): private static final String POS/DEPTH/BRANCH.
const char* const POS = "pos";
const char* const DEPTH = "depth";
const char* const BRANCH = "branch";

// Java: `ch instanceof Mimic`. Mimic, GoldenMimic and CrystalMimic are the
// ported Mimic subclasses (the same seam MasterThievesArmband uses).
bool isMimic(actors::Char& ch) {
	const char* const name = ch.javaClassName();
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0;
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
				target.shared_from_this(), kBlindnessName, 4.0f);
		}
	}
}

// Java's anonymous CellSelector.Listener scry (:138-268). Kept as a named
// local class because C++ has no anonymous subclasses.
class ScryListener : public scenes::CellSelector::Listener {
public:
	explicit ScryListener(spd::Ref<TalismanOfForesight> talisman)
	    : talisman_(std::move(talisman)) {}

	void onSelect(std::optional<int32_t> cell) override {
		talisman_->onSelectScry(cell);
	}

	std::string prompt() override {
		return talisman_->scryPrompt().c_str();
	}

private:
	spd::Ref<TalismanOfForesight> talisman_;
};

}  // namespace

// Java (:56-67).
TalismanOfForesight::TalismanOfForesight() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_TALISMAN;
	// image = ItemSpriteSheet.ARTIFACT_TALISMAN -- an asset id, omitted.

	exp = 0;
	levelCap = 10;

	charge_ = 0;
	partialCharge = 0.0f;
	chargeCap = 100;

	defaultAction_ = spd::String(AC_SCRY);
}

// ---------------------------------------------------------------------------
// Actions (:71-93).
// ---------------------------------------------------------------------------

// Java (:71-80).
spd::ArrayList<spd::String> TalismanOfForesight::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::actions: hero is null (Java NPE'd at "
			"isEquipped(hero), TalismanOfForesight.java:74)");
	}

	if (isEquipped(hero) && !cursed &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_SCRY));
	}
	return actions;
}

// Java (:82-93). super.execute is EquipableItem's.
void TalismanOfForesight::execute(actors::hero::Hero* hero,
                                  const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::execute: hero is null (Java NPE'd at "
			"hero.buff, TalismanOfForesight.java:86)");
	}

	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_SCRY)) {
		if (!isEquipped(hero)) {
			// Java (:89): GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (charge_ < 5) {
			// Java (:90): GLog.i(Messages.get(this, "low_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "low_charge"));
		} else {
			// Java (:91): GameScene.selectCell(scry).
			scenes::GameScene::selectCell(spd::makeRef<ScryListener>(
				std::static_pointer_cast<TalismanOfForesight>(selfRef())));
		}
	}
}

// Java (:95-98). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> TalismanOfForesight::passiveBuff() {
	const spd::Ref<Foresight> buff = spd::makeRef<Foresight>();
	buff->talisman_ = this;
	return buff;
}

// Java (:100-116).
void TalismanOfForesight::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::charge: target is null (Java NPE'd at "
			"target.buff, TalismanOfForesight.java:102)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (charge_ < chargeCap) {
		partialCharge += 2.0f * amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge -= 1.0f;
		}
		if (charge_ >= chargeCap) {
			charge_ = chargeCap;
			partialCharge = 0.0f;
			// Java: GLog.p(Messages.get(TalismanOfForesight.class,
			//                          "full_charge")).
			utils::GLog::p(
				messages::Messages::get(staticMessageClass(), "full_charge"));
		}
		Item::updateQuickslot();
	}
}

// Java (:118-132).
spd::String TalismanOfForesight::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), TalismanOfForesight.java:122)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (!cursed) {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_worn");
		} else {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_cursed");
		}
	}
	return result;
}

// Java (:134-136). Java's Math.min is the int overload (both arguments are
// int); the int result widens to the float return.
float TalismanOfForesight::maxDist() {
	return static_cast<float>(spd::Math::min(5 + 2 * level(), charge_));
}

// ---------------------------------------------------------------------------
// Scry (:138-268).
// ---------------------------------------------------------------------------

// Java (:264-267).
spd::String TalismanOfForesight::scryPrompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// Java (:140-262), the CellSelector.Listener body.
void TalismanOfForesight::onSelectScry(std::optional<int32_t> target) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::onSelectScry: curUser is null (Java NPE'd "
			"at curUser.pos, TalismanOfForesight.java:142)");
	}
	if (!target.has_value() || *target == curUser->pos) {
		return;
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::onSelectScry: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.adjacent, TalismanOfForesight.java:145)");
	}

	int32_t selected = *target;

	// enforces at least 2 tiles of distance
	if (Dungeon::level->adjacent(selected, curUser->pos)) {
		selected += (selected - curUser->pos);
	}

	float dist = Dungeon::level->trueDistance(curUser->pos, selected);

	if (dist > maxDist()) {
		mechanics::Ballistica trajectory(curUser->pos, selected,
		                                 mechanics::Ballistica::STOP_TARGET);
		int32_t i = 0;
		while (i < trajectory.path.size() &&
		       Dungeon::level->trueDistance(curUser->pos,
		                                    trajectory.path.get(i)) <=
		           maxDist()) {
			selected = trajectory.path.get(i);
			i++;
		}
		dist = Dungeon::level->trueDistance(curUser->pos, selected);

	} else if (dist < 5.0f) {
		mechanics::Ballistica trajectory(curUser->pos, selected,
		                                 mechanics::Ballistica::WONT_STOP);
		int32_t i = 0;
		while (i < trajectory.path.size() &&
		       Dungeon::level->trueDistance(curUser->pos,
		                                    trajectory.path.get(i)) <= 5.0f) {
			selected = trajectory.path.get(i);
			i++;
		}
		dist = Dungeon::level->trueDistance(curUser->pos, selected);
	}

	// starts at 160 degrees, loses 5% per tile of distance
	// roughly 123/96/74/57/44 degrees at 5/10/15/20/25 tiles
	const float rawAngle =
		160.0f * static_cast<float>(
		              spd::Math::pow(0.95, static_cast<double>(dist)));
	const float angle = static_cast<float>(spd::Math::round(rawAngle));

	mechanics::ConeAOE cone(
		mechanics::Ballistica(curUser->pos, selected,
		                      mechanics::Ballistica::STOP_TARGET),
		angle);

	float discoveredTiles = 0.0f;
	float discoveredTraps = 0.0f;
	float discoveredHeaps = 0.0f;
	float discoveredEnemies = 0.0f;
	float discoveredDoors = 0.0f;
	bool noticed = false;
	for (const int32_t cell : cone.cells) {
		// GameScene.checkedCell(cell, curUser.pos) -- explored-cell marking,
		// rendering only.
		if (Dungeon::level->discoverable[static_cast<size_t>(cell)] &&
		    !(Dungeon::level->mapped[static_cast<size_t>(cell)] ||
		      Dungeon::level->visited[static_cast<size_t>(cell)])) {
			Dungeon::level->mapped[static_cast<size_t>(cell)] = true;
			discoveredTiles++;
		}

		if (Dungeon::level->secret[static_cast<size_t>(cell)]) {
			const int32_t oldValue =
				Dungeon::level->map[static_cast<size_t>(cell)];
			// GameScene.discoverTile(cell, oldValue) -- tilemap rendering.
			Dungeon::level->discover(cell);
			// ScrollOfMagicMapping.discover(cell) -- particle VFX (a loud
			// stub); skipped headless, the WandOfPrismaticLight rule.
			noticed = true;

			if (oldValue == levels::Terrain::SECRET_TRAP) {
				const spd::Ref<levels::traps::Trap>& trap =
					Dungeon::level->traps.get(cell);
				if (trap != nullptr &&
				    trap->isInstanceOf(kTenguDartTrap)) {
					// due to there being so many, Tengu traps give less exp
					discoveredTraps += 0.4f;
				} else {
					discoveredTraps++;
				}
			} else if (oldValue == levels::Terrain::SECRET_DOOR) {
				discoveredDoors++;
			}
		}

		actors::Char* const ch = actors::Actor::findChar(cell);
		if (ch != nullptr &&
		    (ch->alignment != actors::Char::Alignment::NEUTRAL ||
		     isMimic(*ch)) &&
		    ch->alignment != curUser->alignment) {
			actors::buffs::Buff::append<CharAwareness>(
				curUser->shared_from_this(), kCharAwarenessName,
				static_cast<float>(5 + 2 * level()))
				->charID = ch->id();

			artifactProc(*ch, visiblyUpgraded(), spd::Math::toInt(dist));

			if (!curUser->fieldOfView[static_cast<size_t>(ch->pos)] &&
			    ch->buff(kCharDetectTrackerName) == nullptr) {
				discoveredEnemies++;
				actors::buffs::Buff::affect<CharDetectTracker>(
					ch->shared_from_this(), kCharDetectTrackerName);
			}
		}

		const spd::Ref<Heap>& h = Dungeon::level->heaps.get(cell);
		if (h != nullptr) {
			actors::buffs::Buff::append<HeapAwareness>(
				curUser->shared_from_this(), kHeapAwarenessName,
				static_cast<float>(5 + 2 * level()))
				->pos = h->pos;

			if (!h->seen) {
				discoveredHeaps++;
			}
		}
	}

	// capped to ensure empty scans aren't too rewarding
	exp += spd::Math::toInt(spd::Math::min(discoveredTiles, 2 * dist));
	exp += spd::Math::toInt(5 * discoveredTraps);
	exp += spd::Math::toInt(10 * discoveredHeaps);
	exp += spd::Math::toInt(20 * discoveredEnemies);
	exp += spd::Math::toInt(100 * discoveredDoors);
	if (exp >= 50 + 50 * level() && level() < levelCap) {
		exp -= 50 + 50 * level();
		upgrade();
		// Java (:242): Catalog.countUse(TalismanOfForesight.class).
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUse(cls);
		}
		// Java (:243): GLog.p(Messages.get(TalismanOfForesight.class,
		//                                "levelup")).
		utils::GLog::p(
			messages::Messages::get(staticMessageClass(), "levelup"));
	}
	Item::updateQuickslot();

	// Java: charge -= dist; -- the compound assignment narrows back to int,
	// truncating toward zero.
	charge_ = spd::Math::toInt(static_cast<float>(charge_) - dist);
	actors::buffs::Invisibility::dispel(*curUser);
	actors::hero::talent::onArtifactUsed();
	Item::updateQuickslot();
	Dungeon::observe();
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"TalismanOfForesight::onSelectScry: Dungeon.hero is null (Java "
			"NPE'd at Dungeon.hero.checkVisibleMobs, "
			"TalismanOfForesight.java:252)");
	}
	Dungeon::hero->checkVisibleMobs();
	// GameScene.updateFog() -- tilemap rendering.

	if (curUser->sprite != nullptr) {
		// Java (:255): curUser.sprite.zap(target).
		curUser->sprite->zap(selected);
	}
	curUser->spendAndNext(actors::Actor::TICK);
	// Java (:257-258): Sample.INSTANCE.play(Assets.Sounds.SCAN);
	//                  if (noticed) Sample.INSTANCE.play(Assets.Sounds.SECRET).
	watabou::noosa::Sample::instance().play(Assets::Sounds::SCAN);
	if (noticed) {
		watabou::noosa::Sample::instance().play(Assets::Sounds::SECRET);
	}
}

// ---------------------------------------------------------------------------
// Save (:272-286).
// ---------------------------------------------------------------------------

// Java (:274-278).
void TalismanOfForesight::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	bundle.putBool(WARN, warn);
}

// Java (:280-284).
void TalismanOfForesight::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	warn = bundle.getBoolean(WARN);
}

// ---------------------------------------------------------------------------
// Foresight (:288-383).
// ---------------------------------------------------------------------------

// Java (:290-315).
bool TalismanOfForesight::Foresight::act() {
	spend(TICK);

	if (talisman_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Foresight::act on a buff with no TalismanOfForesight owner");
	}

	if (talisman_->charge_ < talisman_->chargeCap && !talisman_->cursed &&
	    target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Foresight::act: target is null (Java NPE'd at target.buff, "
			"TalismanOfForesight.java:296)");
	}
	if (talisman_->charge_ < talisman_->chargeCap && !talisman_->cursed &&
	    target->buff(kMagicImmune) == nullptr &&
	    actors::buffs::Regeneration::regenOn()) {
		// fully charges in 1500 turns at +0, scaling to 750 turns at +10.
		float chargeGain = (0.067f + (talisman_->level() * 0.0067f));
		chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
		talisman_->partialCharge += chargeGain;

		while (talisman_->partialCharge >= 1.0f) {
			talisman_->partialCharge -= 1.0f;
			talisman_->charge_++;
			if (talisman_->charge_ >= talisman_->chargeCap) {
				talisman_->partialCharge = 0.0f;
				// Java: GLog.p(Messages.get(TalismanOfForesight.class,
				//                          "full_charge")).
				utils::GLog::p(messages::Messages::get(
					TalismanOfForesight::staticMessageClass(),
					"full_charge"));
			}
			Item::updateQuickslot();
		}
	}

	return true;
}

// Java (:317-367).
void TalismanOfForesight::Foresight::checkAwareness() {
	if (talisman_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Foresight::checkAwareness on a buff with no TalismanOfForesight "
			"owner");
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Foresight::checkAwareness: target is null (Java NPE'd at "
			"target.pos, TalismanOfForesight.java:322)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Foresight::checkAwareness: Dungeon.level is null (Java NPE'd "
			"at Dungeon.level.width, TalismanOfForesight.java:322)");
	}

	bool smthFound = false;

	const int32_t distance = 3;

	const int32_t cx = target->pos % Dungeon::level->width();
	const int32_t cy = target->pos / Dungeon::level->width();
	int32_t ax = cx - distance;
	if (ax < 0) {
		ax = 0;
	}
	int32_t bx = cx + distance;
	if (bx >= Dungeon::level->width()) {
		bx = Dungeon::level->width() - 1;
	}
	int32_t ay = cy - distance;
	if (ay < 0) {
		ay = 0;
	}
	int32_t by = cy + distance;
	if (by >= Dungeon::level->height()) {
		by = Dungeon::level->height() - 1;
	}

	for (int32_t y = ay; y <= by; y++) {
		for (int32_t x = ax, p = ax + y * Dungeon::level->width(); x <= bx;
		     x++, p++) {
			if (Dungeon::level->heroFOV[static_cast<size_t>(p)] &&
			    Dungeon::level->secret[static_cast<size_t>(p)] &&
			    Dungeon::level->map[static_cast<size_t>(p)] !=
			        levels::Terrain::SECRET_DOOR) {
				const spd::Ref<levels::traps::Trap>& trap =
					Dungeon::level->traps.get(p);
				if (trap != nullptr && trap->canBeSearched) {
					smthFound = true;
				}
			}
		}
	}

	if (smthFound && !talisman_->cursed &&
	    target->buff(kMagicImmune) == nullptr) {
		if (!talisman_->warn) {
			// Java: GLog.w(Messages.get(this, "uneasy")).
			utils::GLog::w(
				messages::Messages::get(messageClass(), "uneasy"));
			actors::hero::Hero* const hero = target->asHero();
			if (hero != nullptr) {
				hero->interrupt();
			}
			talisman_->warn = true;
		}
	} else {
		talisman_->warn = false;
	}
}

// Java (:369-374).
void TalismanOfForesight::Foresight::charge(int32_t boost) {
	if (talisman_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Foresight::charge on a buff with no TalismanOfForesight owner");
	}
	if (talisman_->cursed ||
	    (target != nullptr && target->buff(kMagicImmune) != nullptr)) {
		return;
	}
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Foresight::charge: target is null (Java NPE'd at target.buff, "
			"TalismanOfForesight.java:370)");
	}
	talisman_->charge_ = spd::Math::min(talisman_->charge_ + boost,
	                                   talisman_->chargeCap);
	Item::updateQuickslot();
}

// Java (:376-382). The icon ids are the ported BuffIndicator constants.
int32_t TalismanOfForesight::Foresight::icon() {
	if (talisman_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Foresight::icon on a buff with no TalismanOfForesight owner");
	}
	if (talisman_->warn) {
		return ui::BuffIndicator::FORESIGHT;
	}
	return ui::BuffIndicator::NONE;
}

// ---------------------------------------------------------------------------
// CharAwareness (:385-410).
// ---------------------------------------------------------------------------

// Java (:391-396).
void TalismanOfForesight::CharAwareness::detach() {
	actors::buffs::FlavourBuff::detach();
	Dungeon::observe();
	// GameScene.updateFog() -- tilemap rendering.
}

// Java (:398-402).
void TalismanOfForesight::CharAwareness::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(CHAR_ID, charID);
}

// Java (:404-408).
void TalismanOfForesight::CharAwareness::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::FlavourBuff::restoreFromBundle(bundle);
	charID = bundle.getInt(CHAR_ID);
}

// ---------------------------------------------------------------------------
// HeapAwareness (:412-444).
// ---------------------------------------------------------------------------

// Java's field initializers (:415-416) read the current depth/branch.
TalismanOfForesight::HeapAwareness::HeapAwareness() {
	depth = Dungeon::depth;
	branch = Dungeon::branch;
}

// Java (:422-427).
void TalismanOfForesight::HeapAwareness::detach() {
	actors::buffs::FlavourBuff::detach();
	Dungeon::observe();
	// GameScene.updateFog() -- tilemap rendering.
}

// Java (:429-435).
void TalismanOfForesight::HeapAwareness::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::FlavourBuff::storeInBundle(bundle);
	bundle.putInt(POS, pos);
	bundle.putInt(DEPTH, depth);
	bundle.putInt(BRANCH, branch);
}

// Java (:437-443).
void TalismanOfForesight::HeapAwareness::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::FlavourBuff::restoreFromBundle(bundle);
	pos = bundle.getInt(POS);
	depth = bundle.getInt(DEPTH);
	branch = bundle.getInt(BRANCH);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* TalismanOfForesight::Foresight::javaClassName() const {
	return kForesightName;
}

bool TalismanOfForesight::Foresight::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kForesightName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TalismanOfForesight::Foresight::messageClass()
	const {
	static const messages::MessageClass kChain{
		kForesightName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* TalismanOfForesight::CharDetectTracker::javaClassName() const {
	return kCharDetectTrackerName;
}

bool TalismanOfForesight::CharDetectTracker::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCharDetectTrackerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass*
TalismanOfForesight::CharDetectTracker::messageClass() const {
	static const messages::MessageClass kChain{
		kCharDetectTrackerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

const char* TalismanOfForesight::CharAwareness::javaClassName() const {
	return kCharAwarenessName;
}

bool TalismanOfForesight::CharAwareness::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kCharAwarenessName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TalismanOfForesight::CharAwareness::messageClass()
	const {
	static const messages::MessageClass kChain{
		kCharAwarenessName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

const char* TalismanOfForesight::HeapAwareness::javaClassName() const {
	return kHeapAwarenessName;
}

bool TalismanOfForesight::HeapAwareness::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kHeapAwarenessName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* TalismanOfForesight::HeapAwareness::messageClass()
	const {
	static const messages::MessageClass kChain{
		kHeapAwarenessName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

const char* TalismanOfForesight::javaClassName() const {
	return kName;
}

const messages::MessageClass* TalismanOfForesight::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* TalismanOfForesight::messageClass() const {
	return staticMessageClass();
}

bool TalismanOfForesight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight",
	TalismanOfForesight);
const bool kRegisteredForesight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$Foresight",
	TalismanOfForesight::Foresight);
const bool kRegisteredTracker = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharDetectTracker",
	TalismanOfForesight::CharDetectTracker);
const bool kRegisteredAwareness = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$CharAwareness",
	TalismanOfForesight::CharAwareness);
const bool kRegisteredHeap = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TalismanOfForesight$HeapAwareness",
	TalismanOfForesight::HeapAwareness);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
