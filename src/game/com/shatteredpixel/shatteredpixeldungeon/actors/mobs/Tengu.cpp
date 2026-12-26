// SPD-MCU -- port of ...actors.mobs.Tengu. Tengu.h owns the scope, the seams
// and the representation notes; this file keeps Java's line references.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Tengu.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Electricity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Burning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Doom.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Dread.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/LockedFloor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Roots.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Terror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/BlobEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Lightning.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SmokeParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/SparkParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/TengusMask.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/bombs/Bomb.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/PrisonBossLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/plants/Plant.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/TenguSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/GameMath.h"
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
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// ---------------------------------------------------------------------------
// Dotted Java class names (the -fno-rtti class identity).
// ---------------------------------------------------------------------------

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu";
const char* const kBombAbility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility";
const char* const kBombItem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility$"
	"BombItem";
const char* const kFireAbility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility";
const char* const kFireBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility$"
	"FireBlob";
const char* const kShockerAbility =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$ShockerAbility";
const char* const kShockerBlob =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$ShockerAbility$"
	"ShockerBlob";
const char* const kShockerItem =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$ShockerAbility$"
	"ShockerItem";

// Dependencies named by dotted name only (never included where unported).
const char* const kPrisonBossLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.PrisonBossLevel";

// The classes the logic names (immunities, damage sources, buff queries).
const char* const kBomb =
	"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb";
const char* const kFire =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kElectricity =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Electricity";
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kDoom =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Doom";
const char* const kLockedFloor =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.LockedFloor";
const char* const kRoots =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Roots";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kDread =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Dread";
const char* const kTerror =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Terror";

// ---------------------------------------------------------------------------
// Save keys, Java's spelling verbatim (:356-359, :691-692, :829-830,
// :1024-1025).
// ---------------------------------------------------------------------------

const char* const LAST_ABILITY = "last_ability";
const char* const ABILITIES_USED = "abilities_used";
const char* const ARENA_JUMPS = "arena_jumps";
const char* const ABILITY_COOLDOWN = "ability_cooldown";
const char* const BOMB_POS = "bomb_pos";
const char* const TIMER = "timer";
const char* const DIRECTION = "direction";
const char* const CUR_CELLS = "cur_cells";
const char* const SHOCKER_POS = "shocker_pos";
const char* const SHOCKING_ORDINALS = "shocking_ordinals";

// ---------------------------------------------------------------------------
// Static-archive linkage anchors (GrippingTrap.cpp's kLinkCripple pattern):
// these classes are only named here by dotted string / template, so without
// a real reference their .cpp.obj (and its SPD_REGISTER_CLASS initialiser)
// would be dropped from a static link. The lambdas are never invoked; the
// volatile read at each use site is what keeps the optimiser from discarding
// them.
// ---------------------------------------------------------------------------

spd::Ref<buffs::Doom> (*volatile const kLinkDoom)() = []() {
	return spd::makeRef<buffs::Doom>();
};
spd::Ref<buffs::Roots> (*volatile const kLinkRoots)() = []() {
	return spd::makeRef<buffs::Roots>();
};
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<buffs::Dread> (*volatile const kLinkDread)() = []() {
	return spd::makeRef<buffs::Dread>();
};
spd::Ref<buffs::Terror> (*volatile const kLinkTerror)() = []() {
	return spd::makeRef<buffs::Terror>();
};
spd::Ref<buffs::LockedFloor> (*volatile const kLinkLockedFloor)() = []() {
	return spd::makeRef<buffs::LockedFloor>();
};
spd::Ref<buffs::Burning> (*volatile const kLinkBurning)() = []() {
	return spd::makeRef<buffs::Burning>();
};
spd::Ref<blobs::Electricity> (*volatile const kLinkElectricity)() = []() {
	return spd::makeRef<blobs::Electricity>();
};
// Fire has no out-of-line constructor (its implicit one only reaches
// Blob::Blob), so the burn() thunk is what actually keeps Fire.cpp linked.
void (*volatile const kLinkFire)() = []() {
	(void)&blobs::Fire::burn;
};
spd::Ref<items::bombs::Bomb> (*volatile const kLinkBomb)() = []() {
	return spd::makeRef<items::bombs::Bomb>();
};

// ---------------------------------------------------------------------------
// The PrisonBossLevel seam (see Tengu.h).
// ---------------------------------------------------------------------------

struct PrisonBossSeam {
	bool installed = false;
	Tengu::PrisonBossState state = Tengu::PrisonBossState::START;
};

PrisonBossSeam& prisonBossSeam() {
	static PrisonBossSeam seam;
	return seam;
}

// ---------------------------------------------------------------------------
// Shared helpers.
// ---------------------------------------------------------------------------

// Dungeon.level for direct dereferences. Java NPEs when it is null; the port
// refuses loudly instead of touching a null Ref (Mob.cpp's policy, but this
// helper is file-local: Mob::requireLevel is private and hidden here).
levels::Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java indexes boolean[] fields directly, which AIOOBEs on a stale value.
bool flagAt(const BoolArray& array, int32_t cell, const char* what) {
	if (cell < 0 || static_cast<size_t>(cell) >= array.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(array.size()));
	}
	return array[static_cast<size_t>(cell)] != 0;
}

bool solidAt(const levels::Level& level, int32_t cell, const char* where) {
	return flagAt(level.solid, cell, where);
}

bool flamableAt(const levels::Level& level, int32_t cell, const char* where) {
	return flagAt(level.flamable, cell, where);
}

int32_t circleAt(int32_t index, const char* where) {
	if (index < 0 ||
	    static_cast<size_t>(index) >= PathFinder::CIRCLE8.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: CIRCLE8[%d] outside %d",
			where, index, static_cast<int>(PathFinder::CIRCLE8.size()));
	}
	return PathFinder::CIRCLE8[static_cast<size_t>(index)];
}

// Java array access throws ArrayIndexOutOfBoundsException; guard it.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

int32_t javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
                const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
	return value;
}

// Buff::affect/append take a Ref<Char> because Char is Ref-owned. A null
// target is Java's null (the factory refuses with an NPE); a char without a
// shared owner cannot yield a Ref, so refuse first.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s has no shared owner, so Buff cannot take a Ref<Char>",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

// Java: Actor.chars().contains(this) -- identity, so compare the raw pointer.
bool actorCharsContains(const Char* ch) {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a.get() == ch) {
			return true;
		}
	}
	return false;
}

// Java: Dungeon.level.mobs.contains(this) -- HashSet identity.
bool levelMobsContains(const levels::Level& level, const Char* ch) {
	for (const spd::Ref<Mob>& m : level.mobs) {
		if (m.get() == ch) {
			return true;
		}
	}
	return false;
}

// Java: Dungeon.hero.buff(LockedFloor.class) with the cast Tengu relies on.
buffs::LockedFloor* asLockedFloor(const spd::Ref<buffs::Buff>& buff) {
	return static_cast<buffs::LockedFloor*>(buff.get());
}

// Java: Statistics.bossScores[1] -= 100 with Java's unchecked index.
void bossScorePenalty(const char* method) {
	if (Statistics::bossScores.size() <= 1) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: bossScores length %d",
			method, static_cast<int>(Statistics::bossScores.size()));
	}
	Statistics::bossScores[1] -= 100;
}

// Java: target.sprite.parent.add(new Lightning(from, to, null)). The parent
// group only exists in a live scene; headless has nothing to draw on.
void addLightning(Char& target, int32_t from, int32_t to) {
	if (target.sprite == nullptr || target.sprite->parent == nullptr) {
		return;
	}
	target.sprite->parent->add(spd::makeRef<effects::Lightning>(
		from, to, spd::Ref<watabou::utils::Callback>()));
}

// Java: Dungeon.hero for the direct dereferences in the ability code.
Char& heroForAbility(const char* method) {
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException", "%s: Dungeon.hero is null", method);
	}
	return *Dungeon::hero;
}

// The registry entry of a nested blob, with Java's NPE when the class is not
// registered (Reflection.newInstance(null) in Blob.seed).
const spd::Class* classOf(const char* javaName, const char* method) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"%s: \"%s\" is not registered (Blob.seed would NPE on a null "
			"class)",
			method, javaName);
	}
	return cls;
}

