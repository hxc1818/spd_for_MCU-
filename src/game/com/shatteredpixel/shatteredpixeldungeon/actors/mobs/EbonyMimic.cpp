// SPD-MCU -- port of ...actors.mobs.EbonyMimic. See EbonyMimic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/EbonyMimic.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic";

// -fno-rtti: exact dotted names stand in for the class literals of
// generatePrize() (EbonyMimic.java:105-114).
const char* const kEquipableItem =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWand =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kWeapon =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmor =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kArtifact =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.EbonyMimic",
	EbonyMimic);

// Messages.get(this, ...) walks getClass()'s superclass chain. No RTTI:
// spell the chain out once (Mimic.cpp's pattern).
const messages::MessageClass* ebonyMimicMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
		&kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kMimicClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic",
		&kMobClass};
	static const messages::MessageClass kEbonyMimicClass{kName, &kMimicClass};
	return &kEbonyMimicClass;
}

}  // namespace

// Java's instance initializer (:46-48).
EbonyMimic::EbonyMimic() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.MimicSprite$Ebony";
}

const char* EbonyMimic::javaClassName() const {
	return kName;
}

// Java: @Override public String name() (:50-57)
spd::String EbonyMimic::name() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(ebonyMimicMessageClass(),
		                               "hidden_name");
	}
	return Mimic::name();
}

// Java: @Override public String description() (:59-66)
spd::String EbonyMimic::description() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(ebonyMimicMessageClass(),
		                               "hidden_desc");
	}
	return Mimic::description();
}

// Java: @Override public boolean stealthy() (:68-71) -- always true.
bool EbonyMimic::stealthy() {
	return true;
}

// Java: @Override public int damageRoll() (:88-95)
int32_t EbonyMimic::damageRoll() {
	if (alignment == Alignment::NEUTRAL) {
		// BIG damage on surprise; Math.round is Java's floor(x + 0.5)
		return spd::Math::round(static_cast<float>(Mimic::damageRoll()) * 2.0f);
	}
	return Mimic::damageRoll();
}

// Java: @Override protected void generatePrize( boolean useDecks ) (:97-119)
void EbonyMimic::generatePrize(bool useDecks) {
	Mimic::generatePrize(useDecks);

	if (!items_.has_value()) {
		// Java NPEs at items.add; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"EbonyMimic::generatePrize(): items is null "
			"(EbonyMimic.java:101)");
	}

	// add one extra random loot item, on top of the one granted by mimic tooth
	items_->add(items::Generator::randomUsingDefaults());

	// all existing prize items are guaranteed uncursed, and are always at
	// least +1
	for (const spd::Ref<items::Item>& i : *items_) {
		// Java: i instanceof X is false for a null element.
		if (i == nullptr) continue;
		if (i->isInstanceOf(kEquipableItem) || i->isInstanceOf(kWand)) {
			i->cursed = false;
			i->cursedKnown = true;
			if (i->isInstanceOf(kWeapon)) {
				items::weapon::Weapon& weapon =
					static_cast<items::weapon::Weapon&>(*i);
				if (weapon.hasCurseEnchant()) {
					weapon.enchant(nullptr);
				}
			}
			if (i->isInstanceOf(kArmor)) {
				items::armor::Armor& armor =
					static_cast<items::armor::Armor&>(*i);
				if (armor.hasCurseGlyph()) {
					armor.inscribe(nullptr);
				}
			}
			if (!i->isInstanceOf(kArtifact) && i->level() == 0) {
				i->upgrade();
			}
		}
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
