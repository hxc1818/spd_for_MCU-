// SPD-MCU -- port of ...actors.mobs.CrystalMimic. See CrystalMimic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalMimic.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Honeypot.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/rings/Ring.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/Wand.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";

const char* const kHasteName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

// The -fno-rtti stand-ins for Java's instanceof checks (CrystalMimic.java:
// 72-78), each the exact dotted Java name.
const char* const kArtifactName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts.Artifact";
const char* const kRingName =
	"com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring";
const char* const kWandName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.Wand";
const char* const kHoneypotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot";
const char* const kShatteredPotName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Honeypot$ShatteredPot";

// Haste is referenced only through its dotted name (Buff::affect resolves it
// through the registry), so this never-invoked thunk keeps Haste.o in
// static-archive links.
spd::Ref<buffs::Haste> (*volatile const kLinkHaste)() = []() {
	return spd::makeRef<buffs::Haste>();
};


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

// Java's passable[pos+i] index: Java AIOOBEs outside the array, the port
// refuses.
void requireCell(const levels::Level& level, int32_t cell, const char* where) {
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >=
	        static_cast<std::size_t>(level.length())) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: cell %d outside the %d-cell level", where, cell,
			level.length());
	}
}

// Java: Actor.chars().contains(this) (same helper as Mimic.cpp).
bool charsContainChar(Char* ch) {
	if (ch == nullptr) return false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == ch) return true;
	}
	return false;
}

// The Ref Java's `this` always is. Java's GC could never hand out a dangling
// reference, so an unmanaged instance is outside the port's ownership
// contract and refuses loudly (the Mob::selfRef() rule).
spd::Ref<Char> selfCharRef(Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"CrystalMimic::stopHiding(): this Mob has no shared owner; "
			"construct it with spd::makeRef or the class registry");
	}
	return ch.shared_from_this();
}

// Java: MimicTooth.stealthyMimics() (CrystalMimic.java:86).
bool stealthyMimics(const char* where) {
	(void)where;
	return items::trinkets::MimicTooth::stealthyMimics();
}

// Messages.get(this, ...) walks getClass()'s superclass chain. No RTTI:
// spell the chain out (the same pattern as Mimic.cpp).
const messages::MessageClass* crystalMimicMessageClass() {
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
	static const messages::MessageClass kCrystalMimicClass{
		kName, &kMimicClass};
	return &kCrystalMimicClass;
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic",
	CrystalMimic);

}  // namespace

// Java's instance initializer (:52-56).
CrystalMimic::CrystalMimic() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites."
		"MimicSprite$Crystal";

	// Java: FLEEING = new Fleeing(); -- the inner class reads the outer
	// instance, so it is constructed from *this.
	FLEEING = spd::makeRef<Fleeing>(*this);
}

const char* CrystalMimic::javaClassName() const {
	return kName;
}

// Java: @Override public String name() (:58-65)
spd::String CrystalMimic::name() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(heapMessageClass(), "crystal_chest");
	}
	return Mimic::name();
}

// Java: @Override public String description() (:67-93)
spd::String CrystalMimic::description() {
	if (alignment == Alignment::NEUTRAL) {
		// Java: String desc = null; for (Item i : items) ...
		if (!items_.has_value()) {
			// Java's for-each over a null list NPEs; refuse instead.
			spd::throwJavaException(
				"NullPointerException",
				"CrystalMimic::description(): items is null "
				"(CrystalMimic.java:71)");
		}
		spd::String desc;
		bool hasDesc = false;
		for (const spd::Ref<items::Item>& item : *items_) {
			// Java: i instanceof X is false for a null element.
			if (item == nullptr) continue;
			if (item->isInstanceOf(kArtifactName)) {
				desc = messages::Messages::get(
					heapMessageClass(), "crystal_chest_desc",
					messages::Messages::get(heapMessageClass(), "artifact"));
				hasDesc = true;
				break;
			} else if (item->isInstanceOf(kRingName)) {
				desc = messages::Messages::get(
					heapMessageClass(), "crystal_chest_desc",
					messages::Messages::get(heapMessageClass(), "ring"));
				hasDesc = true;
				break;
			} else if (item->isInstanceOf(kWandName)) {
				desc = messages::Messages::get(
					heapMessageClass(), "crystal_chest_desc",
					messages::Messages::get(heapMessageClass(), "wand"));
				hasDesc = true;
				break;
			}
		}
		if (!hasDesc) {
			desc = messages::Messages::get(heapMessageClass(),
			                               "locked_chest_desc");
		}
		if (!stealthyMimics("CrystalMimic::description()")) {
			desc = desc + "\n\n" +
			       messages::Messages::get(crystalMimicMessageClass(),
			                               "hidden_hint");
		}
		return desc;
	}
	return Mimic::description();
}

// Java: @Override public int damageRoll() (:95-106)
int32_t CrystalMimic::damageRoll() {
	if (alignment == Alignment::NEUTRAL) {
		alignment = Alignment::ENEMY;
		const int32_t dmg = Mimic::damageRoll();
		alignment = Alignment::NEUTRAL;
		return dmg;
	}
	return Mimic::damageRoll();
}