const spd::Class* fireBlobClass() {
	return classOf(kFireBlob, "Tengu.FireAbility");
}

// Messages class chain for Messages.get(Electricity.class, "ondeath")
// (Tengu.java:1076): Electricity -> Blob -> Actor -> java.lang.Object, the
// chain Electricity.cpp builds for its own lookup.
const messages::MessageClass* electricityMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBlobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
		&kActorClass};
	static const messages::MessageClass kElectricityClass{kElectricity,
	                                                       &kBlobClass};
	return &kElectricityClass;
}

const spd::Class* shockerBlobClass() {
	return classOf(kShockerBlob, "Tengu.ShockerAbility");
}

// Java: GameScene.add(blob) -- Actor.add plus a blob sprite. The sprite half is
// rendering-only and unported (DM300.cpp's addGas precedent).
void addGas(const spd::Ref<blobs::Blob>& gas) {
	Actor::add(gas);
}

// Java: fields are read and written through plain array indexing; these wrappers
// keep the bounds refusal.
int32_t circleCell(int32_t cell, int32_t direction, const char* where) {
	return cell + circleAt(direction, where);
}

// Java: ((PrisonBossLevel)Dungeon.level).state() -- a cast that throws when
// the level is not a PrisonBossLevel.
Tengu::PrisonBossState prisonBossState() {
	levels::Level& level = levelOrThrow("Tengu (PrisonBossLevel.state)");
	if (std::strcmp(level.javaClassName(), kPrisonBossLevel) == 0) {
		switch (static_cast<levels::PrisonBossLevel&>(level).state()) {
		case levels::PrisonBossLevel::State::START:
			return Tengu::PrisonBossState::START;
		case levels::PrisonBossLevel::State::FIGHT_START:
			return Tengu::PrisonBossState::FIGHT_START;
		case levels::PrisonBossLevel::State::FIGHT_PAUSE:
			return Tengu::PrisonBossState::FIGHT_PAUSE;
		case levels::PrisonBossLevel::State::FIGHT_ARENA:
			return Tengu::PrisonBossState::FIGHT_ARENA;
		case levels::PrisonBossLevel::State::WON:
			return Tengu::PrisonBossState::WON;
		}
	}
	if (prisonBossSeam().installed) {
		return prisonBossSeam().state;
	}
	spd::throwJavaException(
		"ClassCastException",
		"Tengu: Dungeon.level (\"%s\") is not a PrisonBossLevel; install the "
		"port seam with Tengu::setPrisonBossStateForTest (Tengu.java:137)",
		level.javaClassName());
}

void advancePrisonBossLevel(Tengu& tengu) {
	tengu.progressCalls++;
	if (Dungeon::level != nullptr &&
	    std::strcmp(Dungeon::level->javaClassName(), kPrisonBossLevel) == 0) {
		static_cast<levels::PrisonBossLevel&>(*Dungeon::level).progress();
	}
}

// ---------------------------------------------------------------------------
// The two delayed actors Java creates inline in damage() (:163-175, :189-201).
// They are anonymous classes and are never saved.
// ---------------------------------------------------------------------------

class TenguProgressActor : public Actor,
                           public std::enable_shared_from_this<TenguProgressActor> {
public:
	explicit TenguProgressActor(const spd::Ref<Tengu>& tengu) : tengu_(tengu) {
		// Java's instance initializer: { actPriority = VFX_PRIO; }
		actPriority_ = VFX_PRIO;
	}
	~TenguProgressActor() override = default;

	// Java's first anonymous class in Tengu.java.
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$1";
	}

	bool act() override {
		Actor::remove(shared_from_this());
		advancePrisonBossLevel(*tengu_);
		return true;
	}

private:
	spd::Ref<Tengu> tengu_;
};

class TenguJumpActor : public Actor,
                       public std::enable_shared_from_this<TenguJumpActor> {
public:
	explicit TenguJumpActor(const spd::Ref<Tengu>& tengu) : tengu_(tengu) {
		actPriority_ = VFX_PRIO;
	}
	~TenguJumpActor() override = default;

	// Java's second anonymous class in Tengu.java.
	const char* javaClassName() const override {
		return "com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$2";
	}

	bool act() override {
		Actor::remove(shared_from_this());
		tengu_->jump();
		return true;
	}

private:
	spd::Ref<Tengu> tengu_;
};

// Tengu's own message chain is Object -> Actor -> Char -> Mob -> Tengu; Mob has
// no messageClass seam, so only the nested classes that DO have one build
// chains. Blob tileDesc builds its chain locally, like ToxicGas.cpp.

}  // namespace

Char* Tengu::throwingChar = nullptr;

// ---------------------------------------------------------------------------
// Construction and identity.
// ---------------------------------------------------------------------------

// Java's first instance initializer (:87-99) then the second (:349-354),
// in Java's textual order.
Tengu::Tengu() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.TenguSprite";

	HP = HT =
		Dungeon::isChallenged(Challenges::STRONGER_BOSSES) ? 250 : 200;
	EXP = 20;
	defenseSkill_ = 15;

	// Java: HUNTING = new Hunting(); -- the per-instance inner class.
	HUNTING = spd::makeRef<Hunting>(*this);

	properties_.add(Char::Property::BOSS);

	viewDistance = 12;

	// The second initializer block (:349-354).
	immunities.add(spd::String(kRoots));
	immunities.add(spd::String(kBlindness));
	immunities.add(spd::String(kDread));
	immunities.add(spd::String(kTerror));

	// Linker anchors: these classes are named only as strings above.
	(void)kLinkRoots;
	(void)kLinkBlindness;
	(void)kLinkDread;
	(void)kLinkTerror;
}

const char* Tengu::javaClassName() const {
	return kName;
}

// ---------------------------------------------------------------------------
// Stats (:101-118).
// ---------------------------------------------------------------------------

// Java: return Random.NormalIntRange( 6, 12 ); (:103)
int32_t Tengu::damageRoll() {
	return Random::NormalIntRange(6, 12);
}

// Java: if (Dungeon.level.adjacent(pos, target.pos)) return 10; else return 20;
// (:107-112)
int32_t Tengu::attackSkill(Char* target) {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::attackSkill(): target is null (Tengu.java:108)");
	}
	if (levelOrThrow("Tengu::attackSkill()").adjacent(pos, target->pos)) {
		return 10;
	}
	return 20;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 5); (:117)
// The two calls are sequenced explicitly: both draw from Random and C++ does
// not order the operands of `+`, while Java evaluates left to right.
int32_t Tengu::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 5);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:236-238)
bool Tengu::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::canAttack(): enemy is null (Tengu.java:237)");
	}
	const mechanics::Ballistica trajectory(
		pos, enemy->pos, mechanics::Ballistica::PROJECTILE);
	if (!trajectory.collisionPos.has_value()) {
		// Java: `collisionPos == enemy.pos` unboxes the null Integer -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::canAttack(): Ballistica.collisionPos is null "
			"(Tengu.java:237)");
	}
	return *trajectory.collisionPos == enemy->pos;
}

// ---------------------------------------------------------------------------
// Buff immunity while off the level (:123-129).
// ---------------------------------------------------------------------------

// Java: if (Actor.chars().contains(this) || buff instanceof Doom || loading)
//           return super.add(buff);
//       return false;
bool Tengu::add(const spd::Ref<buffs::Buff>& buff) {
	// Linker anchor, not a call: see kLinkDoom.
	(void)kLinkDoom;

	const bool isDoom = buff != nullptr && buff->isInstanceOf(kDoom);
	if (actorCharsContains(this) || isDoom || loading) {
		return Mob::add(buff);
	}
	return false;
}

// ---------------------------------------------------------------------------
// Damage, death and the phase transitions (:131-233).
// ---------------------------------------------------------------------------

