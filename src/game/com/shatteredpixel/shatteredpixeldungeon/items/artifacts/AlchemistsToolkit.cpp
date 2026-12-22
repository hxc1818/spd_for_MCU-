// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// AlchemistsToolkit (SPN v4.0.3), implementation. AlchemistsToolkit.h owns
// the port's scope and its guarded dependencies.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/AlchemistsToolkit.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/AlchemyScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
	"AlchemistsToolkit";
const char* const kKitEnergyName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"AlchemistsToolkit$kitEnergy";

// Buffs the ported bodies name. MagicImmune is unported, so only its name can
// be queried (a present buff still suppresses the effect exactly as in Java).
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";

// Java (:205): private static final String WARM_UP = "warm_up";
const char* const WARM_UP = "warm_up";

// Java (:59): private float warmUpDelay;
constexpr float WARM_UP_FULL = 101.0f;
constexpr float WARM_UP_START = 100.0f;

// target.buff(MagicImmune.class) with Java's NPE on a null target.
bool hasMagicImmune(actors::Char* target, const char* where) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: target is null (Java NPE'd at target.buff, "
			"AlchemistsToolkit.java)", where);
	}
	return target->buff(kMagicImmune) != nullptr;
}

// Java's anonymous WndOptions in the ENERGIZE branch (:104-139). Kept as a
// named local class because C++ has no anonymous subclasses.
class KitEnergizeOptions : public windows::WndOptions {
public:
	KitEnergizeOptions(spd::Ref<AlchemistsToolkit> toolkit, int32_t maxLevels)
	    : WndOptions(
	          spd::makeRef<sprites::ItemSprite>(
	              sprites::ItemSpriteSheet::ARTIFACT_TOOLKIT),
	          messages::Messages::titleCase(toolkit->name()).str(),
	          messages::Messages::get(toolkit->messageClass(), "energize_desc")
	              .str(),
	          maxLevels > 1
	              ? std::vector<std::string>{
	                    messages::Messages::get(toolkit->messageClass(),
	                                            "energize_1")
	                        .str(),
	                    messages::Messages::get(toolkit->messageClass(),
	                                            "energize_all", 6 * maxLevels,
	                                            maxLevels)
	                        .str()}
	              : std::vector<std::string>{
	                    messages::Messages::get(toolkit->messageClass(),
	                                            "energize_1")
	                        .str()}),
	      toolkit_(std::move(toolkit)), maxLevels_(maxLevels) {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);

		if (index == 0 || index == 1) {
			const int32_t levels = index == 0 ? 1 : maxLevels_;
			Dungeon::energy -= 6 * levels;
			watabou::noosa::Sample::instance().play(Assets::Sounds::DRINK);
			watabou::noosa::Sample::instance().playDelayed(
			    watabou::noosa::Sample::idFor(Assets::Sounds::PUFF), 0.5f);
			if (Dungeon::hero != nullptr && Dungeon::hero->sprite != nullptr) {
				Dungeon::hero->sprite->operate(Dungeon::hero->pos);
			}
			if (index == 0) {
				toolkit_->upgrade();
			} else {
				toolkit_->upgrade(maxLevels_);
			}
			const spd::Class* const cls =
			    spd::findClass(toolkit_->javaClassName());
			if (cls != nullptr) {
				if (index == 0) {
					journal::Catalog::countUse(cls);
				} else {
					journal::Catalog::countUses(cls, maxLevels_);
				}
			}
		}
	}

	bool hasIcon(int index) override {
		(void)index;
		return true;
	}

	spd::Ref<watabou::noosa::Image> getIcon(int index) override {
		(void)index;
		return spd::makeRef<sprites::ItemSprite>(
		    sprites::ItemSpriteSheet::ENERGY);
	}

private:
	spd::Ref<AlchemistsToolkit> toolkit_;
	int32_t maxLevels_;
};

}  // namespace

// Java (:46-54).
AlchemistsToolkit::AlchemistsToolkit() {
	// image = ItemSpriteSheet.ARTIFACT_TOOLKIT -- an asset id, omitted like
	// every other image in the headless port.
	defaultAction_ = spd::String(AC_BREW);

	levelCap = 10;

	charge_ = 0;
	partialCharge = 0.0f;
}