// Java: public void stopHiding() (:108-124)
void CrystalMimic::stopHiding() {
	(void)kLinkHaste;  // keep Haste.o in static-archive links

	state = FLEEING;

	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->idle();
	}

	// haste for 2 turns if attacking
	if (alignment == Alignment::NEUTRAL) {
		buffs::Buff::affect<buffs::Haste>(selfCharRef(*this), kHasteName,
		                                 2.0f);
	} else {
		buffs::Buff::affect<buffs::Haste>(selfCharRef(*this), kHasteName,
		                                 1.0f);
	}

	if (charsContainChar(this)) {
		levels::Level& mapLevel = levelOrThrow("CrystalMimic::stopHiding()");
		if (heroFovAt(mapLevel, pos, "CrystalMimic::stopHiding()")) {
			Char* const hero = Dungeon::heroChar();
			enemy = hero;
			if (hero == nullptr) {
				// Java: target = Dungeon.hero.pos, an NPE.
				spd::throwJavaException(
					"NullPointerException",
					"CrystalMimic::stopHiding(): Dungeon.hero is null "
					"(CrystalMimic.java:119)");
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
			// Java: Sample.INSTANCE.play(Assets.Sounds.MIMIC, 1, 1.25f);
			watabou::noosa::Sample::instance().play(
				Assets::Sounds::MIMIC, 1.0f, 1.25f);
		}
	}
}

// Java: @Override public int attackProc(Char enemy, int damage) (:126-146)
int32_t CrystalMimic::attackProc(Char* enemy, int32_t damage) {
	if (alignment == Alignment::NEUTRAL && enemy == Dungeon::hero.get()) {
		steal(Dungeon::hero.get());
	} else {
		levels::Level& mapLevel = levelOrThrow("CrystalMimic::attackProc()");
		std::vector<int32_t> candidates;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = pos + i;
			requireCell(mapLevel, cell, "CrystalMimic::attackProc()");
			if (mapLevel.passable[static_cast<std::size_t>(cell)] &&
			    Actor::findChar(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}

		if (!candidates.empty()) {
			// Java: ScrollOfTeleportation.appear(enemy,
			//         Random.element(candidates)); (:140)
			items::scrolls::ScrollOfTeleportation::appear(
				*enemy, *Random::element(candidates));
		}

		if (alignment == Alignment::ENEMY) state = FLEEING;
	}
	return Mimic::attackProc(enemy, damage);
}

// Java: protected void steal( Hero hero ) (:148-174)
void CrystalMimic::steal(hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalMimic::steal(): hero is null (CrystalMimic.java:153)");
	}
	int tries = 10;
	spd::Ref<items::Item> stolen;
	do {
		stolen = hero->belongings.randomUnequipped();
	} while (tries-- > 0 &&
	         (stolen == nullptr || stolen->unique || stolen->level() > 0));

	if (stolen != nullptr && !stolen->unique && stolen->level() < 1) {
		utils::GLog::w(messages::Messages::get(messageClass(), "ate",
		                                     stolen->name()));
		if (!stolen->stackable) {
			Dungeon::quickslot.convertToPlaceholder(stolen);
		}
		items::Item::updateQuickslot();

		if (!items_.has_value()) {
			// Java's items list is never null in the constructor, but a
			// restored/constructed edge could leave the optional empty.
			spd::throwJavaException(
				"NullPointerException",
				"CrystalMimic::steal(): items is null (CrystalMimic.java:165)");
		}
		if (stolen->isInstanceOf(kHoneypotName)) {
			items_->add(static_cast<items::Honeypot*>(stolen.get())
			                ->shatter(this, pos));
			stolen->detach(&hero->belongings.backpack);
		} else {
			items_->add(stolen->detach(&hero->belongings.backpack));
			if (stolen->isInstanceOf(kShatteredPotName)) {
				static_cast<items::Honeypot::ShatteredPot*>(stolen.get())
					->pickupPot(this);
			}
		}
	}
}

// Java: the Fleeing inner class spends through the outer instance (:201).
void CrystalMimic::spendForFleeing(float time) {
	spend(time);
}

// Java: @Override protected void generatePrize(boolean useDecks) (:176-183)
void CrystalMimic::generatePrize(bool useDecks) {
	(void)useDecks;
	// Crystal mimic already contains a prize item. Just guarantee it isn't
	// cursed. (No super.generatePrize call, exactly like Java.)
	if (!items_.has_value()) {
		// Java's for-each over a null list NPEs; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"CrystalMimic::generatePrize(): items is null "
			"(CrystalMimic.java:179)");
	}
	for (const spd::Ref<items::Item>& item : *items_) {
		// Java: i.cursed = false is an NPE for a null element.
		if (item == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalMimic::generatePrize(): items contains null "
				"(CrystalMimic.java:180)");
		}
		item->cursed = false;
		item->cursedKnown = true;
	}
}

// Java: private class Fleeing extends Mob.Fleeing (:185-204)
void CrystalMimic::Fleeing::escaped() {
	levels::Level& mapLevel = levelOrThrow("CrystalMimic::Fleeing::escaped()");
	// Java short-circuits: Dungeon.hero is only dereferenced when the mimic
	// is outside the hero's FOV.
	if (!heroFovAt(mapLevel, mob_.pos,
	               "CrystalMimic::Fleeing::escaped()")) {
		Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalMimic::Fleeing::escaped(): Dungeon.hero is null "
				"(CrystalMimic.java:188)");
		}
		if (mapLevel.distance(hero->pos, mob_.pos) >= 6) {
			// Java: GLog.n(...); destroy(); sprite.killAndErase();
			utils::GLog::n(messages::Messages::get(mob_.messageClass(),
			                                      "escaped"));
			mob_.destroy();
			if (static_cast<Char&>(mob_).sprite != nullptr) {
				static_cast<Char&>(mob_).sprite->killAndErase();
			}
		}
	}
	mob_.state = mob_.WANDERING;
}

void CrystalMimic::Fleeing::nowhereToRun() {
	Mob::Fleeing::nowhereToRun();
	if (mob_.state == mob_.HUNTING) {
		// crystal mimics are fast!
		mimic_.spendForFleeing(-Actor::TICK);
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
