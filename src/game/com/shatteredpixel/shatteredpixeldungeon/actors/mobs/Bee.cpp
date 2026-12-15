// SPD-MCU -- port of ...actors.mobs.Bee. See Bee.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Bee.h"

#include <cstddef>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AllyBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Amok.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee";

// The buffs Bee names. The two ported ones are referenced only as strings, so
// the linker anchors below keep their translation units (and registrations)
// in a static archive.
const char* const kAmok =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Amok";
const char* const kAllyBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.AllyBuff";
const char* const kAggression =
	"com.shatteredpixel.shatteredpixeldungeon.items.stones."
	"StoneOfAggression.Aggression";

// Java: private static final String LEVEL = "level"; POTPOS = "potpos";
// POTHOLDER = "potholder"; ALIGMNENT = "alignment"; (:60-63). The constant is
// misspelled in Java; the VALUE it writes is the plain "alignment".
const char* const LEVEL = "level";
const char* const POTPOS = "potpos";
const char* const POTHOLDER = "potholder";
const char* const ALIGMNENT = "alignment";

// Java's Alignment enum declaration order: getEnum falls back to the first
// constant and putEnum writes names[index].
const char* const kAlignmentNames[] = {"ENEMY", "NEUTRAL", "ALLY"};

// Linker anchors (see the static-archive rule). Never called: the volatile
// pointer keeps the lambda (and so the referenced class's TU) alive.
spd::Ref<buffs::Amok> (*volatile const kLinkAmok)() = []() {
	return spd::makeRef<buffs::Amok>();
};

// AllyBuff's constructor is protected (Java's `abstract class` contract), so
// a local concrete subclass supplies the reference.
class BeeAllyBuffLink : public buffs::AllyBuff {
public:
	BeeAllyBuffLink() = default;
};
spd::Ref<buffs::AllyBuff> (*volatile const kLinkAllyBuff)() = []() {
	return spd::Ref<buffs::AllyBuff>(spd::makeRef<BeeAllyBuffLink>());
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here: tools/gen_class_registry.py recognises registrations
// by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Bee", Bee);

// Dungeon.level for direct dereferences: Java NPEs on null, the port refuses
// loudly instead of touching a null Ref.
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java's fieldOfView[cell] read. A null array is Java's NPE, an out-of-range
// cell its ArrayIndexOutOfBoundsException. Not named fovAt: Mob's private
// fovAt(int) would hide it (Mob.h is frozen).
bool fieldOfViewAt(const Char& ch, int32_t cell, const char* where) {
	if (ch.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: fieldOfView is null (Java dereferences it)", where);
	}
	if (cell < 0 ||
	    static_cast<std::size_t>(cell) >= ch.fieldOfView.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: fieldOfView[%d] outside the %d-cell array", where, cell,
			static_cast<int>(ch.fieldOfView.size()));
	}
	return ch.fieldOfView[static_cast<std::size_t>(cell)] != 0;
}

// Java: Actor.chars().contains(ch) -- object identity over the scheduler's
// Char set (Mob.cpp's helper, file-local there).
bool charsContains(Char* ch) {
	if (ch == nullptr) return false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == ch) return true;
	}
	return false;
}

// Resolve an actor id to a Char exactly like Java's `(Char)Actor.findById(id)`:
// a missing actor is null, a non-Char actor is a ClassCastException.
Char* charById(int32_t id) {
	const spd::Ref<Actor> a = Actor::findById(id);
	if (a == nullptr) return nullptr;
	Char* const c = a->asChar();
	if (c == nullptr) {
		spd::throwJavaException(
			"ClassCastException",
			"actor id %d is not a Char (Java's (Char) cast would throw)", id);
	}
	return c;
}

// Java's `Actor.findById(id) == enemy` -- reference identity, not position.
bool findByIdIs(int32_t id, Char* enemy) {
	const spd::Ref<Actor> a = Actor::findById(id);
	return a != nullptr && enemy != nullptr &&
	       a.get() == static_cast<Actor*>(enemy);
}

