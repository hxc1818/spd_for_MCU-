// SPD-MCU -- port of ...actors.mobs.GnollGeomancer. See GnollGeomancer.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGeomancer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollSapper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DarkGold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfBlastWave.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/GnollGeomancerSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/BArray.h"
#include "game/com/watabou/utils/Callback.h"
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

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer";
const char* const kRockArmorName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"RockArmor";
const char* const kRockFallName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"GnollRockFall";
const char* const kBoulderName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"Boulder";

// -fno-rtti: exact dotted names stand in for the class literals/instanceof
// checks.
const char* const kGnollSapper =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper";
const char* const kGnollGuard =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kDelayedRockFall =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DelayedRockFall";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Java's save keys (:866-875).
const char* const HITS = "hits";
const char* const ABILITY_COOLDOWN = "ability_cooldown";
const char* const LAST_ABILITY_WAS_ROCKFALL = "last_ability_was_rockfall";
const char* const ROCK_FROM_POS = "rock_from_pos";
const char* const ROCK_TO_POS = "rock_to_pos";
const char* const SAPPER_ID = "sapper_id";
const char* const SAPPER_SPAWNS = "sapper_spawns";

// Registered by hand, so the generated registry drops their stubs. The
// literals must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer",
	GnollGeomancer);
const bool kArmorRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"RockArmor",
	GnollGeomancer::RockArmor);
const bool kRockFallRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"GnollRockFall",
	GnollGeomancer::GnollRockFall);
const bool kBoulderRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGeomancer$"
	"Boulder",
	GnollGeomancer::Boulder);

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java indexes boolean[]/int[] unchecked; the port's arrays are vectors, so
// reproduce Java's throw instead of reading out of bounds.
bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t cell,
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

// The Ref Java's `this`/a Char argument always is. Unmanaged instance ->
// loud refusal (the Mob::selfRef() rule).
spd::Ref<Char> charRef(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner; construct it with spd::makeRef or "
			"the class registry",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

bool contains(const std::vector<int32_t>& v, int32_t value) {
	return std::find(v.begin(), v.end(), value) != v.end();
}

// Java's ArrayList<Integer>.remove((Integer)value): the FIRST occurrence.
void removeFirst(std::vector<int32_t>& v, int32_t value) {
	const auto it = std::find(v.begin(), v.end(), value);
	if (it != v.end()) v.erase(it);
}

// The exact-class `instanceof` checks of this family (no ported class has a
// subclass in the Java tree).
bool isA(const Char* ch, const char* name) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), name) == 0;
}

const messages::MessageClass* geomancerMessageClass() {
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
	static const messages::MessageClass kGeomancerClass{kName, &kMobClass};
	return &kGeomancerClass;
}

// Java static state of doRockThrowAttack (:697-698).
int rocksInFlight = 0;
std::vector<Char*> knockedChars;

}  // namespace

// Java's instance initializer (:68-88), then the abilityCooldown field
// initializer (:90) -- Java runs both in textual order.
GnollGeomancer::GnollGeomancer() {
	HP = HT = 150;
	spriteClass = "com.shatteredpixel.shatteredpixeldungeon.sprites."
	              "GnollGeomancerSprite";

	EXP = 20;

	// acts after other mobs, just like sappers
	actPriority_ = Actor::MOB_PRIO - 1;

	SLEEPING = spd::makeRef<Sleeping>(*this);
	HUNTING = spd::makeRef<Hunting>(*this);
	state = SLEEPING;

	// FOV is used to attack hero when they are in open space created by
	// geomancer, but geomancer will lose sight and stop attacking if the hero
	// flees behind walls. Because of this geomancer can see through high grass
	// and shrouding fog.
	viewDistance = 12;

	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::IMMOVABLE);  // moves itself via ability

	abilityCooldown = Random::NormalIntRange(3, 5);
}

const char* GnollGeomancer::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:99-131)
bool GnollGeomancer::act() {
	levels::Level& level = levelOrThrow("GnollGeomancer::act()");

	if (!sapperSpawns.has_value()) {
		sapperSpawns = std::vector<int32_t>(3, 0);
		int i = 0;
		for (const spd::Ref<Mob>& m : level.mobs) {
			if (isA(m.get(), kGnollSapper)) {
				if (static_cast<std::size_t>(i) >= sapperSpawns->size()) {
					// Java's int[3] would throw AIOOBE for a shorter
					// restored array.
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"GnollGeomancer::act(): sapper slot %d outside the "
						"%d-entry array (GnollGeomancer.java:106)",
						i, static_cast<int>(sapperSpawns->size()));
				}
				(*sapperSpawns)[static_cast<std::size_t>(i)] =
					static_cast<GnollSapper&>(*m).spawnPos;
				i++;
			}
			if (i == 3) break;
		}
	}

	if (throwingRocksFromPos.has_value()) {
		bool attacked = false;
		for (const int32_t rock : *throwingRocksFromPos) {
			if (rock != -1 &&
			    terrainAt(level, rock, "GnollGeomancer::act()") ==
				    levels::Terrain::MINE_BOULDER) {
				attacked = true;
				doRockThrowAttack(this, rock, throwingRockToPos);
			}
		}

		throwingRocksFromPos.reset();
		throwingRockToPos = -1;

		spend(Actor::TICK);
		return !attacked;
	}
	return Mob::act();
}

// Java: @Override public boolean isInvulnerable(Class effect) (:133-138)
bool GnollGeomancer::isInvulnerable(const char* effect) {
	return Mob::isInvulnerable(effect) ||
	       (buff(kRockArmorName) != nullptr &&
	        std::strcmp(effect, kPickaxe) != 0) ||
	       hasSapper();
}

// Java: @Override public boolean add(Buff buff) (:140-148)
bool GnollGeomancer::add(const spd::Ref<buffs::Buff>& buff) {
	// immune to buffs and debuffs (except its own) while sleeping
	if (state == SLEEPING) {
		const bool allowed =
			buff != nullptr &&
			(buff->isInstanceOf(kRockArmorName) ||
			 buff->isInstanceOf(kDelayedRockFall));
		if (!allowed) return false;
	}
	return Mob::add(buff);
}

