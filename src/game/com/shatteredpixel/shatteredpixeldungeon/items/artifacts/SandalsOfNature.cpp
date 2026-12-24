// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// SandalsOfNature (SPN v4.0.3), implementation. SandalsOfNature.h owns the
// port's scope, its field-type map and its refusals.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/SandalsOfNature.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bags/Bag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/CellSelector.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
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
	"SandalsOfNature";
const char* const kNaturalismName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature$Naturalism";

// Classes the ported bodies name. MagicImmune and GuidingLight are ported, so
// the buff() checks and the artifact proc are real; Plant.Seed is the ported
// seed base.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kPlantSeed =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Plant$Seed";
const char* const kPlantsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.plants.";

const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java (:244-245): private save keys.
const char* const SEEDS = "seeds";
const char* const CUR_SEED_EFFECT = "cur_seed_effect";

// The 12 seed classes and their charge requirements, Java (:104-118). The
// HashMap's iteration order is never used (only get/put), so a linear scan of
// this fixed table is exactly equivalent. Each entry also carries the
// MessageClass chain Messages.get(seedClass, ...) needs: Seed -> Plant.Seed.
struct SeedInfo {
	const char* name;
	int32_t chargeReq;
	messages::MessageClass message;
};

const std::vector<SeedInfo>& seedTable() {
	static const std::vector<SeedInfo> table = [] {
		const messages::MessageClass* const seedBase =
			plants::Plant::Seed::staticMessageClass();
		std::vector<SeedInfo> t;
		// Java's put order, kept for a readable diff against the Java static
		// initialiser (:88-118).
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Rotberry$Seed",
		             8, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                 "Rotberry$Seed",
		                 seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Firebloom$Seed",
		             20, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Firebloom$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Swiftthistle$Seed",
		             20, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Swiftthistle$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Sungrass$Seed",
		             80, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Sungrass$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Icecap$Seed",
		             20, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Icecap$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Stormvine$Seed",
		             20, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Stormvine$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Sorrowmoss$Seed",
		             20, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Sorrowmoss$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Mageroyal$Seed",
		             12, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Mageroyal$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Earthroot$Seed",
		             40, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Earthroot$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Starflower$Seed",
		             40, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Starflower$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Fadeleaf$Seed",
		             12, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Fadeleaf$Seed",
		                  seedBase}});
		t.push_back({"com.shatteredpixel.shatteredpixeldungeon.plants."
		             "Blindweed$Seed",
		             12, {"com.shatteredpixel.shatteredpixeldungeon.plants."
		                  "Blindweed$Seed",
		                  seedBase}});
		return t;
	}();
	return table;
}

// Java's seedChargeReqs.get(seed) followed by int unboxing: an unknown seed is
// a NullPointerException there. desc() would print "null" instead, but no
// normal play can reach an unknown class (the table covers every base seed),
// so the port refuses uniformly and loudly.
const SeedInfo& requireSeedInfo(const spd::Class* seed) {
	if (seed == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature: curSeedEffect is null (Java NPE'd at "
			"seedChargeReqs.get(null), SandalsOfNature.java:132)");
	}
	for (const SeedInfo& info : seedTable()) {
		if (std::strcmp(info.name, seed->name) == 0) {
			return info;
		}
	}
	spd::throwJavaException(
		"NullPointerException",
		"SandalsOfNature: seedChargeReqs has no entry for %s (Java "
		"unboxed null)",
		seed->name);
}

// Java's boolean[] index throws ArrayIndexOutOfBoundsException; the port's
// BoolArray is a std::vector and an unchecked index would be UB.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& flags, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= flags.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(flags.size()));
	}
	return flags[static_cast<size_t>(i)] != 0;
}

// The port's registry entry for an item class. Java's item.getClass() always
// exists; a missing registry entry is a port wiring bug, refused loudly.
const spd::Class* requireClass(const Item& item) {
	const spd::Class* const cls = spd::findClass(item.javaClassName());
	if (cls == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"SandalsOfNature: no C++ registry entry for %s",
			item.javaClassName());
	}
	return cls;
}