// Messages.get(this, ...) chain: Object -> Actor -> Char -> Mob -> Bee.
const messages::MessageClass* beeMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kBeeClass{kName, &kMobClass};
	return &kBeeClass;
}

}  // namespace

// Java's instance initializer (:39-51).
Bee::Bee() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.BeeSprite";

	viewDistance = 4;

	EXP = 0;

	flying = true;
	state = WANDERING;

	// only applicable when the bee is charmed with elixir of honeyed healing
	intelligentAlly = true;
}

const char* Bee::javaClassName() const {
	return kName;
}

// Java: @Override public void die(Object cause) (:84-87)
void Bee::die() {
	flying = false;
	Mob::die();
}

// Java: public void spawn(int level) (:89-94)
void Bee::spawn(int32_t level) {
	this->level = level;

	HT = (2 + level) * 4;
	defenseSkill_ = 9 + level;
}

// Java: public void setPotInfo(int potPos, Char potHolder) (:96-102)
void Bee::setPotInfo(int32_t potPos, Char* potHolder) {
	this->potPos_ = potPos;
	if (potHolder == nullptr) {
		this->potHolder = -1;
	} else {
		this->potHolder = potHolder->id();
	}
}

// Java: public int potPos() (:104-106)
int32_t Bee::potPos() const {
	return potPos_;
}

// Java: public int potHolderID() (:108-110)
int32_t Bee::potHolderID() const {
	return potHolder;
}

// Java: @Override public int attackSkill(Char target) (:112-115)
int32_t Bee::attackSkill(Char* target) {
	(void)target;
	return defenseSkill_;
}

// Java: @Override public int damageRoll() (:117-120)
int32_t Bee::damageRoll() {
	return Random::NormalIntRange(HT / 10, HT / 4);
}

// Java: @Override public int attackProc(Char enemy, int damage) (:122-129)
int32_t Bee::attackProc(Char* enemy, int32_t damage) {
	damage = Mob::attackProc(enemy, damage);
	// Java: if (enemy instanceof Mob) ((Mob)enemy).aggro(this);
	// -fno-rtti seam (Amok.cpp): Hero and Mob are the only direct Char
	// subclasses, so a non-Hero Char is a Mob. Test doubles must be Mobs on
	// this path.
	if (enemy != nullptr && enemy->asHero() == nullptr) {
		static_cast<Mob*>(enemy)->aggro(this);
	}
	return damage;
}

// Java: @Override public boolean add(Buff buff) (:131-142)
bool Bee::add(const spd::Ref<buffs::Buff>& buff) {
	(void)kLinkAllyBuff;
	if (Mob::add(buff)) {
		// TODO maybe handle honeyed bees with their own ally buff?
		if (buff->isInstanceOf(kAllyBuff)) {
			intelligentAlly = false;
			setPotInfo(-1, nullptr);
		}
		return true;
	}
	return false;
}