// Java: return Random.NormalIntRange( 3, 6 ); (:152)
int32_t GnollGeomancer::damageRoll() {
	return Random::NormalIntRange(3, 6);
}

// Java: return 20; (:157)
int32_t GnollGeomancer::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: return super.drRoll() + Random.NormalIntRange(0, 6); (:162)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right.
int32_t GnollGeomancer::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 6);
}

// Java: @Override public boolean reset() (:165-168) -- return true.
bool GnollGeomancer::reset() {
	return true;
}

// Java: @Override public float spawningWeight() (:170-173) -- return 0.
float GnollGeomancer::spawningWeight() {
	return 0.0f;
}

// Java: @Override public boolean heroShouldInteract() (:175-178)
// C++ SHADOW of the non-virtual Mob::heroShouldInteract.
bool GnollGeomancer::heroShouldInteract() {
	return Mob::heroShouldInteract() || buff(kRockArmorName) != nullptr;
}

// Java: @Override protected boolean getCloser(int target) (:180-183) -- false.
bool GnollGeomancer::getCloser(int target) {
	(void)target;
	return false;
}

// Java: @Override protected boolean getFurther(int target) (:185-188) -- false.
bool GnollGeomancer::getFurther(int target) {
	(void)target;
	return false;
}

// Java: @Override public boolean interact(Char c) (:192-266)
bool GnollGeomancer::interact(Char* c) {
	if (c != Dungeon::heroChar() || buff(kRockArmorName) == nullptr) {
		// Java: return super.interact(c);
		return Char::interact(c);
	}

	// Java: final Pickaxe p = Dungeon.hero.belongings.getItem(Pickaxe.class);
	//       if (p == null) return true;
	if (!Dungeon::hero) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::interact(): Dungeon.hero is null "
			"(GnollGeomancer.java:197 dereferences it)");
	}
	const spd::Ref<items::Item> pickaxeItem =
		Dungeon::hero->belongings.getItem(kPickaxe);
	if (pickaxeItem == nullptr) {
		return true;
	}
	const spd::Ref<items::quest::Pickaxe> p =
		std::static_pointer_cast<items::quest::Pickaxe>(pickaxeItem);

	// Java's anonymous Callback (:203-262): the pickaxe swing's completion.
	// A local class in a member function keeps the enclosing class's access.
	class PickaxeCallback : public watabou::utils::Callback {
	public:
		PickaxeCallback(GnollGeomancer& geomancer,
		                const spd::Ref<items::quest::Pickaxe>& pickaxe)
			: geomancer_(geomancer), p_(pickaxe) {}

		void call() override {
			// does its own special damage calculation that's only influenced
			// by pickaxe level and augment. The geomancer is pretended to be
			// the owner so hero str/equipment do not factor in.
			int32_t dmg = p_->damageRoll(&geomancer_);

			bool wasSleeping = geomancer_.state == geomancer_.SLEEPING;

			// ensure we don't do enough damage to break the armor at the start
			if (wasSleeping) dmg = spd::Math::min(dmg, 15);

			const spd::Ref<RockArmor> armor =
				std::static_pointer_cast<RockArmor>(
					geomancer_.buff(kRockArmorName));
			if (armor == nullptr) {
				// Java NPEs at buff(RockArmor.class).shielding().
				spd::throwJavaException(
					"NullPointerException",
					"GnollGeomancer::interact(): RockArmor is null "
					"(GnollGeomancer.java:215)");
			}
			dmg = spd::Math::min(dmg, armor->shielding());

			geomancer_.damage(
				dmg, Char::DamageSource(p_->javaClassName()));
			if (static_cast<Char&>(geomancer_).sprite != nullptr) {
				if (Dungeon::hero && Dungeon::hero->sprite != nullptr) {
					static_cast<Char&>(geomancer_)
						.sprite->bloodBurstA(
							Dungeon::hero->sprite->center(), dmg);
				}
				static_cast<Char&>(geomancer_).sprite->flash();
			}

			geomancer_.hits++;
			if (geomancer_.hits == 1) {
				utils::GLog::w(messages::Messages::get(
					geomancerMessageClass(), "warning"));
			}
			if (geomancer_.hits == 3) {
				utils::GLog::n(messages::Messages::get(
					geomancerMessageClass(), "alert"));
				wasSleeping = false;
				geomancer_.spend(Actor::TICK);
				if (static_cast<Char&>(geomancer_).sprite != nullptr) {
					static_cast<Char&>(geomancer_).sprite->idle();
				}

				geomancer_.carveRockAndDash();

				geomancer_.state = geomancer_.HUNTING;
				geomancer_.enemy = Dungeon::hero.get();
				if (!geomancer_.weak_from_this().expired()) {
					ui::BossHealthBar::assignBoss(
						std::static_pointer_cast<Mob>(
							geomancer_.shared_from_this()));
				}

				levels::Level& level = levelOrThrow(
					"GnollGeomancer::interact(attack callback)");
				for (const spd::Ref<mobs::Mob>& m : level.mobs) {
					if (isA(m.get(), kGnollGuard)) {
						m->aggro(Dungeon::hero.get());
						if (!static_cast<GnollGuard&>(*m)
						         .hasSapper()) {
							m->beckon(geomancer_.pos);
						}
					} else if (isA(m.get(), kGnollSapper)) {
						m->aggro(Dungeon::hero.get());
					}
				}
			}

			if (wasSleeping) {
				geomancer_.state = geomancer_.SLEEPING;
				geomancer_.alerted = false;
			}

			if (geomancer_.buff(kRockArmorName) == nullptr) {
				if (static_cast<Char&>(geomancer_).sprite != nullptr) {
					effects::Splash::around(
						static_cast<Char&>(geomancer_).sprite, 0x555555,
						30);
					static_cast<Char&>(geomancer_).sprite->idle();
				}
			}

			// Java: Sample.INSTANCE.play(Assets.Sounds.MINE, 1f, ...) -- audio.
			buffs::Invisibility::dispel(*Dungeon::hero);
			Dungeon::hero->spendAndNext(p_->delayFactor(&geomancer_));
		}

	private:
		GnollGeomancer& geomancer_;
		spd::Ref<items::quest::Pickaxe> p_;
	};

	// Java: Dungeon.hero.sprite.attack(pos, callback);
	const spd::Ref<watabou::utils::Callback> callback =
		spd::makeRef<PickaxeCallback>(*this, p);
	if (Dungeon::hero->sprite != nullptr) {
		Dungeon::hero->sprite->attack(pos, callback);
	} else {
		// Headless: no attack animation will ever invoke the callback, so run
		// it now (its only delayed part is the hero turn spend).
		callback->call();
	}
	return false;
}