// Artifact.artifactProc(Char, int, int) (Artifact.java:158-180). The ported
// Artifact base does not carry it (Artifact.h documents that), so this is an
// exact file-local copy, the same one MasterThievesArmband.cpp keeps:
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

// Java's anonymous WndBag.ItemSelector (:288-331). Kept as a named local class
// because C++ has no anonymous subclasses.
class SeedItemSelector : public windows::WndBag::ItemSelector {
public:
	explicit SeedItemSelector(spd::Ref<SandalsOfNature> sandals)
	    : sandals_(std::move(sandals)) {}

	std::string textPrompt() override {
		return sandals_->textPrompt().c_str();
	}

	const spd::Class* preferredBag() override {
		return spd::findClass(
			"com.shatteredpixel.shatteredpixeldungeon.items.bags."
			"VelvetPouch");
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item != nullptr && sandals_->itemSelectable(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		sandals_->onSelectSeed(item.get());
	}

private:
	spd::Ref<SandalsOfNature> sandals_;
};

// Java's anonymous CellSelector.Listener cellSelector (:333-372). Kept as a
// named local class because C++ has no anonymous subclasses.
class RootCellListener : public scenes::CellSelector::Listener {
public:
	explicit RootCellListener(spd::Ref<SandalsOfNature> sandals)
	    : sandals_(std::move(sandals)) {}

	void onSelect(std::optional<int32_t> cell) override {
		sandals_->onSelectCell(cell);
	}

	std::string prompt() override {
		return messages::Messages::get(
			SandalsOfNature::staticMessageClass(), "prompt_target")
			.c_str();
	}

private:
	spd::Ref<SandalsOfNature> sandals_;
};

}  // namespace

// Java (:71-80).
SandalsOfNature::SandalsOfNature() {
	image_ = sprites::ItemSpriteSheet::ARTIFACT_SANDALS;
	exp = 0;
	levelCap = 3;

	charge_ = 0;
	chargeCap = 100;

	defaultAction_ = spd::String(AC_ROOT);
}

// ---------------------------------------------------------------------------
// Actions (:120-157).
// ---------------------------------------------------------------------------

// Java (:120-136).
spd::ArrayList<spd::String> SandalsOfNature::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::actions: hero is null (Java NPE'd at "
			"hero.buff, SandalsOfNature.java:123)");
	}

	if (hero->buff(kMagicImmune) != nullptr) {
		return actions;
	}
	if (isEquipped(hero) && !cursed) {
		actions.add(spd::String(AC_FEED));
	}
	if (isEquipped(hero) && !cursed && curSeedEffect != nullptr &&
	    charge_ >= requireSeedInfo(curSeedEffect).chargeReq) {
		actions.add(spd::String(AC_ROOT));
	}
	return actions;
}

// Java (:138-157). super.execute is EquipableItem's.
void SandalsOfNature::execute(actors::hero::Hero* hero,
                              const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::execute: hero is null (Java NPE'd at "
			"hero.buff, SandalsOfNature.java:142)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_FEED)) {
		// Java (:145): GameScene.selectItem(itemSelector).
		scenes::GameScene::selectItem(spd::makeRef<SeedItemSelector>(
			std::static_pointer_cast<SandalsOfNature>(selfRef())));
	} else if (action.equals(AC_ROOT) && !cursed) {
		if (!isEquipped(hero)) {
			// Java: GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (curSeedEffect == nullptr) {
			// Java: GLog.i(Messages.get(this, "no_effect")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_effect"));
		} else if (charge_ < requireSeedInfo(curSeedEffect).chargeReq) {
			// Java: GLog.i(Messages.get(this, "low_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "low_charge"));
		} else {
			// Java (:153): GameScene.selectCell(cellSelector).
			scenes::GameScene::selectCell(spd::makeRef<RootCellListener>(
				std::static_pointer_cast<SandalsOfNature>(selfRef())));
		}
	}
}

// ---------------------------------------------------------------------------
// Charge (:159-179).
// ---------------------------------------------------------------------------

// Java (:159-162). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> SandalsOfNature::passiveBuff() {
	const spd::Ref<Naturalism> buff = spd::makeRef<Naturalism>();
	buff->sandals_ = this;
	return buff;
}

