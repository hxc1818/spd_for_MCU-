// SPD-MCU -- port of ...actors.mobs.CrystalGuardian. See CrystalGuardian.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalGuardian.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/PinCushion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalGuardianSprite.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian";

const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kCrystalSpire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire";
const char* const kPinCushion =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.PinCushion";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";

// Java: public static final String SPRITE = "sprite";
//       public static final String RECOVERING = "recovering"; (:267-268)
const char* const SPRITE = "sprite";
const char* const RECOVERING = "recovering";

// The sprite variants the constructor can select (CrystalGuardian.java:
// 186-196). Visual selectors only.
const char* const kSpriteBase =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalGuardianSprite";
const char* const kSpriteBlue =
	"com.shatteredpixel.shatteredpixeldungeon.sprites."
	"CrystalGuardianSprite$Blue";
const char* const kSpriteGreen =
	"com.shatteredpixel.shatteredpixeldungeon.sprites."
	"CrystalGuardianSprite$Green";
const char* const kSpriteRed =
	"com.shatteredpixel.shatteredpixeldungeon.sprites."
	"CrystalGuardianSprite$Red";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian",
	CrystalGuardian);

// Static-archive anchors: both classes gate isAlive()/act() only by name.
spd::Ref<buffs::Doom> (*volatile const kLinkDoom)() = []() {
	return spd::makeRef<buffs::Doom>();
};
spd::Ref<buffs::Cripple> (*volatile const kLinkCripple)() = []() {
	return spd::makeRef<buffs::Cripple>();
};

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

int32_t terrainAt(const levels::Level& level, int32_t cell, const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<std::size_t>(cell)];
}

// Java: bundle.put(SPRITE, spriteClass) writes Class.toString(), "class X".
void putClassObject(spd::Bundle& bundle, const char* key, const char* name) {
	if (name == nullptr) return;
	bundle.putString(key, std::string("class ") + name);
}

const char* knownGuardianSprite(const std::string& saved) {
	static const char* const kSprites[] = {kSpriteBase, kSpriteBlue,
	                                      kSpriteGreen, kSpriteRed};
	for (const char* const s : kSprites) {
		if (saved == s) return s;
	}
	return nullptr;
}

}  // namespace

// Java's instance initializer (:48-62) and the constructor's variant switch
// (:184-197).
CrystalGuardian::CrystalGuardian() {
	spriteClass = kSpriteBase;

	HP = HT = 100;
	defenseSkill_ = 14;

	EXP = 10;
	maxLvl = -2;

	SLEEPING = spd::makeRef<Sleeping>(*this);
	state = SLEEPING;

	properties_.add(Char::Property::INORGANIC);
	properties_.add(Char::Property::MINIBOSS);

	(void)kLinkDoom;
	(void)kLinkCripple;

	switch (Random::Int(3)) {
	case 0:
	default:
		spriteClass = kSpriteBlue;
		break;
	case 1:
		spriteClass = kSpriteGreen;
		break;
	case 2:
		spriteClass = kSpriteRed;
		break;
	}
}

const char* CrystalGuardian::javaClassName() const {
	return kName;
}

// Java: public boolean recovering() (:66-68)
bool CrystalGuardian::recovering() {
	return recovering_;
}

// Java: @Override protected boolean act() (:70-90)
bool CrystalGuardian::act() {
	if (recovering_) {
		if (const spd::Ref<buffs::Buff> pin = buff(kPinCushion)) {
			pin->detach();
		}
		// SEAM: processSwarmIntel(false); -- Mob::processSwarmIntel is
		// private in the frozen Mob.h, so a subclass cannot call it.
		throwItems();
		HP = std::min(HT, HP + 5);
		levels::Level& level = levelOrThrow("CrystalGuardian::act()");
		if (flagAt(level.heroFOV, pos,
		           "CrystalGuardian::act(): heroFOV")) {
			// SEAM: sprite.showStatusWithIcon(POSITIVE, "5", HEALING) -- VFX.
		}
		if (HP == HT) {
			recovering_ = false;
			// SEAM: ((CrystalGuardianSprite) sprite).endCrumple(); -- VFX.
		}
		spend(Actor::TICK);
		return true;
	}
	return Mob::act();
}