// Java: @Override public void damage(int dmg, Object src) (:268-295)
void GnollGeomancer::damage(int32_t dmg, const Char::DamageSource& src) {
	const int32_t hpBracket = HT / 3;
	if (hpBracket == 0) {
		spd::throwJavaException(
			"ArithmeticException",
			"GnollGeomancer::damage(): division by zero, HT is 0 "
			"(GnollGeomancer.java:270)");
	}

	int32_t curbracket = HP / hpBracket;
	if (curbracket == 3) curbracket--;  // full HP isn't its own bracket

	inFinalBracket = curbracket == 0;

	Mob::damage(dmg, src);

	// Java: abilityCooldown -= dmg/10f; (int compound assignment truncates)
	abilityCooldown = static_cast<int32_t>(
		static_cast<float>(abilityCooldown) -
		static_cast<float>(dmg) / 10.0f);

	int32_t newBracket = HP / hpBracket;
	if (newBracket == 3) newBracket--;  // full HP isn't its own bracket

	if (newBracket != curbracket) {
		// cannot be hit through multiple brackets at a time
		if (HP <= (curbracket - 1) * hpBracket) {
			HP = (curbracket - 1) * hpBracket + 1;
		}

		ui::BossHealthBar::bleed(newBracket <= 0);

		carveRockAndDash();
		buffs::Buff::affect<RockArmor>(charRef(*this, "GnollGeomancer::damage()"),
		                             kRockArmorName)
			->setShield(25);
	}
}

// Java: @Override public boolean isAlive() (:299-303)
bool GnollGeomancer::isAlive() const {
	// cannot die until final HP bracket, regardless of incoming dmg
	return Mob::isAlive() || !inFinalBracket;
}

// Java: public void linkSapper( GnollSapper sapper ) (:305-310)
void GnollGeomancer::linkSapper(GnollSapper* sapper) {
	if (sapper == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::linkSapper(): sapper is null "
			"(GnollGeomancer.java:306)");
	}
	sapperID = sapper->id();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		// Java: ((GnollGeomancerSprite)sprite).setupArmor();
		static_cast<sprites::GnollGeomancerSprite*>(
			static_cast<Char&>(*this).sprite)
			->setupArmor();
	}
}

// Java: public boolean hasSapper() (:312-316)
bool GnollGeomancer::hasSapper() {
	if (sapperID == -1) return false;
	const spd::Ref<Actor> actor = Actor::findById(sapperID);
	if (!actor) return false;
	Char* const ch = actor->asChar();
	// instanceof GnollSapper: the exact name is the -fno-rtti identity, and
	// GnollSapper has no subclasses in the Java tree.
	return isA(ch, kGnollSapper) && ch->isAlive();
}

// Java: public void loseSapper() (:318-325)
void GnollGeomancer::loseSapper() {
	if (sapperID != -1) {
		sapperID = -1;
		if (static_cast<Char&>(*this).sprite != nullptr) {
			// Java: ((GnollGeomancerSprite)sprite).loseArmor();
			static_cast<sprites::GnollGeomancerSprite*>(
				static_cast<Char&>(*this).sprite)
				->loseArmor();
		}
	}
}