// Java: @Override public void damage(int dmg, Object src) (:131-204)
void Tengu::damage(int32_t dmg, const Char::DamageSource& src) {
	levels::Level& level = levelOrThrow("Tengu::damage()");

	// Java: if (!Dungeon.level.mobs.contains(this)) return;
	if (!levelMobsContains(level, this)) {
		return;
	}

	const PrisonBossState bossState = prisonBossState();

	const int32_t hpBracket = HT / 8;
	if (hpBracket == 0) {
		// Java: HP / hpBracket throws ArithmeticException for HT < 8.
		spd::throwJavaException(
			"ArithmeticException",
			"Tengu::damage(): HT/8 is 0 (HT %d)", HT);
	}

	const int32_t curbracket = HP / hpBracket;

	const int32_t beforeHitHP = HP;
	Mob::damage(dmg, src);

	// cannot be hit through multiple brackets at a time
	if (HP <= (curbracket - 1) * hpBracket) {
		HP = (curbracket - 1) * hpBracket + 1;
	}

	const int32_t newBracket = HP / hpBracket;
	dmg = beforeHitHP - HP;

	// Java: LockedFloor lock = Dungeon.hero.buff(LockedFloor.class);
	// A hero-owned buff query: with no hero Java has nothing to query (the
	// Mob.h policy -- a query that only gates a hero-owned effect takes
	// Java's "hero has nothing" value).
	Char* const hero = Dungeon::heroChar();
	if (hero != nullptr) {
		if (const spd::Ref<buffs::Buff> lock = hero->buff(kLockedFloor)) {
			if (!isImmune(src) && !isInvulnerable(src.className)) {
				if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
					asLockedFloor(lock)->addTime(
						static_cast<float>(2 * dmg) / 3.0f);
				} else {
					asLockedFloor(lock)->addTime(static_cast<float>(dmg));
				}
			}
			// Linker anchor, not a call: see kLinkLockedFloor.
			(void)kLinkLockedFloor;
		}
	}

	// phase 2 of the fight is over
	if (HP == 0 && bossState == PrisonBossState::FIGHT_ARENA) {
		// Java: let the full attack action complete first, then
		// ((PrisonBossLevel)Dungeon.level).progress(). PrisonBossLevel is
		// unported; the delayed actor records the request.
		Actor::add(spd::makeRef<TenguProgressActor>(selfRef()));
		return;
	}

	// phase 1 of the fight is over
	if (bossState == PrisonBossState::FIGHT_START && HP <= HT / 2) {
		HP = HT / 2;
		// Java: yell(Messages.get(this, "interesting")); -- GLog is UI.
		// Java: ((PrisonBossLevel)Dungeon.level).progress();
		advancePrisonBossLevel(*this);
		ui::BossHealthBar::bleed(true);
	} else if (newBracket != curbracket) {
		// Java: let the full attack action complete first, then jump().
		Actor::add(spd::makeRef<TenguJumpActor>(selfRef()));
		return;
	}
}

// Java: @Override public boolean isAlive() (:207-209)
bool Tengu::isAlive() const {
	return Mob::isAlive() ||
	       levelMobsContains(levelOrThrow("Tengu::isAlive()"), this);
}

// Java: @Override public void die( Object cause ) (:212-233)
void Tengu::die() {
	// Java: if (Dungeon.hero.subClass == HeroSubClass.NONE)
	//           Dungeon.level.drop( new TengusMask(), pos ).sprite.drop();
	// With no hero Java NPEs; the headless policy skips a hero-owned effect
	// when no Hero instance exists.
	if (Dungeon::hero && Dungeon::hero->subClass == hero::HeroSubClass::NONE) {
		levels::Level& level = levelOrThrow("Tengu::die()");
		const spd::Ref<items::Heap> heap =
			level.drop(spd::makeRef<items::TengusMask>(), pos);
		if (heap != nullptr && heap->sprite != nullptr) {
			heap->sprite->drop();
		}
	}

	scenes::GameScene::bossSlain();

	Mob::die();

	if (Dungeon::hero != nullptr) {
		Badges::validateBossSlain();
		if (Statistics::qualifiedForBossChallengeBadge) {
			Badges::validateBossChallengeCompleted();
		}
	}
	if (Statistics::bossScores.size() <= 1) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Tengu::die(): bossScores length %d",
			static_cast<int>(Statistics::bossScores.size()));
	}
	Statistics::bossScores[1] += 2000;

	// Java: LloydsBeacon beacon = Dungeon.hero.belongings.getItem(...);
	//       if (beacon != null) beacon.upgrade();
	// LloydsBeacon is unported and no artifact instance can exist here.

	// Java: yell( Messages.get(this, "defeated") ); -- GLog is unported UI.
}

// ---------------------------------------------------------------------------
// Boss health bar stand-in (:330-347, :380-381).
// ---------------------------------------------------------------------------

// Java: @Override public void notice() (:331-347)
void Tengu::notice() {
	Mob::notice();
	if (!bossBarAssigned || !ui::BossHealthBar::isAssigned()) {
		bossBarAssigned = true;
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(selfRef());
		}
		if (HP <= HT / 2) {
			ui::BossHealthBar::bleed(true);
		}
		// Java: if (HP == HT) yell(notice_gotcha) and every
		// DriedRose.GhostHero says its boss line, else yell(notice_have).
		// GLog and DriedRose are unported.
	}
}

// ---------------------------------------------------------------------------
// Jump (:240-328).
// ---------------------------------------------------------------------------