// Java (:164-179).
void SandalsOfNature::charge(actors::hero::Hero* target, float amount) {
	if (cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::charge: target is null (Java NPE'd at "
			"target.buff, SandalsOfNature.java:166)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (charge_ < chargeCap) {
		partialCharge += 2 * amount;
		while (partialCharge >= 1.0f) {
			charge_++;
			partialCharge--;
		}
		if (charge_ >= chargeCap) {
			charge_ = chargeCap;
			partialCharge = 0;
		}
		Item::updateQuickslot();
	}
}

// ---------------------------------------------------------------------------
// Name/description (:189-230).
// ---------------------------------------------------------------------------

// Java (:189-193).
spd::String SandalsOfNature::name() {
	if (level() == 0) {
		return Item::name();
	}
	return messages::Messages::get(
		messageClass(), messages::Messages::format("name_%d", level()));
}

// Java (:195-221).
spd::String SandalsOfNature::desc() {
	spd::String result = messages::Messages::get(
		messageClass(),
		messages::Messages::format("desc_%d", level() + 1));

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), SandalsOfNature.java:199)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		result = result + "\n\n";
		if (!cursed) {
			result = result +
			         messages::Messages::get(messageClass(), "desc_hint");
		} else {
			result = result +
			         messages::Messages::get(messageClass(), "desc_cursed");
		}
	}

	if (curSeedEffect != nullptr) {
		const SeedInfo& info = requireSeedInfo(curSeedEffect);
		result = result + "\n\n" +
		         messages::Messages::get(
		             messageClass(), "desc_ability",
		             messages::Messages::titleCase(
		                 messages::Messages::get(&info.message, "name")),
		             info.chargeReq);
	}

	if (!seeds.isEmpty()) {
		result = result + "\n\n" +
		         messages::Messages::get(messageClass(), "desc_seeds",
		                                 seeds.size());
	}

	return result;
}

// Java (:223-230).
Item& SandalsOfNature::upgrade() {
	if (level() < 0) image_ = sprites::ItemSpriteSheet::ARTIFACT_SANDALS;
	else if (level() == 0) image_ = sprites::ItemSpriteSheet::ARTIFACT_SHOES;
	else if (level() == 1) image_ = sprites::ItemSpriteSheet::ARTIFACT_BOOTS;
	else if (level() >= 2) image_ = sprites::ItemSpriteSheet::ARTIFACT_GREAVES;
	return Item::upgrade();
}

// Java (:232-236).
bool SandalsOfNature::canUseSeed(const Item& item) {
	if (!item.isInstanceOf(kPlantSeed)) return false;
	const spd::Class* const cls = requireClass(item);
	return !seeds.contains(cls) &&
	       (level() < 3 || curSeedEffect != cls);
}

// Java (:238-242). super.reset() is Item's (Artifact does not override it);
// visibleLevel is unused by this body in Java too.
void SandalsOfNature::resetForTrinity(int32_t visibleLevel) {
	(void)visibleLevel;
	Item::reset();
	curSeedEffect = nullptr;
}

// ---------------------------------------------------------------------------
// Save (:244-268).
// ---------------------------------------------------------------------------

// Java (:244-252).
void SandalsOfNature::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	const std::vector<const spd::Class*> seedArray = seeds.toArray();
	bundle.putClassArray(SEEDS,
	                     seedArray.empty() ? nullptr : seedArray.data(),
	                     seedArray.size());
	bundle.putClass(CUR_SEED_EFFECT, curSeedEffect);
}

// Java (:254-268).
void SandalsOfNature::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);

	seeds.clear();
	if (bundle.contains(SEEDS)) {
		for (spd::Class* const seed : bundle.getClassArray(SEEDS)) {
			if (seed != nullptr) seeds.add(seed);
		}
	}
	curSeedEffect = bundle.getClass(CUR_SEED_EFFECT);

	if (level() == 1) image_ = sprites::ItemSpriteSheet::ARTIFACT_SHOES;
	else if (level() == 2) image_ = sprites::ItemSpriteSheet::ARTIFACT_BOOTS;
	else if (level() >= 3) image_ = sprites::ItemSpriteSheet::ARTIFACT_GREAVES;
}