// Java: private void carveRockAndDash() (:327-485)
void GnollGeomancer::carveRockAndDash() {
	levels::Level& level = levelOrThrow("GnollGeomancer::carveRockAndDash()");

	if (!sapperSpawns.has_value()) {
		// Java NPEs at sapperSpawns.length.
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::carveRockAndDash(): sapperSpawns is null "
			"(GnollGeomancer.java:332)");
	}

	// aim for closest sapper, preferring living ones within 16 tiles
	int32_t closestSapperPos = -1;
	bool closestisAlive = false;
	for (std::size_t i = 0; i < sapperSpawns->size(); i++) {
		if ((*sapperSpawns)[i] == -1) continue;

		if (closestSapperPos == -1) {
			closestSapperPos = (*sapperSpawns)[i];
			for (const spd::Ref<Mob>& m : level.mobs) {
				if (isA(m.get(), kGnollSapper) &&
				    static_cast<GnollSapper&>(*m).spawnPos ==
					    closestSapperPos) {
					closestisAlive = true;
					break;
				}
			}
			continue;
		}

		bool sapperAlive = false;
		for (const spd::Ref<Mob>& m : level.mobs) {
			if (isA(m.get(), kGnollSapper) &&
			    static_cast<GnollSapper&>(*m).spawnPos ==
				    (*sapperSpawns)[i]) {
				sapperAlive = true;
				break;
			}
		}

		if ((sapperAlive && !closestisAlive &&
		     level.distance(pos, (*sapperSpawns)[i]) <= 16) ||
		    level.trueDistance(pos, (*sapperSpawns)[i]) <
			    level.trueDistance(pos, closestSapperPos)) {
			closestSapperPos = (*sapperSpawns)[i];
			closestisAlive = sapperAlive;
		}
	}

	int32_t dashPos = closestSapperPos;

	if (dashPos == -1) {
		return;
	}

	// if spawn pos is more than 12 tiles away, get as close as possible
	mechanics::Ballistica path(pos, dashPos,
	                           mechanics::Ballistica::STOP_TARGET);
	if (path.dist > 12) {
		dashPos = path.path.get(12);
	}

	if (Actor::findChar(dashPos) != nullptr ||
	    level.traps.get(dashPos) != nullptr) {
		std::vector<int32_t> candidates;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = dashPos + i;
			if (Actor::findChar(cell) == nullptr &&
			    level.traps.get(cell) == nullptr) {
				candidates.push_back(cell);
			}
		}
		if (!candidates.empty()) {
			const int32_t* const chosen = Random::element(candidates);
			dashPos = *chosen;
		}
	}

	for (std::size_t i = 0; i < sapperSpawns->size(); i++) {
		if ((*sapperSpawns)[i] == closestSapperPos) {
			(*sapperSpawns)[i] = -1;
		}
	}

	path = mechanics::Ballistica(pos, dashPos,
	                             mechanics::Ballistica::STOP_TARGET);

	std::vector<int32_t> cells;
	// Java: new ArrayList<>(path.subPath(0, path.dist)) -- subPath's end is
	// inclusive, so the collision cell itself is part of the carve.
	for (const int32_t cell : path.subPath(0, path.dist)) {
		cells.push_back(cell);
	}
	const std::vector<int32_t> spread1 = spreadDiamondAOE(cells);
	cells.insert(cells.end(), spread1.begin(), spread1.end());
	const std::vector<int32_t> spread2 = spreadDiamondAOE(cells);
	cells.insert(cells.end(), spread2.begin(), spread2.end());
	const std::vector<int32_t> spread3 = spreadDiamondAOE(cells);
	cells.insert(cells.end(), spread3.begin(), spread3.end());

	const std::vector<int32_t> exteriorCells = spreadDiamondAOE(cells);

	for (const int32_t i : cells) {
		const int32_t terrain = terrainAt(level, i,
		                                  "GnollGeomancer::carveRockAndDash()");
		if (terrain == levels::Terrain::WALL_DECO) {
			const spd::Ref<items::Item> gold =
				spd::makeRef<items::quest::DarkGold>();
			const spd::Ref<items::Heap> heap = level.drop(gold, i);
			if (heap == nullptr) {
				spd::throwJavaException(
					"NullPointerException",
					"GnollGeomancer::carveRockAndDash(): Level::drop "
					"returned null (GnollGeomancer.java:406)");
			}
			if (heap->sprite != nullptr) {
				// Java: ... .sprite.drop();
				heap->sprite->drop();
			}
			level.map[static_cast<std::size_t>(i)] =
				levels::Terrain::EMPTY_DECO;
		} else if (boolAt(level.solid, i,
		                  "GnollGeomancer::carveRockAndDash(): solid")) {
			if (Random::Int(3) == 0) {
				level.map[static_cast<std::size_t>(i)] =
					levels::Terrain::MINE_BOULDER;
			} else {
				level.map[static_cast<std::size_t>(i)] =
					levels::Terrain::EMPTY_DECO;
			}
		} else if (terrain == levels::Terrain::HIGH_GRASS ||
		           terrain == levels::Terrain::FURROWED_GRASS) {
			level.map[static_cast<std::size_t>(i)] = levels::Terrain::GRASS;
		}
		// SEAM: CellEmitter.get(i - width).start(ROCK particles) -- VFX.
	}

	for (const int32_t i : exteriorCells) {
		if (!boolAt(level.solid, i,
		            "GnollGeomancer::carveRockAndDash(): solid") &&
		    terrainAt(level, i, "GnollGeomancer::carveRockAndDash()") !=
			    levels::Terrain::EMPTY_SP &&
		    !level.adjacent(i, level.entrance()) &&
		    level.traps.get(i) == nullptr && level.plants.get(i) == nullptr &&
		    Actor::findChar(i) == nullptr) {
			level.map[static_cast<std::size_t>(i)] =
				levels::Terrain::MINE_BOULDER;
		}
	}
	if (boolAt(level.solid, dashPos,
	           "GnollGeomancer::carveRockAndDash(): solid")) {
		level.map[static_cast<std::size_t>(dashPos)] =
			levels::Terrain::EMPTY_DECO;
	}

	// we potentially update a lot of cells, so just reset properties
	level.buildFlagMaps();
	level.cleanWalls();
	scenes::GameScene::updateMap();
	// SEAM: GameScene.updateFog(); Dungeon.observe(); -- the first is a
	// rendering refresh, the second is a loud stub in this build.
	scenes::PixelScene::shake(3, 0.7f);

	const int32_t oldpos = pos;
	pos = dashPos;
	spend(Actor::TICK);
	abilityCooldown = 1;
	// SEAM: Actor.add(new Pushing(this, oldpos, pos)); -- the dash move is
	// already applied above; Pushing only animates it.

	if (closestisAlive) {
		GnollSapper* closest = nullptr;
		for (const spd::Ref<Mob>& m : level.mobs) {
			if (isA(m.get(), kGnollSapper) &&
			    static_cast<GnollSapper&>(*m).spawnPos ==
				    closestSapperPos) {
				closest = static_cast<GnollSapper*>(m.get());
				break;
			}
		}
		if (closest != nullptr) {
			const spd::Ref<Actor> guard = closest->getPartner();
			closest->linkPartner(this);

			// moves sapper and its guard toward geomancer if too far away
			if (level.distance(closest->pos, dashPos) > 3) {
				std::vector<int32_t> candidates;
				for (const int32_t i : PathFinder::NEIGHBOURS8) {
					const int32_t cell = dashPos + i;
					if (!boolAt(level.solid, cell,
					            "GnollGeomancer::carveRockAndDash()") &&
					    level.traps.get(cell) == nullptr &&
					    level.plants.get(cell) == nullptr &&
					    Actor::findChar(cell) == nullptr) {
						candidates.push_back(cell);
					}
				}

				if (!candidates.empty()) {
					const int32_t* const chosen =
						Random::element(candidates);
					const int32_t newSapperPos = *chosen;
					items::scrolls::ScrollOfTeleportation::appear(
						*closest, newSapperPos);
					closest->spawnPos = newSapperPos;
					removeFirst(candidates, newSapperPos);

					if (guard && isA(guard->asChar(), kGnollGuard) &&
					    !candidates.empty()) {
						GnollGuard& guardMob =
							static_cast<GnollGuard&>(*guard->asChar());
						const int32_t* const guardPos =
							Random::element(candidates);
						items::scrolls::ScrollOfTeleportation::appear(
							guardMob, *guardPos);
					}
				}
			}
		}
	}
	(void)oldpos;
}

