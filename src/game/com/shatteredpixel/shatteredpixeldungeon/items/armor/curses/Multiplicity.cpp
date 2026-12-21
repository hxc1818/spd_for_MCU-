// SPD-MCU -- port of ...items.armor.curses.Multiplicity. See Multiplicity.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/Multiplicity.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/Ratmogrify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/MirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/curses/GlyphCurseSupport.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace armor {
namespace curses {

using Random = spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	"Multiplicity";
const char* const kMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";
const char* const kGoldenMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GoldenMimic";
const char* const kCrystalMimic =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalMimic";
const char* const kStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Statue";
const char* const kArmoredStatue =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.ArmoredStatue";
// Every Java class in the npcs package extends NPC (NPC itself is abstract;
// Sheep is its one ported concrete subclass).
const char* const kNpcsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.npcs.";
const char* const kThief =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";
const char* const kBandit =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bandit";
const char* const kTransmogRat =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities."
	"Ratmogrify$TransmogRat";
// Only names are compared against attached buffs here; no registry lookup,
// so these need no linker anchor.
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kKingDamager =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing$"
	"KingDamager";
const char* const kGhoulLifeLink =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Ghoul$"
	"GhoulLifeLink";

// Java dereferences Dungeon.level directly: a null level is its NPE.
levels::Level& levelOrThrow(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// The -fno-rtti form of `instanceof Mimic/Statue`: the class plus every ported
// subclass, the WandOfTransfusion/WandOfCorruption convention.
bool isMimicOrStatue(const char* name) {
	return std::strcmp(name, kMimic) == 0 ||
	       std::strcmp(name, kGoldenMimic) == 0 ||
	       std::strcmp(name, kCrystalMimic) == 0 ||
	       std::strcmp(name, kStatue) == 0 ||
	       std::strcmp(name, kArmoredStatue) == 0;
}

// The -fno-rtti form of `instanceof NPC`: every class in the npcs package
// extends NPC.
bool isNpc(const char* name) {
	return std::strncmp(name, kNpcsPrefix, std::strlen(kNpcsPrefix)) == 0;
}

}  // namespace

// Java: @Override public int proc(Armor armor, Char attacker, Char defender,
// int damage) (:53-113).
int Multiplicity::proc(Armor& armor, actors::Char& attacker,
                       actors::Char& defender, int damage) {
	(void)armor;

	// Java: float procChance = 1/20f * procChanceMultiplier(defender);
	const float procChance = (1.0f / 20.0f) *
	                         support::procChanceMultiplier(defender);
	if (Random::Float() < procChance) {
		levels::Level& level = levelOrThrow("Multiplicity::proc");

		std::vector<int32_t> spawnPoints;
		// Java: for (int i = 0; i < PathFinder.NEIGHBOURS8.length; i++)
		//           int p = defender.pos + PathFinder.NEIGHBOURS8[i];
		//           if (Actor.findChar(p) == null &&
		//               (Dungeon.level.passable[p] ||
		//                Dungeon.level.avoid[p])) spawnPoints.add(p);
		for (const int32_t offset :
		     spd::game::com::watabou::utils::PathFinder::NEIGHBOURS8) {
			const int32_t p = defender.pos + offset;
			if (p < 0 || p >= level.length()) {
				// Java indexed the level arrays and threw AIOOBE.
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"Multiplicity::proc: neighbour %d is outside the level",
					p);
			}
			if (actors::Actor::findChar(p) == nullptr &&
			    (level.passable[static_cast<size_t>(p)] ||
			     level.avoid[static_cast<size_t>(p)])) {
				spawnPoints.push_back(p);
			}
		}

		if (!spawnPoints.empty()) {
			spd::Ref<actors::mobs::Mob> m;

			// Java evaluates Random.Int(2) before the instanceof test, so the
			// draw happens even when the defender is not a hero.
			const bool mirrorRoll = Random::Int(2) == 0;
			actors::hero::Hero* const heroDefender = defender.asHero();
			if (mirrorRoll && heroDefender != nullptr) {
				// Java: m = new MirrorImage();
				//       ((MirrorImage)m).duplicate( (Hero)defender );
				const spd::Ref<actors::mobs::npcs::MirrorImage> mirror =
					spd::makeRef<actors::mobs::npcs::MirrorImage>();
				mirror->duplicate(*heroDefender);
				m = mirror;
			} else {
				actors::Char* toDuplicate = &attacker;

				// Java: if (toDuplicate instanceof Ratmogrify.TransmogRat)
				//           toDuplicate = ...getOriginal();
				// getOriginal() returns a strong Ref in the port; the holder
				// keeps the original alive exactly like Java's local.
				spd::Ref<actors::mobs::Mob> originalHolder;
				if (std::strcmp(toDuplicate->javaClassName(),
				                kTransmogRat) == 0) {
					originalHolder =
						static_cast<actors::hero::abilities::TransmogRat*>(
							toDuplicate)
							->getOriginal();
					toDuplicate = originalHolder.get();
				}

				// Java: if (!(toDuplicate instanceof Mob)
				//     || properties().contains(BOSS/MINIBOSS)
				//     || instanceof Mimic/Statue/NPC) m = level.createMob();
				//     else m = duplicate((Mob)toDuplicate);
				// Hero and Mob are the only direct Char subclasses and Hero
				// has none, so asHero() != null is exactly "not a Mob".
				if (toDuplicate->asHero() != nullptr ||
				    toDuplicate->properties().contains(
				        actors::Char::Property::BOSS) ||
				    toDuplicate->properties().contains(
				        actors::Char::Property::MINIBOSS) ||
				    isMimicOrStatue(toDuplicate->javaClassName()) ||
				    isNpc(toDuplicate->javaClassName())) {
					m = level.createMob();
				} else {
					m = duplicate(
						*static_cast<actors::mobs::Mob*>(toDuplicate));
				}
			}

			if (m != nullptr) {
				// Java: if (Char.hasProp(m, Char.Property.LARGE))
				//           for (int i : spawnPoints.toArray(...))
				//               if (!Dungeon.level.openSpace[i])
				//                   spawnPoints.remove((Integer) i);
				if (actors::Char::hasProp(m.get(),
				                          actors::Char::Property::LARGE)) {
					for (const int32_t i :
					     std::vector<int32_t>(spawnPoints)) {
						if (!level.openSpace[static_cast<size_t>(i)]) {
							spawnPoints.erase(
								std::remove(spawnPoints.begin(),
								            spawnPoints.end(), i),
								spawnPoints.end());
						}
					}
				}

				if (!spawnPoints.empty()) {
					// Java: m.pos = Random.element(spawnPoints);
					//       GameScene.add(m);
					//       ScrollOfTeleportation.appear(m, m.pos);
					m->pos = *Random::element(spawnPoints);
					// GameScene.add(m)'s real half is the scheduler insert;
					// the mob sprite is rendering.
					actors::Actor::add(m);
					items::scrolls::ScrollOfTeleportation::appear(*m,
					                                             m->pos);
				}
			}
		}
	}