// Java: return Random.NormalIntRange( 10, 16 ); (:94)
int32_t CrystalGuardian::damageRoll() {
	return Random::NormalIntRange(10, 16);
}

// Java: return 20; (:99)
int32_t CrystalGuardian::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: @Override public int defenseSkill(Char enemy) (:102-106)
int32_t CrystalGuardian::defenseSkill(Char* enemy) {
	if (recovering_) return 0;
	return Mob::defenseSkill(enemy);
}

// Java: @Override public boolean surprisedBy(Char enemy, boolean attacking)
// (:108-112)
bool CrystalGuardian::surprisedBy(Char* enemy, bool attacking) {
	if (recovering_) return false;
	return Mob::surprisedBy(enemy, attacking);
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 10); (:116)
int32_t CrystalGuardian::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 10);
}

// Java: @Override public boolean reset() (:119-122) -- return true.
bool CrystalGuardian::reset() {
	return true;
}

// Java: @Override public boolean attack(Char enemy, float dmgMulti,
//         float dmgBonus, float accMulti) (:124-139)
// C++ SHADOW of the non-virtual Char::attack.
bool CrystalGuardian::attack(Char* enemy, float dmgMulti, float dmgBonus,
                             float accMulti) {
	// if enemy is hero, and they aren't currently fighting the spire, -100
	// points
	if (enemy != nullptr && enemy == Dungeon::heroChar()) {
		levels::Level& level = levelOrThrow("CrystalGuardian::attack()");
		bool spireNear = false;
		const spd::ArrayList<spd::Ref<Mob>> snapshot =
			level.mobs.toArray();
		for (const spd::Ref<Mob>& m : snapshot) {
			if (m != nullptr &&
			    std::strcmp(m->javaClassName(), kCrystalSpire) == 0 &&
			    m->HP != m->HT && level.distance(pos, m->pos) <= 8) {
				spireNear = true;
			}
		}
		if (!spireNear) {
			if (Statistics::questScores.size() < 3) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"CrystalGuardian::attack(): questScores length %d",
					static_cast<int>(Statistics::questScores.size()));
			}
			Statistics::questScores[2] -= 100;
		}
	}
	return Char::attack(enemy, dmgMulti, dmgBonus, accMulti);
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:141-151)
int32_t CrystalGuardian::defenseProc(Char* enemy, int32_t damage) {
	if (recovering_) {
		// this triggers before blocking, so the dmg is block-bypassing
		// Java: sprite.showStatusWithIcon(CharSprite.NEGATIVE,
		//         Integer.toString(damage), FloatingText.PHYS_DMG_NO_BLOCK);
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->showStatusWithIcon(
				sprites::CharSprite::NEGATIVE,
				spd::String(std::to_string(damage)),
				effects::FloatingText::PHYS_DMG_NO_BLOCK);
		}
		HP = std::max(1, HP - damage);
		damage = -1;
	}
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public boolean isAlive() (:153-172)
bool CrystalGuardian::isAlive() const {
	// Java's isAlive() is not const; the frozen Char.h declares it const, so
	// the mutating body runs through one documented const_cast (Brute's
	// precedent).
	CrystalGuardian* const self = const_cast<CrystalGuardian*>(this);
	if (self->HP <= 0) {
		self->HP = 1;

		for (const spd::Ref<buffs::Buff>& b : self->buffs()) {
			if (!(b->isInstanceOf(kDoom) || b->isInstanceOf(kCripple))) {
				b->detach();
			}
		}

		if (!self->recovering_) {
			self->recovering_ = true;
			// Java: Bestiary.setSeen(getClass());
			//       Bestiary.countEncounter(getClass());
			journal::Bestiary::setSeen(spd::findClass(javaClassName()));
			journal::Bestiary::countEncounter(spd::findClass(javaClassName()));
			if (static_cast<Char&>(*self).sprite != nullptr) {
				static_cast<sprites::CrystalGuardianSprite*>(
					static_cast<Char&>(*self).sprite)
					->crumple();
			}
		}
	}
	return Mob::isAlive();
}