// Java: private ArrayList<Integer> spreadDiamondAOE(
//         ArrayList<Integer> currentCells) (:487-497)
std::vector<int32_t> GnollGeomancer::spreadDiamondAOE(
	const std::vector<int32_t>& cells) {
	levels::Level& level = levelOrThrow("GnollGeomancer::spreadDiamondAOE()");
	std::vector<int32_t> spread;
	for (const int32_t i : cells) {
		for (const int32_t j : PathFinder::NEIGHBOURS4) {
			const int32_t cell = i + j;
			if (level.insideMap(cell) && !contains(spread, cell) &&
			    !contains(cells, cell)) {
				spread.push_back(cell);
			}
		}
	}
	return spread;
}

// Java: @Override public String description() (:499-514)
spd::String GnollGeomancer::description() {
	if (state == SLEEPING) {
		return messages::Messages::get(geomancerMessageClass(),
		                               "desc_sleeping");
	}
	// Java: String desc = super.description(); -- Mob::description() is a
	// loud refusal in the port; its Java body is exactly
	// Messages.get(this, "desc") (Mob.java:1187-1189), inlined here.
	spd::String desc =
		messages::Messages::get(geomancerMessageClass(), "desc");
	if (buff(kRockArmorName) != nullptr) {
		if (hasSapper()) {
			desc = desc + "\n\n" +
			       messages::Messages::get(geomancerMessageClass(),
			                               "desc_armor_sapper");
		} else {
			desc = desc + "\n\n" +
			       messages::Messages::get(geomancerMessageClass(),
			                               "desc_armor");
		}
	}
	return desc;
}

// Java: @Override public void die(Object cause) (:516-543)
void GnollGeomancer::die() {
	Mob::die();

	// Java: Blacksmith.Quest.beatBoss();
	npcs::Blacksmith::Quest::beatBoss();
	// Sample.INSTANCE.playDelayed(...); PixelScene.shake( 3, 0.7f );
	//       GameScene.bossSlain(); Music fade/end -- audio/UI.
	scenes::PixelScene::shake(3, 0.7f);

	levels::Level& level = levelOrThrow("GnollGeomancer::die()");
	for (int32_t i = 0; i < level.length(); i++) {
		if (terrainAt(level, i, "GnollGeomancer::die()") ==
			    levels::Terrain::MINE_BOULDER &&
		    level.trueDistance(i, pos) <= 6) {
			levels::Level::set(i, levels::Terrain::EMPTY_DECO);
			scenes::GameScene::updateMap(i);
			// SEAM: Splash.at(i, 0x555555, 15); -- VFX.
		}
	}
}

// Java: @Override public void beckon(int cell) (:545-552)
void GnollGeomancer::beckon(int32_t cell) {
	if (state == SLEEPING) {
		// do nothing
	} else {
		Mob::beckon(cell);
	}
}

// Java: private class Sleeping extends Mob.Sleeping (:554-560)
void GnollGeomancer::Sleeping::awaken(bool enemyInFOV) {
	(void)enemyInFOV;
	// do nothing, has special awakening rules
}