// Java: private void jump() (:241-328)
void Tengu::jump() {
	levels::Level& level = levelOrThrow("Tengu::jump()");

	// in case tengu hasn't had a chance to act yet
	if (fieldOfView.empty() ||
	    fieldOfView.size() != static_cast<size_t>(level.length())) {
		fieldOfView.assign(static_cast<size_t>(level.length()), 0);
		level.updateFieldOfView(*this, fieldOfView);
	}

	if (enemy == nullptr) {
		enemy = chooseEnemy();
	}
	if (enemy == nullptr && Dungeon::hero) {
		// Java: enemy = Dungeon.hero; (null stays null when there is none).
		enemy = Dungeon::hero.get();
	}

	int32_t newPos = pos;

	if (std::strcmp(level.javaClassName(), kPrisonBossLevel) == 0) {
		levels::PrisonBossLevel& prison =
			static_cast<levels::PrisonBossLevel&>(level);
		if (enemy == nullptr) {
			// Java dereferences enemy.pos in both branches.
			spd::throwJavaException(
				"NullPointerException",
				"Tengu::jump(): enemy is null (Java NPEs at enemy.pos, "
				"Tengu.java:264)");
		}

		// if we're in phase 1, want to warp around within the room
		if (prison.state() == levels::PrisonBossLevel::State::FIGHT_START) {
			// Java: level.cleanTenguCell(); (:258)
			prison.cleanTenguCell();

			int32_t tries = 100;
			do {
				newPos = prison.randomTenguCellPos();
				tries--;
			} while (tries > 0 &&
			         (prison.trueDistance(newPos, enemy->pos) <= 3.5f ||
			          prison.trueDistance(
			              newPos, heroForAbility("Tengu::jump()").pos) <=
			              3.5f ||
			          Actor::findChar(newPos) != nullptr));

			if (tries <= 0) {
				newPos = pos;
			}

			// Java: if (level.heroFOV[pos]) CellEmitter.get(pos).burst(
			//           Speck.factory( Speck.WOOL ), 6 );
			if (flagAt(level.heroFOV, pos, "Tengu::jump()")) {
				watabou::noosa::particles::Emitter* const emitter =
					effects::CellEmitter::get(pos);
				if (emitter != nullptr) {
					emitter->burst(effects::Speck::factory(effects::Speck::WOOL),
					               6);
				}
			}

			// Java: sprite.move( pos, newPos ); move( newPos ); (:272-273)
			if (Char::sprite != nullptr) {
				static_cast<sprites::TenguSprite*>(Char::sprite)
					->move(pos, newPos);
			}
			move(newPos, true);

			if (flagAt(level.heroFOV, newPos, "Tengu::jump()")) {
				watabou::noosa::particles::Emitter* const emitter =
					effects::CellEmitter::get(newPos);
				if (emitter != nullptr) {
					emitter->burst(effects::Speck::factory(effects::Speck::WOOL),
					               6);
				}
			}
			watabou::noosa::Sample::instance().play(Assets::Sounds::PUFF);

			// Java: float fill = 0.9f - 0.5f*((HP-(HT/2f))/(HT/2f));
			//       level.placeTrapsInTenguCell(fill); (:278-279)
			const float half = static_cast<float>(HT) / 2.0f;
			const float fill =
				0.9f -
				0.5f * ((static_cast<float>(HP) - half) / half);
			prison.placeTrapsInTenguCell(fill);

			// otherwise, jump in a larger possible area, as the room is bigger
		} else {
			Char& hero = heroForAbility("Tengu::jump()");

			int32_t tries = 100;
			do {
				newPos = Random::Int(level.length());
				tries--;
			} while (tries > 0 &&
			         (flagAt(level.solid, newPos, "Tengu::jump()") ||
			          level.distance(newPos, enemy->pos) < 5 ||
			          level.distance(newPos, enemy->pos) > 7 ||
			          level.distance(newPos, hero.pos) < 5 ||
			          level.distance(newPos, hero.pos) > 7 ||
			          level.distance(newPos, pos) < 5 ||
			          Actor::findChar(newPos) != nullptr ||
			          level.heaps.get(newPos) != nullptr));

			if (tries <= 0) {
				newPos = pos;
			}

			if (flagAt(level.heroFOV, pos, "Tengu::jump()")) {
				watabou::noosa::particles::Emitter* const emitter =
					effects::CellEmitter::get(pos);
				if (emitter != nullptr) {
					emitter->burst(effects::Speck::factory(effects::Speck::WOOL),
					               6);
				}
			}

			if (Char::sprite != nullptr) {
				static_cast<sprites::TenguSprite*>(Char::sprite)
					->move(pos, newPos);
			}
			move(newPos, true);

			if (arenaJumps < 4) {
				arenaJumps++;
			}

			if (flagAt(level.heroFOV, newPos, "Tengu::jump()")) {
				watabou::noosa::particles::Emitter* const emitter =
					effects::CellEmitter::get(newPos);
				if (emitter != nullptr) {
					emitter->burst(effects::Speck::factory(effects::Speck::WOOL),
					               6);
				}
			}
			watabou::noosa::Sample::instance().play(Assets::Sounds::PUFF);
		}

	} else {
		// Java: Level level = Dungeon.level;
		//       newPos = level.randomRespawnCell( this );
		newPos = level.randomRespawnCell(this);
		if (newPos == -1) {
			// Java would then index -1 in the sprite/level arrays.
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Tengu::jump(): randomRespawnCell returned -1 (Tengu.java:"
				"316)");
		}

		// Java: if (level.heroFOV[pos]) CellEmitter...; sprite.move(pos,
		// newPos); -- VFX only.
		// Mob::sprite() (Java's method) hides Char's `sprite` field, so the
		// field is read through a base-qualified name, like Mob::spriteField.
		if (flagAt(level.heroFOV, pos, "Tengu::jump()")) {
			watabou::noosa::particles::Emitter* const emitter =
				effects::CellEmitter::get(pos);
			if (emitter != nullptr) {
				emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 6);
			}
		}
		if (Char::sprite != nullptr) {
			static_cast<sprites::TenguSprite*>(Char::sprite)
				->move(pos, newPos);
		}
		// Java: move(newPos) -> Char.move(step, travelling = true).
		move(newPos, true);
		if (flagAt(level.heroFOV, newPos, "Tengu::jump()")) {
			watabou::noosa::particles::Emitter* const emitter =
				effects::CellEmitter::get(newPos);
			if (emitter != nullptr) {
				emitter->burst(effects::Speck::factory(effects::Speck::WOOL), 6);
			}
		}
		watabou::noosa::Sample::instance().play(Assets::Sounds::PUFF);
	}
}

// ---------------------------------------------------------------------------
// Abilities (:431-559).
// ---------------------------------------------------------------------------

int32_t Tengu::targetAbilityUses() const {
	// 1 base ability use, plus 2 uses per jump
	int32_t target = 1 + 2 * arenaJumps;
	// and an extra 2 uses for jumps 3 and 4
	target += std::max(0, arenaJumps - 2);
	return target;
}

// Java: public boolean canUseAbility() (:450-480)
bool Tengu::canUseAbility() {
	if (HP > HT / 2) {
		return false;
	}

	if (abilitiesUsed >= targetAbilityUses()) {
		return false;
	}

	abilityCooldown--;

	if (targetAbilityUses() - abilitiesUsed >= 4 &&
	    !Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		// Very behind in ability uses, use one right away! but not on the
		// bosses challenge, we already cast quickly then.
		abilityCooldown = 0;
	} else if (targetAbilityUses() - abilitiesUsed >= 3) {
		// moderately behind in uses, use one every other action.
		if (abilityCooldown == -1 || abilityCooldown > 1) {
			abilityCooldown = 1;
		}
	} else {
		// standard delay before ability use, 1-4 turns
		if (abilityCooldown == -1) {
			abilityCooldown = Random::IntRange(1, 4);
		}
	}

	return abilityCooldown == 0;
}

// Java: public boolean useAbility() (:492-559)
bool Tengu::useAbility() {
	bool abilityUsed = false;
	int32_t abilityToUse = -1;

	while (!abilityUsed) {
		if (abilitiesUsed == 0) {
			abilityToUse = BOMB_ABILITY;
		} else if (abilitiesUsed == 1) {
			abilityToUse = SHOCKER_ABILITY;
		} else if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
			abilityToUse = Random::Int(2) * 2;  // 0 or 2
		} else {
			abilityToUse = Random::Int(3);
		}

		// all abilities always target the hero, even if something else is
		// taking Tengu's normal attacks

		// If we roll the same ability as last time, 9/10 chance to reroll
		if (abilityToUse != lastAbility || Random::Int(10) == 0) {
			switch (abilityToUse) {
			case FIRE_ABILITY:
				abilityUsed = throwFire(this, &heroForAbility("Tengu::useAbility()"));
				break;
			case SHOCKER_ABILITY:
				abilityUsed =
					throwShocker(this, &heroForAbility("Tengu::useAbility()"));
				// if Tengu cannot use his shocker ability second, use fire
				if (abilitiesUsed == 1 && !abilityUsed) {
					abilityToUse = FIRE_ABILITY;
					abilityUsed =
						throwFire(this, &heroForAbility("Tengu::useAbility()"));
				}
				break;
			case BOMB_ABILITY:
			default:
				abilityUsed =
					throwBomb(this, &heroForAbility("Tengu::useAbility()"));
				// if Tengu cannot use his bomb ability first, use fire
				if (abilitiesUsed == 0 && !abilityUsed) {
					abilityToUse = FIRE_ABILITY;
					abilityUsed =
						throwFire(this, &heroForAbility("Tengu::useAbility()"));
				}
				break;
			}
			// always use the fire ability with the bosses challenge
			if (abilityUsed && abilityToUse != FIRE_ABILITY &&
			    Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
				throwFire(this, &heroForAbility("Tengu::useAbility()"));
			}
		}
	}

	// spend 1 less turn if seriously behind on ability uses
	if (Dungeon::isChallenged(Challenges::STRONGER_BOSSES)) {
		if (targetAbilityUses() - abilitiesUsed >= 4) {
			// spend no time
		} else {
			spend(Actor::TICK);
		}
	} else {
		if (targetAbilityUses() - abilitiesUsed >= 4) {
			spend(Actor::TICK);
		} else {
			spend(2 * TICK);
		}
	}

	lastAbility = abilityToUse;
	abilitiesUsed++;
	return lastAbility == FIRE_ABILITY;
}

// ---------------------------------------------------------------------------
// The throw helpers (:566-605, :749-764, :932-973).
// ---------------------------------------------------------------------------