// Java: @Override public boolean isInvulnerable(Class effect) (:174-182)
bool CrystalGuardian::isInvulnerable(const char* effect) {
	if (!recovering_) {
		return Mob::isInvulnerable(effect);
	}

	if (Mob::isInvulnerable(effect)) return true;

	// Java: Char.class.isAssignableFrom(effect)
	//           && !Hero.class.isAssignableFrom(effect)
	//           && !CrystalSpire.class.isAssignableFrom(effect)
	// -fno-rtti has no class hierarchy to walk a dotted name through.
	// Inside damage() the DamageSource still knows whether its source was a
	// Char, so that answer is exact; Char::attack's direct call passes the
	// attacker's own class name, so the name is a Char there too. Any other
	// direct caller is treated as a non-Char so buff damage keeps ticking.
	// (Hero and CrystalSpire have no subclasses in the Java tree.)
	const bool effectIsChar =
		currentSource_ != nullptr ? currentSource_->character != nullptr
		                          : true;
	if (effectIsChar && effect != nullptr &&
	    std::strcmp(effect, kHero) != 0 &&
	    std::strcmp(effect, kCrystalSpire) != 0) {
		return true;
	}
	return false;
}

// Port seam (not in Java): records the full DamageSource across the base call
// so isInvulnerable() can answer the Char-assignability question exactly.
void CrystalGuardian::damage(int32_t dmg, const Char::DamageSource& src) {
	const Char::DamageSource* const saved = currentSource_;
	currentSource_ = &src;
	Mob::damage(dmg, src);
	currentSource_ = saved;
}

// Java: @Override public float spawningWeight() (:199-202) -- return 0.
float CrystalGuardian::spawningWeight() {
	return 0.0f;
}

// Java: @Override public float speed() (:204-211)
float CrystalGuardian::speed() {
	levels::Level& level = levelOrThrow("CrystalGuardian::speed()");
	// crystal guardians take up to 4 turns when moving through an enclosed
	// space
	if (!flagAt(level.openSpace, pos, "CrystalGuardian::speed(): openSpace")) {
		return std::max(0.25f, Mob::speed() / 4.0f);
	}
	return Mob::speed();
}

// Java: @Override public void move(int step, boolean travelling) (:213-226)
void CrystalGuardian::move(int step, bool travelling) {
	Mob::move(step, travelling);

	levels::Level& level = levelOrThrow("CrystalGuardian::move()");
	if (terrainAt(level, pos, "CrystalGuardian::move()") ==
	    levels::Terrain::MINE_CRYSTAL) {
		levels::Level::set(pos, levels::Terrain::EMPTY);
		scenes::GameScene::updateMap(pos);
		if (flagAt(level.heroFOV, pos, "CrystalGuardian::move(): heroFOV")) {
			// SEAM: Splash.at(pos, 0xFFFFFF, 5); Sample SHATTER -- VFX/SFX.
		}
		// breaking a crystal costs an extra move, not affected by enclosed
		// spaces though
		spend(1.0f / Mob::speed());
	}
}