	return damage;
}

// Java: public static Mob duplicate( Mob toDuplicate ) (:115-147).
spd::Ref<actors::mobs::Mob> Multiplicity::duplicate(
	actors::mobs::Mob& toDuplicate) {
	actors::mobs::Mob* target = &toDuplicate;
	// Java: if (toDuplicate instanceof Ratmogrify.TransmogRat)
	//           toDuplicate = ...getOriginal();
	spd::Ref<actors::mobs::Mob> originalHolder;
	if (std::strcmp(target->javaClassName(), kTransmogRat) == 0) {
		originalHolder =
			static_cast<actors::hero::abilities::TransmogRat*>(target)
				->getOriginal();
		target = originalHolder.get();
	}

	// Java: Actor.fixTime();
	actors::Actor::fixTime();

	// Java: Mob m = Reflection.newInstance(toDuplicate.getClass());
	spd::Bundlable* const raw = spd::newInstance(target->javaClassName());
	if (raw == nullptr) {
		// Java's Reflection.newInstance reports the failure and returns null;
		// the caller's `if (m != null)` then skips the spawn.
		spd::javaLog(
			"Multiplicity::duplicate: no C++ class for %s",
			target->javaClassName());
		return nullptr;
	}
	if (std::strcmp(raw->javaClassName(),
	                target->javaClassName()) != 0) {
		// Java's unchecked (Mob) cast on the reflection result: a registry
		// entry that constructs a different class is a ClassCastException.
		spd::throwJavaException(
			"ClassCastException",
			"Multiplicity::duplicate: registry entry %s constructed %s",
			target->javaClassName(), raw->javaClassName());
	}
	const spd::Ref<actors::mobs::Mob> m(
		static_cast<actors::mobs::Mob*>(raw));

	// Java: Bundle store = new Bundle();
	//       toDuplicate.storeInBundle(store);
	//       m.restoreFromBundle(store);
	spd::Bundle store;
	target->storeInBundle(store);
	m->restoreFromBundle(store);
	m->pos = 0;
	m->HP = m->HT;

	// don't duplicate stuck projectiles / pending damage / downed ghouls
	// Mob::remove(Ref<Buff>) hides Char::remove(const char*), so go through
	// the Char base to keep the name-based (instanceof) overload.
	actors::Char& clone = *m;
	clone.remove(kPinCushion);
	clone.remove(kKingDamager);
	clone.remove(kGhoulLifeLink);

	// Java: if (m instanceof Thief) ((Thief) m).item = null;
	// Thief's only subclass is Bandit -- the exact-name rule the other ports
	// use for instanceof without RTTI.
	const char* const cloneName = m->javaClassName();
	if (std::strcmp(cloneName, kThief) == 0 ||
	    std::strcmp(cloneName, kBandit) == 0) {
		static_cast<actors::mobs::Thief*>(m.get())->item = nullptr;
	}

	return m;
}

// Java: @Override public boolean curse() (:154-157).
bool Multiplicity::curse() {
	return true;
}

const char* Multiplicity::javaClassName() const {
	return kName;
}

const messages::MessageClass* Multiplicity::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, support::glyphMessageClass()};
	return &kChain;
}

const messages::MessageClass* Multiplicity::messageClass() const {
	return staticMessageClass();
}

bool Multiplicity::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Armor::Glyph::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.armor.curses."
	"Multiplicity",
	Multiplicity);

}  // namespace

}  // namespace curses
}  // namespace armor
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