// Java: public static boolean throwBomb(Char thrower, Char target) (:566-605)
bool Tengu::throwBomb(Char* thrower, Char* target) {
	if (thrower == nullptr || target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::throwBomb(): thrower or target is null (Tengu.java:569)");
	}
	levels::Level& level = levelOrThrow("Tengu::throwBomb()");

	int32_t targetCell = -1;

	// Targets closest cell which is adjacent to target and has no existing
	// bombs
	for (const int32_t offset : PathFinder::NEIGHBOURS8) {
		const int32_t cell = target->pos + offset;
		bool bombHere = false;
		for (const spd::Ref<buffs::Buff>& b : thrower->buffs(kBombAbility)) {
			if (static_cast<BombAbility*>(b.get())->bombPos == cell) {
				bombHere = true;
			}
		}
		if (!bombHere && !solidAt(level, cell, "Tengu::throwBomb()") &&
		    (targetCell == -1 ||
		     level.trueDistance(cell, thrower->pos) <
		         level.trueDistance(targetCell, thrower->pos))) {
			targetCell = cell;
		}
	}

	if (targetCell == -1) {
		return false;
	}

	if (thrower->sprite != nullptr) {
		// Java: thrower.sprite.zap(finalTargetCell) then a MissileSprite
		// whose callback runs item.onThrow + thrower.next (:592-603).
		// The missile flight is VFX; the callback is applied synchronously
		// below (documented in Tengu.h), so only the zap is drawn here.
		thrower->sprite->zap(targetCell);
	}

	// The missile is asynchronous VFX in Java. The representable gameplay is
	// done synchronously: the callback's item.onThrow(cell) arms the buff and
	// its thrower.next() ends the action.
	throwingChar = thrower;
	const spd::Ref<BombAbility::BombItem> item = spd::makeRef<BombAbility::BombItem>();
	item->onThrow(targetCell);
	thrower->next();
	return true;
}

// Java: public static boolean throwFire(Char thrower, Char target) (:749-764)
bool Tengu::throwFire(Char* thrower, Char* target) {
	if (thrower == nullptr || target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::throwFire(): thrower or target is null (Tengu.java:752)");
	}

	const mechanics::Ballistica aim(thrower->pos, target->pos,
	                                mechanics::Ballistica::WONT_STOP);

	if (!aim.sourcePos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::throwFire(): Ballistica.sourcePos is null "
			"(Tengu.java:754)");
	}
	if (aim.path.size() <= 1) {
		// Java: aim.path.get(1) -- AIOOBE for a one-cell path.
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"Tengu::throwFire(): path has %d cell(s) (Tengu.java:754)",
			static_cast<int>(aim.path.size()));
	}
	const int32_t firstStep = aim.path.get(1);

	for (int32_t i = 0;
	     i < static_cast<int32_t>(PathFinder::CIRCLE8.size()); i++) {
		if (*aim.sourcePos + PathFinder::CIRCLE8[static_cast<size_t>(i)] ==
		    firstStep) {
			if (thrower->sprite != nullptr) {
				// Java: thrower.sprite.zap(target.pos);
				thrower->sprite->zap(target->pos);
				// Java: thrower.sprite.emitter().start(
				//           Speck.factory(Speck.STEAM), .03f, 10);
				watabou::noosa::particles::Emitter* const emitter =
					thrower->sprite->emitter();
				if (emitter != nullptr) {
					emitter->start(effects::Speck::factory(effects::Speck::STEAM),
					               0.03f, 10);
				}
			}
			spd::Ref<FireAbility> const fire =
				buffs::Buff::append<FireAbility>(refOf(thrower),
				                                 kFireAbility);
			fire->direction = i;
			return true;
		}
	}

	return false;
}

// Java: public static boolean throwShocker(Char thrower, Char target)
// (:932-973)
bool Tengu::throwShocker(Char* thrower, Char* target) {
	if (thrower == nullptr || target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu::throwShocker(): thrower or target is null "
			"(Tengu.java:935)");
	}
	levels::Level& level = levelOrThrow("Tengu::throwShocker()");

	int32_t targetCell = -1;

	// Targets closest cell which is adjacent to target, and not adjacent to
	// thrower or another shocker
	for (const int32_t offset : PathFinder::NEIGHBOURS8) {
		const int32_t cell = target->pos + offset;
		if (level.distance(cell, thrower->pos) >= 2 &&
		    !solidAt(level, cell, "Tengu::throwShocker()")) {
			bool validTarget = true;
			for (const spd::Ref<buffs::Buff>& s :
			     thrower->buffs(kShockerAbility)) {
				if (level.distance(
				        cell,
				        static_cast<ShockerAbility*>(s.get())->shockerPos) <
				    2) {
					validTarget = false;
					break;
				}
			}
			if (validTarget &&
			    level.trueDistance(cell, thrower->pos) <
			        level.trueDistance(targetCell, thrower->pos)) {
				targetCell = cell;
			}
		}
	}

	if (targetCell == -1) {
		return false;
	}

	if (thrower->sprite != nullptr) {
		// Java: thrower.sprite.zap(targetCell) then a MissileSprite whose
		// callback runs item.onThrow + thrower.next (:960-971). The missile
		// flight is VFX; the callback is applied synchronously below, so only
		// the zap is drawn here.
		thrower->sprite->zap(targetCell);
	}

	throwingChar = thrower;
	const spd::Ref<ShockerAbility::ShockerItem> item =
		spd::makeRef<ShockerAbility::ShockerItem>();
	item->onThrow(targetCell);
	thrower->next();
	return true;
}

// ---------------------------------------------------------------------------
// Save (:356-382).
// ---------------------------------------------------------------------------

void Tengu::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(LAST_ABILITY, lastAbility);
	bundle.putInt(ABILITIES_USED, abilitiesUsed);
	bundle.putInt(ARENA_JUMPS, arenaJumps);
	bundle.putInt(ABILITY_COOLDOWN, abilityCooldown);
}

void Tengu::restoreFromBundle(spd::Bundle& bundle) {
	loading = true;
	Mob::restoreFromBundle(bundle);
	loading = false;
	lastAbility = bundle.getInt(LAST_ABILITY);
	abilitiesUsed = bundle.getInt(ABILITIES_USED);
	arenaJumps = bundle.getInt(ARENA_JUMPS);
	abilityCooldown = bundle.getInt(ABILITY_COOLDOWN);

	// Java: BossHealthBar.assignBoss(this); if (HP <= HT/2) bleed(true);
	bossBarAssigned = true;
	if (!weak_from_this().expired()) {
		ui::BossHealthBar::assignBoss(selfRef());
	}
	if (HP <= HT / 2) {
		ui::BossHealthBar::bleed(true);
	}
}

// ---------------------------------------------------------------------------
// Ownership helper.
// ---------------------------------------------------------------------------

spd::Ref<Tengu> Tengu::selfRef() {
	if (weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"Tengu::selfRef(): this Tengu has no shared owner; construct it "
			"with spd::makeRef or the class registry");
	}
	return std::static_pointer_cast<Tengu>(shared_from_this());
}

// ---------------------------------------------------------------------------
// The PrisonBossLevel seam.
// ---------------------------------------------------------------------------

void Tengu::setPrisonBossStateForTest(PrisonBossState state) {
	prisonBossSeam().installed = true;
	prisonBossSeam().state = state;
}

void Tengu::clearPrisonBossStateForTest() {
	prisonBossSeam() = PrisonBossSeam();
}

// ---------------------------------------------------------------------------
// Hunting (:384-429).
// ---------------------------------------------------------------------------

Tengu::Hunting::Hunting(Tengu& tengu) : Mob::Hunting(tengu), tengu_(tengu) {}

// Java: @Override public boolean act(boolean enemyInFOV, boolean justAlerted)
// (:388-405)
bool Tengu::Hunting::act(bool enemyInFOV, bool justAlerted) {
	tengu_.enemySeen = enemyInFOV;
	// Java assumes enemy is non-null when enemyInFOV: Mob::act only reports
	// true for a live in-FOV enemy. A direct call with a null enemy falls to
	// the unreachable branch instead of dereferencing it.
	if (enemyInFOV && tengu_.enemy != nullptr &&
	    !tengu_.isCharmedBy(*tengu_.enemy) &&
	    tengu_.canAttack(tengu_.enemy)) {
		if (tengu_.canUseAbility()) {
			return tengu_.useAbility();
		}

		// Java: recentlyAttackedBy.clear(); -- private in the frozen Mob.h,
		// so the port cannot reach it (documented divergence, see header).
		tengu_.target = tengu_.enemy->pos;
		return tengu_.doAttack(tengu_.enemy);
	}

	return handleUnreachableTarget(enemyInFOV, justAlerted);
}

