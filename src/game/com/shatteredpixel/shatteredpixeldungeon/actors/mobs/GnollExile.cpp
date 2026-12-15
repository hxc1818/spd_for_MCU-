// SPD-MCU -- port of ...actors.mobs.GnollExile. See GnollExile.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollExile.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::BArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile";

// Java: public static final String SEEN_NOTIF_CD = "seen_notif_cd"; (:183)
const char* const SEEN_NOTIF_CD = "seen_notif_cd";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollExile",
	GnollExile);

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

// Java indexes boolean[] unchecked; BoolArray is a std::vector, so reproduce
// Java's throw instead of reading out of bounds.
bool flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (a.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: %s is null (Java dereferences it)", what, what);
	}
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

bool heroFovAt(levels::Level& level, int32_t cell, const char* what) {
	return flagAt(level.heroFOV, cell, what);
}

// Messages.get(this, ...) walks getClass()'s superclass chain. No RTTI:
// spell the chain out once (Mimic.cpp's pattern).
const messages::MessageClass* gnollExileMessageClass() {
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
	static const messages::MessageClass kGnollClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Gnoll",
		&kMobClass};
	static const messages::MessageClass kGnollExileClass{kName, &kGnollClass};
	return &kGnollExileClass;
}

}  // namespace

// Java's instance initializer (:46-57).
GnollExile::GnollExile() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GnollExileSprite";

	PASSIVE = spd::makeRef<Passive>(*this);
	WANDERING = spd::makeRef<Wandering>(*this);
	state = PASSIVE;

	defenseSkill_ = 6;
	HP = HT = 24;

	lootChance_ = 0.0f;  // see rollToDropLoot
}

const char* GnollExile::javaClassName() const {
	return kName;
}

// Java: return Random.NormalIntRange( 1, 10 ); (:61)
int32_t GnollExile::damageRoll() {
	return Random::NormalIntRange(1, 10);
}

// Java: return 15; (:66)
int32_t GnollExile::attackSkill(Char* target) {
	(void)target;
	return 15;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 1); (:71)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right.
int32_t GnollExile::drRoll() {
	const int32_t base = Gnoll::drRoll();
	return base + Random::NormalIntRange(0, 1);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:74-96)
bool GnollExile::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollExile::canAttack(): enemy is null (Java NPEs at "
			"enemy.pos, GnollExile.java:76)");
	}

	levels::Level& level = levelOrThrow("GnollExile::canAttack()");
	if (level.adjacent(pos, enemy->pos)) {
		return true;
	}

	if (level.distance(pos, enemy->pos) <= 2) {
		// Java: boolean[] passable = BArray.not(Dungeon.level.solid, null);
		spd::game::com::watabou::utils::BoolArray passable =
			BArray::not_(level.solid);

		for (const spd::Ref<Actor>& actor : Actor::chars()) {
			Char* const ch = actor->asChar();
			if (ch == nullptr) continue;  // Java's chars only holds Chars
			// our own tile is always passable
			if (ch->pos < 0 ||
			    static_cast<std::size_t>(ch->pos) >= passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"GnollExile::canAttack(): char pos %d outside the "
					"%d-cell passable array (GnollExile.java:85)",
					ch->pos, static_cast<int>(passable.size()));
			}
			passable[static_cast<std::size_t>(ch->pos)] = ch == this ? 1 : 0;
		}

		PathFinder::buildDistanceMap(enemy->pos, passable, 2);

		if (pos < 0 ||
		    static_cast<std::size_t>(pos) >= PathFinder::distance.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"GnollExile::canAttack(): pos %d outside the distance map "
				"(GnollExile.java:90)", pos);
		}
		if (PathFinder::distance[static_cast<std::size_t>(pos)] <= 2) {
			return true;
		}
	}

	return Mob::canAttack(enemy);
}