// ---------------------------------------------------------------------------
// The item selector (:288-331), without the window.
// ---------------------------------------------------------------------------

// Java (:291-293).
spd::String SandalsOfNature::textPrompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// Java (:301-303).
bool SandalsOfNature::itemSelectable(const Item& item) {
	return canUseSeed(item);
}

// Java (:306-330), Java's onSelect(Item) body.
void SandalsOfNature::onSelectSeed(Item* item) {
	if (item == nullptr || !item->isInstanceOf(kPlantSeed)) return;

	const spd::Class* const seedClass = requireClass(*item);
	if (level() < 3) {
		seeds.add(0, seedClass);
	}
	curSeedEffect = seedClass;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::onSelectSeed: Dungeon.hero is null (Java NPE'd "
			"at hero.sprite, SandalsOfNature.java:311)");
	}
	actors::hero::Hero& hero = *Dungeon::hero;

	if (hero.sprite != nullptr) {
		// Java (:312): hero.sprite.operate( hero.pos ).
		hero.sprite->operate(hero.pos);
	}
	// Java (:313): Sample.INSTANCE.play( Assets.Sounds.PLANT ).
	watabou::noosa::Sample::instance().play(Assets::Sounds::PLANT);
	hero.busy();
	hero.spend(actors::Actor::TICK);

	// needs 3/5/7 seeds to upgrade to +3/+6/+10
	if (seeds.size() >= 3 + (level() * 2)) {
		seeds.clear();
		upgrade();
		// Java (:320): Catalog.countUses(SandalsOfNature.class,
		//                                level() == 3 ? 4 : 3).
		const spd::Class* const cls = spd::findClass(javaClassName());
		if (cls != nullptr) {
			journal::Catalog::countUses(cls, level() == 3 ? 4 : 3);
		}
		if (level() >= 1 && level() <= 3) {
			// Java (:322): GLog.p(Messages.get(SandalsOfNature.class,
			//                                "levelup")).
			utils::GLog::p(
				messages::Messages::get(staticMessageClass(), "levelup"));
		}
	} else {
		// Java (:326): GLog.i(Messages.get(SandalsOfNature.class,
		//                                "absorb_seed")).
		utils::GLog::i(
			messages::Messages::get(staticMessageClass(), "absorb_seed"));
	}

	item->detach(&hero.belongings.backpack);
}

// ---------------------------------------------------------------------------
// The cell selector (:333-372), without the window.
// ---------------------------------------------------------------------------