// Java: private class Hunting extends Mob.Hunting (:562-653)
bool GnollGeomancer::Hunting::act(bool enemyInFOV, bool justAlerted) {
	GnollGeomancer& self = geomancer_;
	if (!enemyInFOV) {
		// if we can't see our current target, try to find a new one
		self.enemy = nullptr;
		self.enemy = self.chooseEnemy();
		if (self.enemy != nullptr) {
			return act(true, justAlerted);
		}
		// wait if we can't
		self.spend(Actor::TICK);
		return true;
	}

	self.enemySeen = true;
	Char* const enemy = self.enemy;
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer$Hunting::act(): enemy is null "
			"(GnollGeomancer.java:582)");
	}
	levels::Level& level =
		levelOrThrow("GnollGeomancer$Hunting::act()");

	// use abilities more frequently on the enemy's initial approach or if
	// sapper is alive, but only if enemy isn't stunned
	if ((level.distance(self.pos, enemy->pos) > 2 || self.hasSapper()) &&
	    self.buff(kRockArmorName) != nullptr &&
	    enemy->buff(kParalysis) == nullptr) {
		self.abilityCooldown = static_cast<int32_t>(
			static_cast<float>(self.abilityCooldown) - 1.0f);
	}

	if (self.hasSapper()) {
		const spd::Ref<Actor> actor = Actor::findById(self.sapperID);
		if (!actor) {
			// hasSapper() guarantees a live GnollSapper.
			spd::throwJavaException(
				"NullPointerException",
				"GnollGeomancer$Hunting::act(): sapper is null "
				"(GnollGeomancer.java:589)");
		}
		static_cast<GnollSapper&>(*actor->asChar()).aggro(enemy);
	}

	// Java's post-decrement: the condition is the OLD value, and the field
	// is decremented even when the branch is not taken.
	const bool abilityReady = self.abilityCooldown-- <= 0;
	if (abilityReady) {
		bool targetNextToBarricade = false;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			const int32_t cell = enemy->pos + i;
			const int32_t terrain =
				terrainAt(level, cell, "GnollGeomancer$Hunting::act()");
			if (terrain == levels::Terrain::BARRICADE ||
			    terrain == levels::Terrain::ENTRANCE) {
				targetNextToBarricade = true;
				break;
			}
		}

		const int32_t hpBracket = self.HT / 3;
		if (hpBracket == 0) {
			spd::throwJavaException(
				"ArithmeticException",
				"GnollGeomancer$Hunting::act(): division by zero, HT is 0 "
				"(GnollGeomancer.java:607)");
		}
		int32_t curbracket = self.HP / hpBracket;
		if (curbracket == 3) curbracket--;

		std::optional<mechanics::Ballistica> aim =
			GnollGeomancer::prepRockThrowAttack(enemy, &self);
		if (aim.has_value() &&
		    (targetNextToBarricade || self.lastAbilityWasRockfall ||
		     Random::Int(2) == 0)) {
			self.lastAbilityWasRockfall = false;
			self.throwingRocksFromPos = std::vector<int32_t>{-1, -1, -1};
			if (!aim->collisionPos.has_value()) {
				spd::throwJavaException(
					"NullPointerException",
					"GnollGeomancer$Hunting::act(): collisionPos is null "
					"(GnollGeomancer.java:616)");
			}
			self.throwingRockToPos = *aim->collisionPos;

			const float delay = GameMath::gate(
				Actor::TICK,
				static_cast<float>(static_cast<int32_t>(
					std::ceil(static_cast<double>(enemy->cooldown())))),
				3.0f * Actor::TICK);

			// do up to 3 thrown rock attacks at once, depending on HP
			for (int32_t i = 0; i < 3 - curbracket; i++) {
				if (!aim.has_value()) break;
				if (!aim->sourcePos.has_value()) {
					spd::throwJavaException(
						"NullPointerException",
						"GnollGeomancer$Hunting::act(): sourcePos is null "
						"(GnollGeomancer.java:624)");
				}
				if (static_cast<std::size_t>(i) >=
				    self.throwingRocksFromPos->size()) {
					// Java's int[3] would throw AIOOBE for a negative
					// curbracket (i reaches 3).
					spd::throwJavaException(
						"ArrayIndexOutOfBoundsException",
						"GnollGeomancer$Hunting::act(): rock slot %d outside "
						"the 3-entry array (GnollGeomancer.java:624)",
						i);
				}
				(*self.throwingRocksFromPos)[static_cast<std::size_t>(i)] =
					*aim->sourcePos;
				if (!aim->collisionPos.has_value()) {
					spd::throwJavaException(
						"NullPointerException",
						"GnollGeomancer$Hunting::act(): collisionPos is null "
						"(GnollGeomancer.java:626)");
				}
				// Java (:626-629): the warn path from the rock's source to its
				// collision cell, one reticle per cell.
				const mechanics::Ballistica warnPath(
					*aim->sourcePos, *aim->collisionPos,
					mechanics::Ballistica::STOP_SOLID);
				for (const int32_t j : warnPath.subPath(0, warnPath.dist)) {
					scenes::GameScene::targetedCell(j, delay);
				}
				aim = GnollGeomancer::prepRockThrowAttack(enemy, &self);
			}

			if (Dungeon::hero) Dungeon::hero->interrupt();
			self.abilityCooldown = Random::NormalIntRange(3, 5);
			self.spend(delay);
			return true;
		}
		if (GnollGeomancer::prepRockFallAttack(
				enemy, &self, 6 - 2 * curbracket, true)) {
			self.lastAbilityWasRockfall = true;
			if (Dungeon::hero) Dungeon::hero->interrupt();
			self.spend(GameMath::gate(
				Actor::TICK,
				static_cast<float>(static_cast<int32_t>(
					std::ceil(static_cast<double>(enemy->cooldown())))),
				3.0f * Actor::TICK));
			self.abilityCooldown = Random::NormalIntRange(3, 5);
			return true;
		}
	}

	// does not perform regular attacks
	self.spend(Actor::TICK);
	return true;
}

// ---------------------------------------------------------------------------
// The static rock helpers (:657-834).
// ---------------------------------------------------------------------------

// Java: public static Ballistica prepRockThrowAttack( Char target,
//         Char source ) (:657-695)
std::optional<mechanics::Ballistica> GnollGeomancer::prepRockThrowAttack(
	Char* target, Char* source) {
	if (target == nullptr || source == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::prepRockThrowAttack(): target/source is null "
			"(GnollGeomancer.java:662)");
	}
	levels::Level& level =
		levelOrThrow("GnollGeomancer::prepRockThrowAttack()");

	std::vector<int32_t> candidateRocks;
	for (int32_t i = 0; i < level.length(); i++) {
		if (boolAt(source->fieldOfView, i,
		           "GnollGeomancer::prepRockThrowAttack(): fieldOfView") &&
		    terrainAt(level, i,
		              "GnollGeomancer::prepRockThrowAttack()") ==
			    levels::Terrain::MINE_BOULDER) {
			const mechanics::Ballistica b(
				i, target->pos, mechanics::Ballistica::PROJECTILE);
			if (b.collisionPos.has_value() &&
			    *b.collisionPos == target->pos) {
				candidateRocks.push_back(i);
			}
		}
	}

	// ignore rocks already being thrown
	for (const spd::Ref<Actor>& actor : Actor::chars()) {
		Char* const ch = actor->asChar();
		if (ch == nullptr) continue;
		if (isA(ch, kName)) {
			GnollGeomancer& geomancer = static_cast<GnollGeomancer&>(*ch);
			if (geomancer.throwingRocksFromPos.has_value()) {
				for (const int32_t i : *geomancer.throwingRocksFromPos) {
					removeFirst(candidateRocks, i);
				}
			}
		} else if (isA(ch, kGnollSapper)) {
			removeFirst(candidateRocks,
			            static_cast<GnollSapper&>(*ch).throwingRockFromPos);
		}
	}

	if (candidateRocks.empty()) {
		return std::nullopt;
	}

	// throw closest rock to enemy
	int32_t throwingFromPos = candidateRocks[0];
	for (const int32_t i : candidateRocks) {
		if (level.trueDistance(i, target->pos) <
		    level.trueDistance(throwingFromPos, target->pos)) {
			throwingFromPos = i;
		}
	}
	const int32_t throwingToPos = target->pos;

	return mechanics::Ballistica(throwingFromPos, throwingToPos,
	                             mechanics::Ballistica::PROJECTILE);
}