// Java: @Override protected boolean handleUnreachableTarget(
//     boolean enemyInFOV, boolean justAlerted) (:408-428)
bool Tengu::Hunting::handleUnreachableTarget(bool enemyInFOV,
                                            bool justAlerted) {
	Char* const oldEnemy = tengu_.enemy;
	tengu_.enemy = nullptr;
	tengu_.enemy = tengu_.chooseEnemy();
	if (tengu_.enemy != nullptr && tengu_.enemy != oldEnemy) {
		recursing = true;
		const bool result = act(enemyInFOV, justAlerted);
		recursing = false;
		return result;
	}

	// attempt to use an ability, even if enemy can't be decided
	// Tengu is always hunting, so we don't lose enemy in this case
	if (tengu_.canUseAbility()) {
		return tengu_.useAbility();
	}

	tengu_.spend(Actor::TICK);
	return true;
}

// ---------------------------------------------------------------------------
// BombAbility (:607-743).
// ---------------------------------------------------------------------------

// Java: @Override public boolean act() (:615-671)
bool Tengu::BombAbility::act() {
	// Java: if (smokeEmitters.isEmpty()) fx(true); -- the emitter list is part
	// of the unported particle layer, so it never fills here.
	fx(true);

	// Java: FloatingText.show(... "3..."/"2..."/"1...") -- unported VFX.
	if (timer == 3 || timer == 2 || timer == 1) {
		timer--;
		spend(Actor::TICK);
		return true;
	}

	levels::Level& level = levelOrThrow("Tengu.BombAbility::act()");

	// Java: PathFinder.buildDistanceMap( bombPos,
	//     BArray.not( Dungeon.level.solid, null ), 2 );
	PathFinder::buildDistanceMap(bombPos, BArray::not_(level.solid, nullptr),
	                             2);

	for (int32_t cell = 0;
	     cell < static_cast<int32_t>(PathFinder::distance.size()); cell++) {
		if (PathFinder::distance[static_cast<size_t>(cell)] <
		    std::numeric_limits<int32_t>::max()) {
			Char* const ch = Actor::findChar(cell);
			if (ch != nullptr && std::strcmp(ch->javaClassName(), kName) !=
			                         0) {
				int32_t dmg = Random::NormalIntRange(
					5 + Dungeon::scalingDepth(),
					10 + Dungeon::scalingDepth() * 2);
				dmg -= ch->drRoll();

				if (dmg > 0) {
					ch->damage(dmg, Char::DamageSource(kBomb));
					// Linker anchor, not a call: see kLinkBomb.
					(void)kLinkBomb;
				}

				if (ch == Dungeon::heroChar()) {
					Statistics::qualifiedForBossChallengeBadge = false;
					bossScorePenalty("Tengu.BombAbility::act()");

					if (!ch->isAlive()) {
						// Java: Dungeon.fail(Tengu.class);
						Dungeon::fail(spd::findClass(kName));
					}
				}
			}
		}
	}

	// Java: remove every BombItem from the heap at bombPos.
	const spd::Ref<items::Heap> heap = level.heaps.get(bombPos);
	if (heap != nullptr) {
		const spd::ArrayList<spd::Ref<items::Item>> snapshot =
			heap->items.toArray();
		for (const spd::Ref<items::Item>& item : snapshot) {
			if (item->isInstanceOf(kBombItem)) {
				heap->remove(item);
			}
		}
	}

	// Java: Sample.INSTANCE.play(Assets.Sounds.BLAST); -- audio.

	detach();
	return true;
}

// Java: @Override public void fx(boolean on) (:673-689)
void Tengu::BombAbility::fx(bool on) {
	// Java pours SmokeParticle at every cell within 2 of bombPos (on) and
	// bursts BlastParticle (off). Both belong to the unported particle layer;
	// no gameplay state is involved.
	(void)on;
}

void Tengu::BombAbility::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(BOMB_POS, bombPos);
	bundle.putInt(TIMER, timer);
}

void Tengu::BombAbility::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	bombPos = bundle.getInt(BOMB_POS);
	timer = bundle.getInt(TIMER);
}

const char* Tengu::BombAbility::javaClassName() const {
	return kBombAbility;
}

bool Tengu::BombAbility::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBombAbility) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Tengu::BombAbility::messageClass() const {
	static const messages::MessageClass kChain{kBombAbility,
	                                            buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// BombAbility.BombItem (:708-742).
// ---------------------------------------------------------------------------

Tengu::BombAbility::BombItem::BombItem() {
	dropsDownHeap = true;
	unique = true;
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::TENGU_BOMB;
}

// Java: @Override public boolean doPickUp(Hero hero, int pos) (:717-721)
bool Tengu::BombAbility::BombItem::doPickUp(actors::hero::Hero* hero,
                                           int32_t pos) {
	(void)hero;
	(void)pos;
	// Java: GLog.w(Messages.get(this, "cant_pickup")); -- unported UI.
	return false;
}

// Java: @Override protected void onThrow(int cell) (:723-732).
// Public here (see Tengu.h): Java's nesting made the protected member
// reachable from Tengu; C++'s does not.
void Tengu::BombAbility::BombItem::onThrow(int32_t cell) {
	// Java: super.onThrow(cell); -- drops the item into the heap at cell.
	// Level::drop is a loud stub in this build and the heap is not part of the
	// representable state; the missile payload's gameplay effect is the
	// BombAbility below, exactly what the rest of Java's method does.
	if (Tengu::throwingChar != nullptr) {
		buffs::Buff::append<BombAbility>(refOf(Tengu::throwingChar),
		                                 kBombAbility)
			->bombPos = cell;
		Tengu::throwingChar = nullptr;
	} else {
		buffs::Buff::append<BombAbility>(refOf(items::Item::curUser),
		                                 kBombAbility)
			->bombPos = cell;
	}
}

// Java: @Override public Emitter emitter() (:734-741)
watabou::noosa::particles::Emitter*
Tengu::BombAbility::BombItem::emitter() {
	watabou::noosa::particles::Emitter* const emitter =
		new watabou::noosa::particles::Emitter();
	emitter->pos(7.5f, 3.5f);
	emitter->fillTarget = false;
	emitter->pour(effects::particles::SmokeParticle::SPEW, 0.05f);
	return emitter;
}

const char* Tengu::BombAbility::BombItem::javaClassName() const {
	return kBombItem;
}

bool Tengu::BombAbility::BombItem::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBombItem) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const messages::MessageClass* Tengu::BombAbility::BombItem::messageClass()
	const {
	static const messages::MessageClass kChain{kBombItem,
	                                            items::Item::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// FireAbility (:766-925).
// ---------------------------------------------------------------------------

// Java: @Override public boolean act() (:773-807)
bool Tengu::FireAbility::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu.FireAbility::act(): target is null (Tengu.java:780)");
	}

	toCells.clear();

	if (!curCells.has_value()) {
		curCells = std::vector<int32_t>{target->pos};
		spreadFromCell((*curCells)[0]);
	} else {
		for (const int32_t c : *curCells) {
			if (blobs::Blob::volumeAt(c, fireBlobClass()) > 0) {
				spreadFromCell(c);
			}
		}
	}

	for (const int32_t c : *curCells) {
		toCells.remove(c);
	}

	if (toCells.isEmpty()) {
		detach();
	} else {
		std::vector<int32_t> next;
		next.reserve(static_cast<size_t>(toCells.size()));
		for (const int32_t c : toCells) {
			// Java: GameScene.add(Blob.seed(c, 2, FireBlob.class));
			addGas(blobs::Blob::seed(c, 2, fireBlobClass()));
			next.push_back(c);
		}
		curCells = next;
	}

	spend(Actor::TICK);
	return true;
}

// Java: private void spreadFromCell( int cell ) (:809-819)
void Tengu::FireAbility::spreadFromCell(int32_t cell) {
	levels::Level& level =
		levelOrThrow("Tengu.FireAbility::spreadFromCell()");
	const int32_t l = left(direction);
	const int32_t r = right(direction);
	const int32_t forward = direction;

	const int32_t cellLeft = circleCell(cell, l, "FireAbility::spreadFromCell");
	if (!solidAt(level, cellLeft, "FireAbility::spreadFromCell")) {
		toCells.add(cellLeft);
	}
	const int32_t cellForward =
		circleCell(cell, forward, "FireAbility::spreadFromCell");
	if (!solidAt(level, cellForward, "FireAbility::spreadFromCell")) {
		toCells.add(cellForward);
	}
	const int32_t cellRight = circleCell(cell, r, "FireAbility::spreadFromCell");
	if (!solidAt(level, cellRight, "FireAbility::spreadFromCell")) {
		toCells.add(cellRight);
	}
}

// Java: private int left(int direction) (:821-823)
int32_t Tengu::FireAbility::left(int32_t direction) {
	return direction == 0 ? 7 : direction - 1;
}

// Java: private int right(int direction) (:825-827)
int32_t Tengu::FireAbility::right(int32_t direction) {
	return direction == 7 ? 0 : direction + 1;
}

void Tengu::FireAbility::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(DIRECTION, direction);
	if (curCells.has_value()) {
		std::vector<int> cells(curCells->begin(), curCells->end());
		bundle.putIntArray(CUR_CELLS, cells);
	}
}