// Java (:61-71).
spd::ArrayList<spd::String> AlchemistsToolkit::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);
	// Java short-circuits: a null hero makes isEquipped false and never
	// reaches hero.buff.
	if (isEquipped(hero) && !cursed &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_BREW));
		if (level() < levelCap) {
			actions.add(spd::String(AC_ENERGIZE));
		}
	}
	return actions;
}

// Java (:73-144). The gates are real; the two windows they open are UI-only.
void AlchemistsToolkit::execute(actors::hero::Hero* hero,
                                const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"AlchemistsToolkit::execute: hero is null (Java NPE'd at "
			"hero.buff, AlchemistsToolkit.java:78)");
	}

	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_BREW)) {
		if (!isEquipped(hero)) {
			// Java: GLog.i(Messages.get(this, "need_to_equip"));
			utils::GLog::i(
			    messages::Messages::get(messageClass(), "need_to_equip"));
		} else if (cursed) {
			// Java: GLog.w(Messages.get(this, "cursed"));
			utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
		} else if (warmUpDelay > 0) {
			// Java: GLog.w(Messages.get(this, "not_ready"));
			utils::GLog::w(
			    messages::Messages::get(messageClass(), "not_ready"));
		} else {
			// Java (:85-86): AlchemyScene.assignToolkit(this);
			//                Game.switchScene(AlchemyScene.class);
			scenes::AlchemyScene::assignToolkit(
			    std::static_pointer_cast<AlchemistsToolkit>(selfRef()));
			watabou::noosa::Game::switchScene(
			    scenes::AlchemyScene::createScene);
		}
	} else if (action.equals(AC_ENERGIZE)) {
		if (!isEquipped(hero)) {
			// Java: GLog.i(Messages.get(this, "need_to_equip"));
			utils::GLog::i(
			    messages::Messages::get(messageClass(), "need_to_equip"));
		} else if (cursed) {
			// Java: GLog.w(Messages.get(this, "cursed"));
			utils::GLog::w(messages::Messages::get(messageClass(), "cursed"));
		} else if (Dungeon::energy < 6) {
			// Java: GLog.w(Messages.get(this, "need_energy"));
			utils::GLog::w(
			    messages::Messages::get(messageClass(), "need_energy"));
		} else {
			const int32_t maxLevels =
				spd::Math::min(levelCap - level(), Dungeon::energy / 6);
			// Java (:104-139): GameScene.show(new WndOptions(...) { onSelect ->
			// Dungeon.energy -= 6*levels; Sample; hero.sprite.operate;
			// upgrade(levels); Catalog.countUses(...); }).
			scenes::GameScene::show(spd::makeRef<KitEnergizeOptions>(
			    std::static_pointer_cast<AlchemistsToolkit>(selfRef()),
			    maxLevels));
		}
	}

	Item::updateQuickslot();
}

// Java (:146-153).
spd::String AlchemistsToolkit::status() {
	if (isEquipped(Dungeon::hero.get()) && warmUpDelay > 0 && !cursed) {
		return messages::Messages::format(
			"%d%%", spd::Math::max(
			            0, 100 - static_cast<int32_t>(warmUpDelay)));
	} else {
		return Artifact::status();
	}
}

// Java (:155-158). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> AlchemistsToolkit::passiveBuff() {
	const spd::Ref<kitEnergy> energy = spd::makeRef<kitEnergy>();
	energy->toolkit_ = this;
	return energy;
}

// Java (:160-169).
void AlchemistsToolkit::charge(actors::hero::Hero* target, float amount) {
	if (hasMagicImmune(target, "AlchemistsToolkit::charge")) return;
	partialCharge += 0.25f * amount;
	while (partialCharge >= 1.0f) {
		partialCharge -= 1.0f;
		charge_++;
		Item::updateQuickslot();
	}
}

// Java (:171-173).
int32_t AlchemistsToolkit::availableEnergy() {
	return charge_;
}

// Java (:175-180).
int32_t AlchemistsToolkit::consumeEnergy(int32_t amount) {
	const int32_t result = amount - charge_;
	charge_ = spd::Math::max(0, charge_ - amount);
	actors::hero::talent::onArtifactUsed();
	return spd::Math::max(0, result);
}