// Java: public static void doRockThrowAttack( Char source, int from, int to )
// (:700-762)
void GnollGeomancer::doRockThrowAttack(Char* source, int32_t from,
                                       int32_t to) {
	if (source == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::doRockThrowAttack(): source is null "
			"(GnollGeomancer.java:702)");
	}
	levels::Level& level =
		levelOrThrow("GnollGeomancer::doRockThrowAttack()");

	levels::Level::set(from, levels::Terrain::EMPTY);
	scenes::GameScene::updateMap(from);
	// SEAM: source.sprite.attack(from, callback); -- sprite VFX.

	const mechanics::Ballistica rockPath(
		from, to, mechanics::Ballistica::MAGIC_BOLT);

	// SEAM: Sample MISS sound and the MissileSprite; the callback body below
	// is run inline instead (the DM300::dropRocks precedent).
	rocksInFlight++;

	if (!rockPath.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::doRockThrowAttack(): collisionPos is null "
			"(GnollGeomancer.java:719)");
	}
	const int32_t collision = *rockPath.collisionPos;
	// SEAM: Splash.at(collision, 0x555555, 15); Sample ROCKS.

	Char* const ch = Actor::findChar(collision);
	if (ch == Dungeon::heroChar()) {
		scenes::PixelScene::shake(3, 0.7f);
	} else {
		scenes::PixelScene::shake(0.5f, 0.5f);
	}

	if (ch != nullptr && !isA(ch, kName)) {
		ch->damage(Random::NormalIntRange(6, 12),
		           Char::DamageSource(kBoulderName));

		if (ch == Dungeon::heroChar()) {
			if (Statistics::questScores.size() < 3) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"GnollGeomancer::doRockThrowAttack(): questScores "
					"length %d",
					static_cast<int>(Statistics::questScores.size()));
			}
			Statistics::questScores[2] -= 100;
		}

		if (ch->isAlive()) {
			buffs::Buff::prolong<buffs::Paralysis>(
				charRef(*ch, "GnollGeomancer::doRockThrowAttack()"),
				kParalysis, isA(ch, kGnollGuard) ? 10.0f : 3.0f);
		} else if (!ch->isAlive() && ch == Dungeon::heroChar()) {
			// Java: Badges.validateDeathFromEnemyMagic();
			//       Dungeon.fail( source.getClass() );
			//       GLog.n( Messages.get( GnollGeomancer.class, "rock_kill" ) );
			Badges::validateDeathFromEnemyMagic();
			Dungeon::fail(spd::findClass(source->javaClassName()));
			utils::GLog::n(
				messages::Messages::get(geomancerMessageClass(), "rock_kill"));
		}

		if (std::find(knockedChars.begin(), knockedChars.end(), ch) ==
			    knockedChars.end() &&
		    rockPath.path.size() > rockPath.dist + 1) {
			const mechanics::Ballistica trajectory(
				ch->pos, rockPath.path.get(rockPath.dist + 1),
				mechanics::Ballistica::MAGIC_BOLT);
			items::wands::WandOfBlastWave::throwChar(
				*ch, trajectory, 1, false, false, source);
			knockedChars.push_back(ch);
		}
	} else if (ch == nullptr) {
		level.pressCell(collision);
	}

	rocksInFlight--;
	if (rocksInFlight <= 0) {
		rocksInFlight = 0;
		// SEAM: source.next(); -- Java runs it when the last missile's
		// animation callback lands. The port is synchronous and the mob has
		// already spent its delay, so scheduling it again here would let it
		// act twice in one turn.
		knockedChars.clear();
	}
}

// Java: public static boolean prepRockFallAttack( Char target, Char source,
//         int range, boolean avoidBarricades ) (:771-834)
bool GnollGeomancer::prepRockFallAttack(Char* target, Char* source,
                                       int32_t range,
                                       bool avoidBarricades) {
	if (target == nullptr || source == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer::prepRockFallAttack(): target/source is null "
			"(GnollGeomancer.java:772)");
	}
	levels::Level& level =
		levelOrThrow("GnollGeomancer::prepRockFallAttack()");
	const int32_t rockCenter = target->pos;

	int32_t safeCell;
	do {
		safeCell =
			rockCenter +
			PathFinder::NEIGHBOURS8[static_cast<std::size_t>(Random::Int(8))];
	} while (safeCell == source->pos ||
	         (boolAt(level.solid, safeCell,
	                 "GnollGeomancer::prepRockFallAttack()") &&
	          Random::Int(5) != 0) ||
	         (level.traps.containsKey(safeCell) && Random::Int(5) != 0));

	std::vector<int32_t> rockCells;

	const int32_t start = rockCenter - level.width() * range - range;
	for (int32_t y = 0; y < 1 + 2 * range; y++) {
		int32_t p = start + level.width() * y;
		for (int32_t x = 0; x < 1 + 2 * range; x++) {
			if (!level.insideMap(p)) {
				p++;
				continue;
			}
			if (avoidBarricades) {
				bool barricade = false;
				for (const int32_t j : PathFinder::NEIGHBOURS9) {
					const int32_t terrain =
						terrainAt(level, p + j,
						          "GnollGeomancer::prepRockFallAttack()");
					if (terrain == levels::Terrain::BARRICADE ||
					    terrain == levels::Terrain::ENTRANCE) {
						barricade = true;
					}
				}
				if (barricade) {
					p++;
					continue;
				}
			}
			// add rock cell to p, if it is not solid, isn't the safecell, and
			// isn't where geomancer is standing
			if (!boolAt(level.solid, p,
			            "GnollGeomancer::prepRockFallAttack()") &&
			    p != safeCell &&
			    !isA(Actor::findChar(p), kName) &&
			    !(isA(source, kName) &&
			      isA(Actor::findChar(p), kGnollSapper)) &&
			    Random::Int(1 + level.distance(rockCenter, p) / 2) == 0) {
				rockCells.push_back(p);
			}
			p++;
		}
	}

	// don't want to overly punish players with slow move or attack speed
	const float delay = GameMath::gate(
		Actor::TICK,
		static_cast<float>(static_cast<int32_t>(
			std::ceil(static_cast<double>(target->cooldown())))),
		3.0f * Actor::TICK);
	for (const int32_t i : rockCells) {
		// Java: GameScene.targetedCell(i, delay); (:820)
		scenes::GameScene::targetedCell(i, delay);
	}

	buffs::Buff::append<GnollRockFall>(
		charRef(*source, "GnollGeomancer::prepRockFallAttack()"),
		kRockFallName, delay)
		->setRockPositions(rockCells);

	// SEAM: source.sprite.attack(target.pos, callback); -- sprite VFX.

	return true;
}