void Tengu::FireAbility::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	direction = bundle.getInt(DIRECTION);
	if (bundle.contains(CUR_CELLS)) {
		const std::vector<int> cells = bundle.getIntArray(CUR_CELLS);
		curCells = std::vector<int32_t>(cells.begin(), cells.end());
	}
}

const char* Tengu::FireAbility::javaClassName() const {
	return kFireAbility;
}

bool Tengu::FireAbility::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFireAbility) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Tengu::FireAbility::messageClass() const {
	static const messages::MessageClass kChain{kFireAbility,
	                                            buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// FireAbility.FireBlob (:846-924).
// ---------------------------------------------------------------------------

Tengu::FireAbility::FireBlob::FireBlob() {
	// Java's instance initializer (:848-851).
	actPriority_ = BUFF_PRIO - 1;
	alwaysVisible = true;
}

// Java: @Override protected void evolve() (:853-911)
void Tengu::FireAbility::FireBlob::evolve() {
	// Linker anchor, not a call: see kLinkFire.
	(void)kLinkFire;

	levels::Level& level = levelOrThrow("Tengu.FireAbility.FireBlob::evolve()");
	const int32_t width = level.width();

	bool observe = false;
	bool burned = false;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			const int32_t cell = i + j * width;

			const int32_t curValue =
				javaGet(cur, cell, "FireBlob::evolve");
			// Java: off[cell] = (int)GameMath.gate(0, cur[cell] - 1, 1);
			const int32_t next = static_cast<int32_t>(GameMath::gate(
				0.0f, static_cast<float>(curValue - 1), 1.0f));
			const int32_t offValue =
				javaSet(off, cell, next, "FireBlob::evolve");

			if (offValue > 0) {
				volume += offValue;
			}

			if (curValue > 0 && offValue == 0) {
				// similar to fire.burn(), but Tengu is immune, and hero
				// loses score
				Char* const ch = Actor::findChar(cell);
				if (ch != nullptr &&
				    !ch->isImmune(Char::DamageSource(kFire)) &&
				    std::strcmp(ch->javaClassName(), kName) != 0) {
					// Java: Buff.affect(ch, Burning.class).reignite(ch);
					buffs::Buff::affect<buffs::Burning>(refOf(ch), kBurning)
						->reignite(*ch);
					// Linker anchor, not a call: see kLinkBurning.
					(void)kLinkBurning;
				}
				if (ch == Dungeon::heroChar()) {
					Statistics::qualifiedForBossChallengeBadge = false;
					bossScorePenalty("Tengu.FireAbility.FireBlob::evolve()");
				}

				const spd::Ref<items::Heap> heap = level.heaps.get(cell);
				if (heap != nullptr) {
					heap->burn();
				}

				const spd::Ref<plants::Plant> plant = level.plants.get(cell);
				if (plant != nullptr) {
					plant->wither();
				}

				if (flamableAt(level, cell,
				               "FireBlob::evolve")) {
					level.destroy(cell);
					observe = true;
					scenes::GameScene::updateMap(cell);
				}

				burned = true;
				// Java: CellEmitter.get(cell).start(FlameParticle...);
			}
		}
	}

	if (observe) {
		Dungeon::observe();
	}
	if (burned) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.BURNING); -- audio.
	}
}

// Java: @Override public void use(BlobEmitter emitter) (:913-918)
void Tengu::FireAbility::FireBlob::use(effects::BlobEmitter* emitter) {
	blobs::Blob::use(emitter);
	if (emitter == nullptr) {
		// Java: emitter.pour(...) on null -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"FireBlob::use: emitter is null (Java NPE'd at emitter.pour, "
			"Tengu.java:917)");
	}
	// Java: emitter.pour( Speck.factory( Speck.STEAM ), 0.2f );
	emitter->pour(effects::Speck::factory(effects::Speck::STEAM), 0.2f);
}

// Java: @Override public String tileDesc() (:920-923)
spd::String Tengu::FireAbility::FireBlob::tileDesc() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBlobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
		&kActorClass};
	static const messages::MessageClass kFireBlobClass{kFireBlob,
	                                                    &kBlobClass};
	return messages::Messages::get(&kFireBlobClass, "desc");
}

const char* Tengu::FireAbility::FireBlob::javaClassName() const {
	return kFireBlob;
}

bool Tengu::FireAbility::FireBlob::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kFireBlob) == 0 ||
	       blobs::Blob::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ShockerAbility (:975-1141).
// ---------------------------------------------------------------------------

// Java: @Override public boolean act() (:980-1013)
bool Tengu::ShockerAbility::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Tengu.ShockerAbility::act(): target is null (Tengu.java:989)");
	}

	if (!shockingOrdinals.has_value()) {
		shockingOrdinals = Random::Int(2) == 1;
		spreadblob();
	} else if (*shockingOrdinals) {
		// Java: target.sprite.parent.add(new Lightning(
		//     shockerPos - 1 - Dungeon.level.width(),
		//     shockerPos + 1 + Dungeon.level.width(), null));
		//       ... the mirrored diagonal ...
		//       if (Dungeon.level.distance(Dungeon.hero.pos, shockerPos) <= 1)
		//           Sample.INSTANCE.play( Assets.Sounds.LIGHTNING );
		levels::Level& level = levelOrThrow("Tengu.ShockerAbility::act()");
		addLightning(*target, shockerPos - 1 - level.width(),
		             shockerPos + 1 + level.width());
		addLightning(*target, shockerPos - 1 + level.width(),
		             shockerPos + 1 - level.width());
		if (level.distance(
		        heroForAbility("Tengu.ShockerAbility::act()").pos,
		        shockerPos) <= 1) {
			watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		}
		shockingOrdinals = false;
		spreadblob();
	} else {
		// Java: the orthogonal and the horizontal Lightning (:1000-1005).
		levels::Level& level = levelOrThrow("Tengu.ShockerAbility::act()");
		addLightning(*target, shockerPos - level.width(),
		             shockerPos + level.width());
		addLightning(*target, shockerPos - 1, shockerPos + 1);
		if (level.distance(
		        heroForAbility("Tengu.ShockerAbility::act()").pos,
		        shockerPos) <= 1) {
			watabou::noosa::Sample::instance().play(Assets::Sounds::LIGHTNING);
		}
		shockingOrdinals = true;
		spreadblob();
	}

	spend(Actor::TICK);
	return true;
}

// Java: private void spreadblob() (:1015-1022)
void Tengu::ShockerAbility::spreadblob() {
	levels::Level& level =
		levelOrThrow("Tengu.ShockerAbility::spreadblob()");

	if (!shockingOrdinals.has_value()) {
		// Java unboxes the null Boolean -- NPE.
		spd::throwJavaException(
			"NullPointerException",
			"Tengu.ShockerAbility::spreadblob(): shockingOrdinals is null "
			"(Tengu.java:1017)");
	}

	addGas(blobs::Blob::seed(shockerPos, 1, shockerBlobClass()));
	const int32_t start = *shockingOrdinals ? 0 : 1;
	for (int32_t i = start;
	     i < static_cast<int32_t>(PathFinder::CIRCLE8.size()); i += 2) {
		const int32_t cell =
			shockerPos + PathFinder::CIRCLE8[static_cast<size_t>(i)];
		if (!solidAt(level, cell,
		             "Tengu.ShockerAbility::spreadblob()")) {
			addGas(blobs::Blob::seed(cell, 2, shockerBlobClass()));
		}
	}
}