// Java (:335-367).
void SandalsOfNature::onSelectCell(std::optional<int32_t> cell) {
	if (!cell.has_value()) return;

	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::onSelectCell: curUser is null (Java NPE'd at "
			"curUser.pos, SandalsOfNature.java:339)");
	}
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::onSelectCell: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.heroFOV, SandalsOfNature.java:339)");
	}

	const int32_t target = *cell;
	if (!flagAt(Dungeon::level->heroFOV, target,
	            "SandalsOfNature::onSelectCell(heroFOV)") ||
	    Dungeon::level->distance(curUser->pos, target) > 3) {
		// Java (:340): GLog.w(Messages.get(SandalsOfNature.class,
		//                               "out_of_range")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "out_of_range"));
		return;
	}

	const mechanics::Ballistica aim(curUser->pos, target,
	                                mechanics::Ballistica::STOP_TARGET);
	for (const int32_t c : aim.subPath(0, aim.dist)) {
		(void)c;
		// CellEmitter.get(c).burst(LeafParticle.GENERAL, 6) -- VFX.
	}

	// Splash.at(...) -- VFX.
	actors::buffs::Invisibility::dispel(*curUser);

	const SeedInfo& info = requireSeedInfo(curSeedEffect);
	spd::Bundlable* const raw = spd::newInstance(curSeedEffect->name);
	if (raw == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SandalsOfNature::onSelectCell: no C++ class for %s (Java's "
			"Reflection.newInstance returned null and the cast NPE'd, "
			"SandalsOfNature.java:351)",
			curSeedEffect->name);
	}
	// Java's blind ((Plant.Seed) ...) cast, the Thief::restore rule: the
	// package check rejects the common corrupt case, then Seed's class
	// contract is checked before the cast.
	if (std::strncmp(raw->javaClassName(), kPlantsPrefix,
	                 std::strlen(kPlantsPrefix)) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"SandalsOfNature::onSelectCell: %s cannot be cast to Plant.Seed",
			raw->javaClassName());
	}
	items::Item* const asItem = static_cast<items::Item*>(raw);
	if (!asItem->isInstanceOf(kPlantSeed)) {
		spd::throwJavaException(
			"ClassCastException",
			"SandalsOfNature::onSelectCell: %s cannot be cast to Plant.Seed",
			raw->javaClassName());
	}
	plants::Plant::Seed* const seed =
		static_cast<plants::Plant::Seed*>(asItem);

	const spd::Ref<plants::Plant> plant = seed->couch(target, nullptr);
	// Java passes the char standing on the cell (possibly null). activate()
	// is per-plant; an unported visual branch refuses inside the plant.
	plant->activate(actors::Actor::findChar(target));

	// Java (:353-354): Sample.INSTANCE.play(Assets.Sounds.PLANT);
	//                  Sample.INSTANCE.playDelayed(Assets.Sounds.TRAMPLE,
	//                      0.25f, 1, Random.Float(0.96f, 1.05f)).
	watabou::noosa::Sample::instance().play(Assets::Sounds::PLANT);
	watabou::noosa::Sample::instance().playDelayed(
		watabou::noosa::Sample::idFor(Assets::Sounds::TRAMPLE), 0.25f, 1.0f,
		com::watabou::utils::Random::Float(0.96f, 1.05f));

	actors::Char* const occupant = actors::Actor::findChar(target);
	if (occupant != nullptr) {
		artifactProc(*occupant, visiblyUpgraded(), info.chargeReq);
	}

	charge_ -= info.chargeReq;
	actors::hero::talent::onArtifactUsed();
	Item::updateQuickslot();
	curUser->spendAndNext(1.0f);
}

// ---------------------------------------------------------------------------
// Naturalism (:270-286).
// ---------------------------------------------------------------------------

// Java (:271-285).
void SandalsOfNature::Naturalism::charge() {
	if (sandals_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"Naturalism::charge on a buff with no SandalsOfNature owner");
	}

	if (sandals_->cursed) return;
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Naturalism::charge: target is null (Java NPE'd at target.buff, "
			"SandalsOfNature.java:272)");
	}
	if (target->buff(kMagicImmune) != nullptr) return;

	if (sandals_->charge_ < sandals_->chargeCap) {
		// 0.5 charge per grass at +0, up to 1.5 at +10
		float chargeGain =
			(3.0f + 2.0f * static_cast<float>(sandals_->level())) / 6.0f;
		chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
		sandals_->partialCharge += spd::Math::max(0.0f, chargeGain);
		while (sandals_->partialCharge >= 1.0f) {
			sandals_->charge_++;
			sandals_->partialCharge--;
		}
		sandals_->charge_ = spd::Math::min(sandals_->charge_,
		                                  sandals_->chargeCap);
		Item::updateQuickslot();
	}
}

const char* SandalsOfNature::Naturalism::javaClassName() const {
	return kNaturalismName;
}

bool SandalsOfNature::Naturalism::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kNaturalismName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

// No staticMessageClass helper here: ArtifactBuff::messageClass() is a
// non-static virtual, so the chain's parent link can only be read from an
// instance (the same shape HornOfPlenty's nested buffs use).
const messages::MessageClass* SandalsOfNature::Naturalism::messageClass()
	const {
	static const messages::MessageClass kChain{
		kNaturalismName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* SandalsOfNature::javaClassName() const {
	return kName;
}

const messages::MessageClass* SandalsOfNature::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* SandalsOfNature::messageClass() const {
	return staticMessageClass();
}

bool SandalsOfNature::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature",
	SandalsOfNature);
const bool kRegisteredNaturalism = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"SandalsOfNature$Naturalism",
	SandalsOfNature::Naturalism);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