// Java: @Override protected Char chooseEnemy() (:144-210)
Char* Bee::chooseEnemy() {
	(void)kLinkAmok;
	// if the pot is no longer present, default to regular AI behaviour
	if (alignment == Alignment::ALLY || (potHolder == -1 && potPos_ == -1)) {
		return Mob::chooseEnemy();

		// if something is holding the pot, target that
	} else if (Actor::findById(potHolder) != nullptr) {
		return charById(potHolder);

		// if the pot is on the ground
	} else {
		levels::Level& level = levelOrThrow("Bee::chooseEnemy()");

		// copypasta from regular mob logic for aggression with added limit
		// for pot distance
		if ((alignment == Alignment::ENEMY || buff(kAmok) != nullptr) &&
		    state != PASSIVE && state != SLEEPING) {
			if (enemy != nullptr && enemy->buff(kAggression) != nullptr &&
			    level.distance(enemy->pos, potPos_) <= 3) {
				state = HUNTING;
				return enemy;
			}
			for (const spd::Ref<Actor>& a : Actor::chars()) {
				Char* const ch = a->asChar();
				SPD_ASSERT(ch != nullptr,
				           "Bee::chooseEnemy: chars() held a non-Char");
				if (ch != this &&
				    fieldOfViewAt(*this, ch->pos, "Bee::chooseEnemy()") &&
				    level.distance(ch->pos, potPos_) <= 3 &&
				    ch->buff(kAggression) != nullptr) {
					state = HUNTING;
					return ch;
				}
			}
		}

		// try to find a new enemy in these circumstances
		if (enemy == nullptr || !enemy->isAlive() ||
		    !charsContains(enemy) || state == WANDERING ||
		    level.distance(enemy->pos, potPos_) > 3 ||
		    (alignment == Alignment::ALLY &&
		     enemy->alignment == Alignment::ALLY) ||
		    (buff(kAmok) == nullptr &&
		     enemy->isInvulnerable(javaClassName()))) {
			// target closest potential enemy near the pot
			Char* closest = nullptr;
			for (const spd::Ref<Mob>& mob : level.mobs) {
				if (mob.get() != this &&
				    level.distance(mob->pos, potPos_) <= 3 &&
				    mob->alignment != Alignment::NEUTRAL &&
				    !mob->isInvulnerable(javaClassName()) &&
				    !(alignment == Alignment::ALLY &&
				      mob->alignment == Alignment::ALLY)) {
					if (closest == nullptr ||
					    level.distance(closest->pos, pos) >
					        level.distance(mob->pos, pos)) {
						closest = mob.get();
					}
				}
			}

			if (closest != nullptr) {
				return closest;
			}
			if (alignment != Alignment::ALLY) {
				Char* const hero = Dungeon::heroChar();
				if (hero == nullptr) {
					spd::throwJavaException(
						"NullPointerException",
						"Bee::chooseEnemy(): Dungeon.hero is null "
						"(Bee.java:197 reads hero.pos)");
				}
				if (level.distance(hero->pos, potPos_) <= 3) {
					return hero;
				}
			}
			return nullptr;

		} else {
			return enemy;
		}
	}
}

// Java: @Override protected boolean getCloser(int target) (:212-226)
bool Bee::getCloser(int target) {
	levels::Level& level = levelOrThrow("Bee::getCloser()");

	if (alignment == Alignment::ALLY && enemy == nullptr &&
	    buffs(kAllyBuff).isEmpty()) {
		Char* const hero = Dungeon::heroChar();
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"Bee::getCloser(): Dungeon.hero is null "
				"(Bee.java:215 reads hero.pos)");
		}
		target = hero->pos;
	} else if (enemy != nullptr && findByIdIs(potHolder, enemy)) {
		target = enemy->pos;
	} else if (potPos_ != -1 &&
	           (state == WANDERING || level.distance(target, potPos_) > 3)) {
		if (!level.insideMap(potPos_)) {
			potPos_ = -1;
		} else {
			this->target = target = potPos_;
		}
	}
	return Mob::getCloser(target);
}

// Java: @Override public String description() (:228-235)
spd::String Bee::description() {
	if (alignment == Alignment::ALLY && buffs(kAllyBuff).isEmpty()) {
		return messages::Messages::get(beeMessageClass(), "desc_honey");
	}
	return Mob::description();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:65-72)
void Bee::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(LEVEL, level);
	bundle.putInt(POTPOS, potPos_);
	bundle.putInt(POTHOLDER, potHolder);
	bundle.putEnum(ALIGMNENT, kAlignmentNames,
	               static_cast<int>(alignment));
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:74-81)
void Bee::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	// Java's order: spawn() first (it overwrites HT/defenseSkill), then the
	// pot fields, then the optional alignment key.
	spawn(bundle.getInt(LEVEL));
	potPos_ = bundle.getInt(POTPOS);
	potHolder = bundle.getInt(POTHOLDER);
	if (bundle.contains(ALIGMNENT)) {
		alignment = static_cast<Alignment>(bundle.getEnum(
			ALIGMNENT, kAlignmentNames,
			static_cast<int>(sizeof(kAlignmentNames) /
			                 sizeof(kAlignmentNames[0]))));
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