void Tengu::ShockerAbility::storeInBundle(spd::Bundle& bundle) const {
	buffs::Buff::storeInBundle(bundle);
	bundle.putInt(SHOCKER_POS, shockerPos);
	if (shockingOrdinals.has_value()) {
		bundle.putBool(SHOCKING_ORDINALS, *shockingOrdinals);
	}
}

void Tengu::ShockerAbility::restoreFromBundle(spd::Bundle& bundle) {
	buffs::Buff::restoreFromBundle(bundle);
	shockerPos = bundle.getInt(SHOCKER_POS);
	if (bundle.contains(SHOCKING_ORDINALS)) {
		shockingOrdinals = bundle.getBoolean(SHOCKING_ORDINALS);
	}
}

const char* Tengu::ShockerAbility::javaClassName() const {
	return kShockerAbility;
}

bool Tengu::ShockerAbility::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kShockerAbility) == 0 ||
	       buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Tengu::ShockerAbility::messageClass() const {
	static const messages::MessageClass kChain{kShockerAbility,
	                                            buffs::Buff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// ShockerAbility.ShockerBlob (:1041-1100).
// ---------------------------------------------------------------------------

Tengu::ShockerAbility::ShockerBlob::ShockerBlob() {
	// Java's instance initializer (:1043-1046).
	actPriority_ = BUFF_PRIO - 1;
	alwaysVisible = true;
}

// Java: @Override protected void evolve() (:1048-1087)
void Tengu::ShockerAbility::ShockerBlob::evolve() {
	levels::Level& level =
		levelOrThrow("Tengu.ShockerAbility.ShockerBlob::evolve()");
	const int32_t width = level.width();

	bool shocked = false;

	for (int32_t i = area.left; i < area.right; i++) {
		for (int32_t j = area.top; j < area.bottom; j++) {
			const int32_t cell = i + j * width;
			const int32_t curValue =
				javaGet(cur, cell, "ShockerBlob::evolve");
			const int32_t offValue = javaSet(
				off, cell, curValue > 0 ? curValue - 1 : 0,
				"ShockerBlob::evolve");

			if (offValue > 0) {
				volume += offValue;
			}

			if (curValue > 0 && offValue == 0) {
				shocked = true;

				Char* const ch = Actor::findChar(cell);
				if (ch != nullptr &&
				    std::strcmp(ch->javaClassName(), kName) != 0) {
					// Java: ch.damage(2 + Dungeon.scalingDepth(),
					//                new Electricity());
					ch->damage(2 + Dungeon::scalingDepth(),
					           Char::DamageSource(kElectricity));
					// Linker anchor, not a call: see kLinkElectricity.
					(void)kLinkElectricity;

					if (ch == Dungeon::heroChar()) {
						Statistics::qualifiedForBossChallengeBadge =
							false;
						bossScorePenalty(
							"Tengu.ShockerAbility.ShockerBlob::"
							"evolve()");
						if (!ch->isAlive()) {
							// Java: Dungeon.fail(Tengu.class);
							//       GLog.n(Messages.get(Electricity.class,
							//                          "ondeath"));
							Dungeon::fail(spd::findClass(kName));
							utils::GLog::n(messages::Messages::get(
								electricityMessageClass(), "ondeath"));
						}
					}
				}
			}
		}
	}

	if (shocked) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.LIGHTNING); -- audio.
	}
}

// Java: @Override public void use(BlobEmitter emitter) (:1089-1094)
void Tengu::ShockerAbility::ShockerBlob::use(effects::BlobEmitter* emitter) {
	blobs::Blob::use(emitter);
	if (emitter == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ShockerBlob::use: emitter is null (Java NPE'd at emitter.pour, "
			"Tengu.java:1093)");
	}
	// Java: emitter.pour( SparkParticle.STATIC, 0.10f );
	emitter->pour(effects::particles::SparkParticle::STATIC, 0.10f);
}

// Java: @Override public String tileDesc() (:1096-1099)
spd::String Tengu::ShockerAbility::ShockerBlob::tileDesc() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                  nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kBlobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Blob",
		&kActorClass};
	static const messages::MessageClass kShockerBlobClass{kShockerBlob,
	                                                       &kBlobClass};
	return messages::Messages::get(&kShockerBlobClass, "desc");
}

const char* Tengu::ShockerAbility::ShockerBlob::javaClassName() const {
	return kShockerBlob;
}

bool Tengu::ShockerAbility::ShockerBlob::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kShockerBlob) == 0 ||
	       blobs::Blob::isInstanceOf(javaClassName);
}

// ---------------------------------------------------------------------------
// ShockerAbility.ShockerItem (:1102-1139).
// ---------------------------------------------------------------------------

Tengu::ShockerAbility::ShockerItem::ShockerItem() {
	dropsDownHeap = true;
	unique = true;
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::TENGU_SHOCKER;
}

// Java: @Override public boolean doPickUp(Hero hero, int pos) (:1112-1115)
bool Tengu::ShockerAbility::ShockerItem::doPickUp(actors::hero::Hero* hero,
                                                 int32_t pos) {
	(void)hero;
	(void)pos;
	// Java: GLog.w(Messages.get(this, "cant_pickup")); -- unported UI.
	return false;
}

// Java: @Override protected void onThrow(int cell) (:1118-1129).
// Public here (see Tengu.h).
void Tengu::ShockerAbility::ShockerItem::onThrow(int32_t cell) {
	// Java: super.onThrow(cell); -- heap drop, unported (see BombItem).
	spd::Ref<ShockerAbility> buff;
	if (Tengu::throwingChar != nullptr) {
		buff = buffs::Buff::append<ShockerAbility>(refOf(Tengu::throwingChar),
		                                           kShockerAbility);
		Tengu::throwingChar = nullptr;
	} else {
		buff = buffs::Buff::append<ShockerAbility>(
			refOf(items::Item::curUser), kShockerAbility);
	}
	buff->shockerPos = cell;
	// to ensure its aligned with blob logic
	buff->spendToWhole();
}

// Java: @Override public Emitter emitter() (:1131-1138)
watabou::noosa::particles::Emitter*
Tengu::ShockerAbility::ShockerItem::emitter() {
	watabou::noosa::particles::Emitter* const emitter =
		new watabou::noosa::particles::Emitter();
	emitter->pos(5, 5);
	emitter->fillTarget = false;
	emitter->pour(effects::particles::SparkParticle::FACTORY, 0.1f);
	return emitter;
}

const char* Tengu::ShockerAbility::ShockerItem::javaClassName() const {
	return kShockerItem;
}

bool Tengu::ShockerAbility::ShockerItem::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kShockerItem) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const messages::MessageClass* Tengu::ShockerAbility::ShockerItem::messageClass()
	const {
	static const messages::MessageClass kChain{kShockerItem,
	                                            items::Item::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// Registrations. The literals must be spelled here (not through kName):
// tools/gen_class_registry.py recognises registrations by their string
// literal and then drops the generated stub for the same name.
// ---------------------------------------------------------------------------

namespace {

const bool kTenguRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu", Tengu);
const bool kBombAbilityRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility",
	Tengu::BombAbility);
const bool kBombItemRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$BombAbility$"
	"BombItem",
	Tengu::BombAbility::BombItem);
const bool kFireAbilityRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility",
	Tengu::FireAbility);
const bool kFireBlobRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$FireAbility$"
	"FireBlob",
	Tengu::FireAbility::FireBlob);
const bool kShockerAbilityRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility",
	Tengu::ShockerAbility);
const bool kShockerBlobRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility$ShockerBlob",
	Tengu::ShockerAbility::ShockerBlob);
const bool kShockerItemRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Tengu$"
	"ShockerAbility$ShockerItem",
	Tengu::ShockerAbility::ShockerItem);

}  // namespace

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
