// SPD-MCU -- port of ...actors.mobs.GoldenMimic. See GoldenMimic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GoldenMimic.h"

#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/EquipableItem.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/Weapon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";

// The -fno-rtti stand-ins for Java's instanceof checks (GoldenMimic.java:
// 94-103). Each is the exact dotted Java name.
const char* const kEquipableItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.EquipableItem";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kWeaponName =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.Weapon";
const char* const kArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.Armor";
const char* const kArtifactName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";

// Dungeon.level for a direct dereference: Java NPEs, the port refuses loudly.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java's heroFOV[pos] index: Java AIOOBEs outside the array, the port refuses.
bool heroFovAt(levels::Level& level, int pos, const char* where) {
	if (pos < 0 || static_cast<std::size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d] is outside the %d-cell level", where, pos,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<std::size_t>(pos)] != 0;
}

// Java: Actor.chars().contains(this) (same helper as Mimic.cpp).
bool charsContainChar(Char* ch) {
	if (ch == nullptr) return false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == ch) return true;
	}
	return false;
}

// Java: MimicTooth.stealthyMimics() (GoldenMimic.java:62).
bool stealthyMimics(const char* where) {
	(void)where;
	return items::trinkets::MimicTooth::stealthyMimics();
}

// Messages.get(this, ...) walks getClass()'s superclass chain. No RTTI:
// spell the chain out (the same pattern as Mimic.cpp).
const messages::MessageClass* goldenMimicMessageClass() {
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
	static const messages::MessageClass kGoldenMimicClass{kName, &kMimicClass};
	return &kGoldenMimicClass;
}

// Java chain: Heap -> java.lang.Object (Heap.cpp's Heap::messageClass).
const messages::MessageClass* heapMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kHeapClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Heap",
		&kObjectClass};
	return &kHeapClass;
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic",
	GoldenMimic);

}  // namespace

// Java's instance initializer (:46-48).
GoldenMimic::GoldenMimic() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"MimicSprite$Golden";
}

const char* GoldenMimic::javaClassName() const {
	return kName;
}

// Java: @Override public String name() (:50-57)
spd::String GoldenMimic::name() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(heapMessageClass(), "locked_chest");
	}
	return Mimic::name();
}

// Java: @Override public String description() (:59-70)
spd::String GoldenMimic::description() {
	if (alignment == Alignment::NEUTRAL) {
		const spd::String chestDesc =
			messages::Messages::get(heapMessageClass(), "locked_chest_desc");
		if (stealthyMimics("GoldenMimic::description()")) {
			return chestDesc;
		}
		return chestDesc + "\n\n" +
		       messages::Messages::get(goldenMimicMessageClass(),
		                               "hidden_hint");
	}
	return Mimic::description();
}

// Java: public void stopHiding() (:72-82). The Java override replaces
// Mimic's body (same state change, "reveal" message, STAR burst and a
// pitched-down MIMIC sound).
void GoldenMimic::stopHiding() {
	state = HUNTING;

	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->idle();
	}

	if (charsContainChar(this)) {
		levels::Level& mapLevel = levelOrThrow("GoldenMimic::stopHiding()");
		if (heroFovAt(mapLevel, pos, "GoldenMimic::stopHiding()")) {
			Char* const hero = Dungeon::heroChar();
			enemy = hero;
			if (hero == nullptr) {
				// Java: target = Dungeon.hero.pos, an NPE.
				spd::throwJavaException(
					"NullPointerException",
					"GoldenMimic::stopHiding(): Dungeon.hero is null "
					"(GoldenMimic.java:77)");
			}
			target = hero->pos;
			// Java: GLog.w(Messages.get(this, "reveal"));
			utils::GLog::w(
				messages::Messages::get(messageClass(), "reveal"));
			// Java: CellEmitter.get(pos).burst(Speck.factory(Speck.STAR), 10);
			if (watabou::noosa::particles::Emitter* const emitter =
				    effects::CellEmitter::get(pos)) {
				emitter->burst(
					effects::Speck::factory(effects::Speck::STAR), 10);
			}
			// Java: Sample.INSTANCE.play(Assets.Sounds.MIMIC, 1, 0.85f);
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::MIMIC, 1.0f, 0.85f);
		}
	}
}

// Java: @Override public void setLevel(int level) (:84-87)
void GoldenMimic::setLevel(int32_t lvl) {
	Mimic::setLevel(Math::round(static_cast<float>(lvl) * 1.33f));
}

// Java: @Override protected void generatePrize(boolean useDecks) (:89-108)
void GoldenMimic::generatePrize(bool useDecks) {
	Mimic::generatePrize(useDecks);

	if (!items_.has_value()) {
		// Java's for-each over a null list NPEs; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"GoldenMimic::generatePrize(): items is null "
			"(GoldenMimic.java:93)");
	}

	// all existing prize items are guaranteed uncursed, and have a 50%
	// chance to be +1 if they were +0
	for (const spd::Ref<items::Item>& item : *items_) {
		// Java: i instanceof X is false for a null element.
		if (item == nullptr) continue;
		if (item->isInstanceOf(kEquipableItemName) ||
		    item->isInstanceOf(kWandName)) {
			item->cursed = false;
			item->cursedKnown = true;
			// The blind casts are Java's own (Weapon)/(Armor) casts; the
			// isInstanceOf above is the -fno-rtti class check that makes
			// them safe.
			if (item->isInstanceOf(kWeaponName) &&
			    static_cast<items::weapon::Weapon*>(item.get())
			        ->hasCurseEnchant()) {
				static_cast<items::weapon::Weapon*>(item.get())
					->enchant(nullptr);
			}
			if (item->isInstanceOf(kArmorName) &&
			    static_cast<items::armor::Armor*>(item.get())
			        ->hasCurseGlyph()) {
				static_cast<items::armor::Armor*>(item.get())
					->inscribe(nullptr);
			}
			if (!item->isInstanceOf(kArtifactName) && item->level() == 0 &&
			    Random::Int(2) == 0) {
				item->upgrade();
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