// Java: @Override public void rollToDropLoot() (:98-118)
void GnollExile::rollToDropLoot() {
	Mob::rollToDropLoot();

	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollExile::rollToDropLoot(): Dungeon.hero is null (Java "
			"NPEs at Dungeon.hero.lvl, GnollExile.java:102)");
	}
	if (Dungeon::hero->lvl > maxLvl + 2) return;

	// drops 2 or 3 random items
	std::vector<spd::Ref<items::Item>> dropItems;
	dropItems.push_back(items::Generator::randomUsingDefaults());
	dropItems.push_back(items::Generator::randomUsingDefaults());
	if (Random::Int(2) == 0) {
		dropItems.push_back(items::Generator::randomUsingDefaults());
	}

	levels::Level& level = levelOrThrow("GnollExile::rollToDropLoot()");
	for (const spd::Ref<items::Item>& item : dropItems) {
		int32_t ofs;
		int32_t cell;
		do {
			ofs = PathFinder::NEIGHBOURS9[static_cast<std::size_t>(
				Random::Int(9))];
			cell = pos + ofs;
			if (cell < 0 ||
			    static_cast<std::size_t>(cell) >= level.solid.size() ||
			    static_cast<std::size_t>(cell) >= level.passable.size()) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"GnollExile::rollToDropLoot(): cell %d outside the "
					"%d-cell level (GnollExile.java:114)",
					cell, static_cast<int>(level.solid.size()));
			}
		} while (level.solid[static_cast<std::size_t>(cell)] != 0 &&
		         level.passable[static_cast<std::size_t>(cell)] == 0);

		const spd::Ref<items::Heap> heap = level.drop(item, cell);
		if (heap == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GnollExile::rollToDropLoot(): Level::drop returned null "
				"(GnollExile.java:115)");
		}
		if (heap->sprite != nullptr) {
			unportedMethod("GnollExile::rollToDropLoot()",
			               "Heap.sprite.drop (GnollExile.java:115)");
		}
	}
}

// Java: @Override public void beckon(int cell) (:120-130)
void GnollExile::beckon(int32_t cell) {
	if (state != PASSIVE) {
		Mob::beckon(cell);
	} else if (seenNotifyCooldown <= 0) {
		// still attracts if passive, but doesn't remove passive state; also
		// limited in how often they can be guided to the hero this way (shares
		// a variable)
		target = cell;
	}
}

// Java: @Override public String description() (:132-141)
spd::String GnollExile::description() {
	// Java: String desc = super.description();
	// Mob::description() is a loud refusal in the port; Java's Mob body is
	// exactly Messages.get(this, "desc") (Mob.java:1187-1189), so it is
	// inlined here on the ported Messages layer.
	spd::String desc =
		messages::Messages::get(gnollExileMessageClass(), "desc");
	if (state == PASSIVE) {
		desc = desc + "\n\n" +
		       messages::Messages::get(gnollExileMessageClass(),
		                               "desc_passive");
	} else {
		desc = desc + "\n\n" +
		       messages::Messages::get(gnollExileMessageClass(), "desc_aggro");
	}
	return desc;
}

// Java: private class Passive extends Mob.Wandering (:146-181)
bool GnollExile::Passive::act(bool enemyInFOV, bool justAlerted) {
	for (const spd::Ref<buffs::Buff>& b : exile_.buffs()) {
		if (b->type == buffs::Buff::buffType::NEGATIVE) {
			// swap to aggro if we've been debuffed
			exile_.state = exile_.WANDERING;
			return true;
		}
	}

	levels::Level& level = levelOrThrow("GnollExile::Passive::act()");
	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollExile::Passive::act(): Dungeon.hero is null (Java NPEs "
			"at Dungeon.hero.pos, GnollExile.java:159)");
	}
	if (flagAt(exile_.fieldOfView, hero->pos,
	           "GnollExile::Passive::act(): fieldOfView") &&
	    heroFovAt(level, exile_.pos, "GnollExile::Passive::act(): heroFOV")) {
		if (exile_.seenNotifyCooldown <= 0) {
			// SEAM: GLog.p(Messages.get(GnollExile.class, "seen_passive"));
			// -- unported notification text, no game-state effect.
		}
		exile_.seenNotifyCooldown = 30;
	} else {
		exile_.seenNotifyCooldown--;
	}

	if (enemyInFOV && justAlerted) {
		if (heroFovAt(level, exile_.pos,
		              "GnollExile::Passive::act(): heroFOV")) {
			// SEAM: GLog.w(Messages.get(GnollExile.class, "seen_aggro"));
		}
		return noticeEnemy();
	}

	return continueWandering();
}

// Java: private class Wandering extends Mob.Wandering (:198-204)
bool GnollExile::Wandering::noticeEnemy() {
	// SEAM: GLog.w(Messages.get(GnollExile.class, "seen_aggro"));
	return Mob::Wandering::noticeEnemy();
}

// Java: @Override public void storeInBundle(Bundle bundle) (:186-189)
void GnollExile::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(SEEN_NOTIF_CD, seenNotifyCooldown);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:192-195)
void GnollExile::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	seenNotifyCooldown = bundle.getInt(SEEN_NOTIF_CD);
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