// ---------------------------------------------------------------------------
// Save (:877-916).
// ---------------------------------------------------------------------------

// Java: @Override public void storeInBundle(Bundle bundle) (:877-894)
void GnollGeomancer::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(HITS, hits);

	bundle.putInt(ABILITY_COOLDOWN, abilityCooldown);
	bundle.putBool(LAST_ABILITY_WAS_ROCKFALL, lastAbilityWasRockfall);

	if (throwingRocksFromPos.has_value()) {
		const std::vector<int> cells(throwingRocksFromPos->begin(),
		                            throwingRocksFromPos->end());
		bundle.putIntArray(ROCK_FROM_POS, cells);
	}
	bundle.putInt(ROCK_TO_POS, throwingRockToPos);

	bundle.putInt(SAPPER_ID, sapperID);
	if (sapperSpawns.has_value()) {
		const std::vector<int> cells(sapperSpawns->begin(),
		                            sapperSpawns->end());
		bundle.putIntArray(SAPPER_SPAWNS, cells);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:896-916)
void GnollGeomancer::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	hits = bundle.getInt(HITS);
	abilityCooldown = bundle.getInt(ABILITY_COOLDOWN);
	lastAbilityWasRockfall = bundle.getBoolean(LAST_ABILITY_WAS_ROCKFALL);

	if (bundle.contains(ROCK_FROM_POS)) {
		const std::vector<int> cells = bundle.getIntArray(ROCK_FROM_POS);
		throwingRocksFromPos =
			std::vector<int32_t>(cells.begin(), cells.end());
	}
	throwingRockToPos = bundle.getInt(ROCK_TO_POS);

	sapperID = bundle.getInt(SAPPER_ID);
	if (bundle.contains(SAPPER_SPAWNS)) {
		const std::vector<int> cells = bundle.getIntArray(SAPPER_SPAWNS);
		sapperSpawns = std::vector<int32_t>(cells.begin(), cells.end());
	}

	if (hits >= 3) {
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(
				std::static_pointer_cast<Mob>(shared_from_this()));
		}
	}
}

// ---------------------------------------------------------------------------
// Nested classes.
// ---------------------------------------------------------------------------

// Java: public static class Boulder extends Item (:764-768)
GnollGeomancer::Boulder::Boulder() {
	image_ = spd::game::com::shatteredpixel::shatteredpixeldungeon::sprites::ItemSpriteSheet::GEO_BOULDER;
}

const char* GnollGeomancer::Boulder::javaClassName() const {
	return kBoulderName;
}

bool GnollGeomancer::Boulder::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kBoulderName) == 0 ||
	       items::Item::isInstanceOf(javaClassName);
}

const messages::MessageClass* GnollGeomancer::Boulder::messageClass() const {
	static const messages::MessageClass kChain{
		kBoulderName, items::Item::messageClass()};
	return &kChain;
}

// Java: public static class GnollRockFall extends DelayedRockFall (:836-862)
void GnollGeomancer::GnollRockFall::affectChar(Char* ch) {
	if (ch == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGeomancer$GnollRockFall::affectChar(): ch is null "
			"(GnollGeomancer.java:840)");
	}
	ch->damage(Random::NormalIntRange(6, 12), Char::DamageSource(*this));
	if (ch == Dungeon::heroChar()) {
		if (Statistics::questScores.size() < 3) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"GnollGeomancer$GnollRockFall::affectChar(): questScores "
				"length %d",
				static_cast<int>(Statistics::questScores.size()));
		}
		Statistics::questScores[2] -= 100;
	}
	if (ch->isAlive()) {
		buffs::Buff::prolong<buffs::Paralysis>(
			charRef(*ch, "GnollGeomancer$GnollRockFall::affectChar()"),
			kParalysis, isA(ch, kGnollGuard) ? 10.0f : 3.0f);
	} else if (ch == Dungeon::heroChar()) {
		// Java: Dungeon.fail( target );
		//       GLog.n( Messages.get( GnollGeomancer.class, "rockfall_kill" ) );
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"GnollGeomancer$GnollRockFall::affectChar(): target is null "
				"(Java NPEs at Dungeon.fail, GnollGeomancer.java:847)");
		}
		Dungeon::fail(spd::findClass(target->javaClassName()));
		utils::GLog::n(messages::Messages::get(geomancerMessageClass(),
		                                      "rockfall_kill"));
	}
}

void GnollGeomancer::GnollRockFall::affectCell(int32_t cell) {
	levels::Level& level =
		levelOrThrow("GnollGeomancer$GnollRockFall::affectCell()");
	if (terrainAt(level, cell,
	              "GnollGeomancer$GnollRockFall::affectCell()") !=
		    levels::Terrain::EMPTY_SP &&
	    !level.adjacent(cell, level.entrance()) && Random::Int(3) == 0) {
		levels::Level::set(cell, levels::Terrain::MINE_BOULDER);
		scenes::GameScene::updateMap(cell);
	}
}

const char* GnollGeomancer::GnollRockFall::javaClassName() const {
	return kRockFallName;
}

bool GnollGeomancer::GnollRockFall::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRockFallName) == 0 ||
	       DelayedRockFall::isInstanceOf(javaClassName);
}

const messages::MessageClass*
GnollGeomancer::GnollRockFall::messageClass() const {
	static const messages::MessageClass kChain{
		kRockFallName, DelayedRockFall::messageClass()};
	return &kChain;
}

// Java: public static class RockArmor extends ShieldBuff (:864)
const char* GnollGeomancer::RockArmor::javaClassName() const {
	return kRockArmorName;
}

bool GnollGeomancer::RockArmor::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kRockArmorName) == 0 ||
	       buffs::ShieldBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* GnollGeomancer::RockArmor::messageClass() const {
	static const messages::MessageClass kChain{
		kRockArmorName, buffs::ShieldBuff::messageClass()};
	return &kChain;
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