// Java (:182-193).
spd::String AlchemistsToolkit::desc() {
	spd::String result = messages::Messages::get(messageClass(), "desc");

	if (isEquipped(Dungeon::hero.get())) {
		if (cursed) {
			result = result + "\n\n";
			result = result +
			         messages::Messages::get(messageClass(), "desc_cursed");
		} else if (warmUpDelay > 0) {
			result = result + "\n\n";
			result = result +
			         messages::Messages::get(messageClass(), "desc_warming");
		} else {
			result = result + "\n\n";
			result = result +
			         messages::Messages::get(messageClass(), "desc_hint");
		}
	}

	return result;
}

// Java (:195-203). super.doEquip is Artifact's: the cannot-wear-two/VaultLevel
// gates, then KindofMisc's slot bookkeeping and identify().
bool AlchemistsToolkit::doEquip(actors::hero::Hero* hero) {
	if (Artifact::doEquip(hero)) {
		warmUpDelay = WARM_UP_FULL;
		return true;
	}
	return false;
}

// Java (:207-211).
void AlchemistsToolkit::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	bundle.putFloat(WARM_UP, warmUpDelay);
}

// Java (:213-217).
void AlchemistsToolkit::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	warmUpDelay = bundle.getFloat(WARM_UP);
}

// ---------------------------------------------------------------------------
// AlchemistsToolkit$kitEnergy (:219-259).
// ---------------------------------------------------------------------------

// Java (:221-238): the warm-up countdown.
bool AlchemistsToolkit::kitEnergy::act() {
	if (toolkit_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"kitEnergy::act on a buff with no AlchemistsToolkit owner");
	}
	if (toolkit_->warmUpDelay > 0) {
		if (toolkit_->level() == 10) {
			toolkit_->warmUpDelay = 0;
		} else if (toolkit_->warmUpDelay == WARM_UP_FULL) {
			toolkit_->warmUpDelay = WARM_UP_START;
		} else if (!toolkit_->cursed &&
		           !hasMagicImmune(target, "kitEnergy::act")) {
			const float turnsToWarmUp = static_cast<float>(
				static_cast<int32_t>(spd::Math::pow(
					10.0 - static_cast<double>(toolkit_->level()), 2.0)));
			toolkit_->warmUpDelay -= 100.0f / turnsToWarmUp;
		}
		Item::updateQuickslot();
	}

	spend(TICK);
	return true;
}

// Java (:240-257): 2 energy every hero level, +1 per toolkit level.
void AlchemistsToolkit::kitEnergy::gainCharge(float levelPortion) {
	if (toolkit_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"kitEnergy::gainCharge on a buff with no AlchemistsToolkit "
			"owner");
	}
	if (toolkit_->cursed) return;
	if (hasMagicImmune(target, "kitEnergy::gainCharge")) return;

	float chargeGain =
		static_cast<float>(2 + toolkit_->level()) * levelPortion;
	chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
	toolkit_->partialCharge += chargeGain;

	// charge is in increments of 1 energy.
	while (toolkit_->partialCharge >= 1.0f) {
		toolkit_->partialCharge -= 1.0f;
		toolkit_->charge_++;

		Item::updateQuickslot();
	}
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* AlchemistsToolkit::kitEnergy::javaClassName() const {
	return kKitEnergyName;
}

bool AlchemistsToolkit::kitEnergy::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kKitEnergyName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* AlchemistsToolkit::kitEnergy::messageClass()
	const {
	static const messages::MessageClass kChain{
		kKitEnergyName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* AlchemistsToolkit::javaClassName() const {
	return kName;
}

const messages::MessageClass* AlchemistsToolkit::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* AlchemistsToolkit::messageClass() const {
	return staticMessageClass();
}

bool AlchemistsToolkit::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for these names when these
// registrations exist (tools/gen_class_registry.py). kitEnergy is a
// non-static member class in Java, so Java's registry skips it; it is
// registered here like every other concrete Bundlable in this batch.
namespace {

const bool kRegisteredToolkit = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit", AlchemistsToolkit);
const bool kRegisteredKitEnergy = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.AlchemistsToolkit$kitEnergy", AlchemistsToolkit::kitEnergy);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