// Java: @Override public boolean[] modifyPassable(boolean[] passable)
// (:228-241)
spd::game::com::watabou::utils::BoolArray& CrystalGuardian::modifyPassable(
	spd::game::com::watabou::utils::BoolArray& passable) {
	// if we are hunting, we can stomp through crystals, but prefer not to
	if (state == HUNTING && target != -1) {
		levels::Level& level = levelOrThrow("CrystalGuardian::modifyPassable()");
		PathFinder::buildDistanceMap(target, passable);

		if (pos < 0 ||
		    static_cast<std::size_t>(pos) >= PathFinder::distance.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"CrystalGuardian::modifyPassable(): pos %d outside the "
				"distance map (CrystalGuardian.java:234)", pos);
		}
		if (PathFinder::distance[static_cast<std::size_t>(pos)] >
		    2 * level.distance(pos, target)) {
			for (int32_t i = 0; i < level.length(); i++) {
				const std::size_t cell = static_cast<std::size_t>(i);
				if (cell >= passable.size() || cell >= level.map.size()) {
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"CrystalGuardian::modifyPassable(): cell %d outside "
						"the arrays (CrystalGuardian.java:236)", i);
				}
				passable[cell] =
					(passable[cell] != 0 ||
					 level.map[cell] == levels::Terrain::MINE_CRYSTAL)
						? 1
						: 0;
			}
		}
	}
	return passable;
}

// Java: @Override public void beckon(int cell) (:243-250)
// C++ SHADOW of the non-virtual Mob::beckon.
void CrystalGuardian::beckon(int32_t cell) {
	if (state == SLEEPING) {
		// do nothing
	} else {
		Mob::beckon(cell);
	}
}

// Java: protected class Sleeping extends Mob.Sleeping (:252-265)
void CrystalGuardian::Sleeping::awaken(bool enemyInFOV) {
	if (enemyInFOV) {
		// do not wake up if we see an enemy we can't actually reach
		levels::Level& level = levelOrThrow("CrystalGuardian$Sleeping::awaken()");
		if (guardian_.enemy == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalGuardian$Sleeping::awaken(): enemy is null "
				"(CrystalGuardian.java:258)");
		}
		PathFinder::buildDistanceMap(guardian_.enemy->pos, level.passable);
		if (guardian_.pos < 0 ||
		    static_cast<std::size_t>(guardian_.pos) >=
		        PathFinder::distance.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"CrystalGuardian$Sleeping::awaken(): pos %d outside the "
				"distance map (CrystalGuardian.java:259)", guardian_.pos);
		}
		if (PathFinder::distance[static_cast<std::size_t>(guardian_.pos)] ==
		    std::numeric_limits<int32_t>::max()) {
			return;
		}
	}
	Mob::Sleeping::awaken(enemyInFOV);
}

// Java: @Override public void storeInBundle(Bundle bundle) (:270-275)
void CrystalGuardian::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	putClassObject(bundle, SPRITE, spriteClass);
	bundle.putBool(RECOVERING, recovering_);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:277-282)
void CrystalGuardian::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);

	std::string saved = bundle.getString(SPRITE);
	const std::string prefix = "class ";
	if (saved.compare(0, prefix.size(), prefix) == 0) {
		saved.erase(0, prefix.size());
	}
	if (const char* const known = knownGuardianSprite(saved)) {
		spriteClass = known;
	}
	// Unknown sprite names are ignored: the sprite package is unported.

	recovering_ = bundle.getBoolean(RECOVERING);
}

// Java: Char.throwItems() (Char.java:211-226), called directly from act()'s
// recovering branch. The representable state is "no heap on the cell" (Java
// does nothing) and it is passed through; a HEAP-typed heap refuses at the
// unported drop. Same seam as RotHeart::throwItems().
void CrystalGuardian::throwItems() {
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalGuardian::throwItems(): Dungeon.level is null (Java "
			"NPEs at Dungeon.level.heaps, Char.java:212)");
	}
	const spd::Ref<items::Heap>* const found =
		Dungeon::level->heaps.find(pos);
	if (found == nullptr || *found == nullptr) {
		return;  // Java: heap == null
	}
	if ((*found)->type != items::Heap::Type::HEAP) {
		return;  // Java: heap.type == Heap.Type.HEAP is false
	}
	unportedMethod(
		"CrystalGuardian::throwItems()",
		"Dungeon.level.drop and Heap.sprite.drop (Char.java:219-224); "
		"Tengu's BombItem/ShockerItem exclusions are unported too");
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
