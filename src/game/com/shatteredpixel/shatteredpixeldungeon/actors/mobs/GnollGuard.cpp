// SPD-MCU -- port of ...actors.mobs.GnollGuard. See GnollGuard.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollGuard.h"

#include <cstdint>
#include <cstring>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GnollSapper.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard";

// Java: private static final String SAPPER_ID = "sapper_id"; (:139)
const char* const SAPPER_ID = "sapper_id";

// Java: loot = Spear.class; (:46) -- Spear is unported, so only the name.
const char* const kSpear =
	"com.shatteredpixel.shatteredpixeldungeon.items.weapon.melee.Spear";
const char* const kGnollSapper =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollSapper";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.GnollGuard",
	GnollGuard);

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

const messages::MessageClass* gnollGuardMessageClass() {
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
	static const messages::MessageClass kGuardClass{kName, &kMobClass};
	return &kGuardClass;
}

}  // namespace

// Java's instance initializer (:37-50).
GnollGuard::GnollGuard() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.GnollGuardSprite";

	HP = HT = 35;
	defenseSkill_ = 15;

	EXP = 7;
	maxLvl = -2;

	loot = kSpear;
	lootChance_ = 0.1f;

	WANDERING = spd::makeRef<Wandering>(*this);
}

const char* GnollGuard::javaClassName() const {
	return kName;
}

// Java: public void linkSapper( GnollSapper sapper) (:54-59)
void GnollGuard::linkSapper(GnollSapper* sapper) {
	if (sapper == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGuard::linkSapper(): sapper is null (GnollGuard.java:55)");
	}
	sapperID = sapper->id();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		unportedMethod("GnollGuard::linkSapper()",
		               "GnollGuardSprite::setupArmor (GnollGuard.java:57)");
	}
}

// Java: public boolean hasSapper() (:61-65)
bool GnollGuard::hasSapper() {
	if (sapperID == -1) return false;
	const spd::Ref<Actor> actor = Actor::findById(sapperID);
	if (!actor) return false;
	Char* const ch = actor->asChar();
	// instanceof GnollSapper: exact name is the -fno-rtti identity, and
	// GnollSapper has no subclasses in the Java tree.
	return ch != nullptr &&
	       std::strcmp(ch->javaClassName(), kGnollSapper) == 0 &&
	       ch->isAlive();
}

// Java: public void loseSapper() (:67-74)
void GnollGuard::loseSapper() {
	if (sapperID != -1) {
		sapperID = -1;
		if (static_cast<Char&>(*this).sprite != nullptr) {
			unportedMethod("GnollGuard::loseSapper()",
			               "GnollGuardSprite::loseArmor (GnollGuard.java:71)");
		}
	}
}

// Java: @Override public void damage(int dmg, Object src) (:76-80)
void GnollGuard::damage(int32_t dmg, const Char::DamageSource& src) {
	if (hasSapper()) dmg /= 4;
	Mob::damage(dmg, src);
}

// Java: @Override public int incomingDOT() (:82-92).
// C++ SHADOW of the non-virtual Char::incomingDOT.
int32_t GnollGuard::incomingDOT() {
	if (!needsIncomingDOTUpdate) {
		return cachedIncomingDOT;
	}
	int32_t dot = Char::incomingDOT();
	if (hasSapper()) dot /= 4;
	cachedIncomingDOT = dot;
	return cachedIncomingDOT;
}

// Java: @Override public int damageRoll() (:94-101)
int32_t GnollGuard::damageRoll() {
	if (enemy != nullptr &&
	    !levelOrThrow("GnollGuard::damageRoll()").adjacent(pos, enemy->pos)) {
		return Random::NormalIntRange(16, 22);
	}
	return Random::NormalIntRange(6, 12);
}

// Java: @Override public int attackProc(Char enemy, int damage) (:103-110)
int32_t GnollGuard::attackProc(Char* enemy, int32_t damage) {
	const int32_t dmg = Mob::attackProc(enemy, damage);
	if (enemy == Dungeon::heroChar() &&
	    !levelOrThrow("GnollGuard::attackProc()").adjacent(pos, enemy->pos) &&
	    dmg > 12) {
		// SEAM: GLog.n(Messages.get(this, "spear_warn")); -- notification
		// text, no game-state effect.
	}
	return dmg;
}

// Java: @Override public int attackSkill( Char target ) (:112-115) -- 20.
int32_t GnollGuard::attackSkill(Char* target) {
	(void)target;
	return 20;
}

// Java: @Override public int drRoll() (:117-120)
// Sequenced explicitly: both calls draw from Random and C++ does not order the
// operands of `+`, while Java evaluates left to right.
int32_t GnollGuard::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 6);
}

// Java: @Override protected boolean canAttack( Char enemy ) (:122-128)
bool GnollGuard::canAttack(Char* enemy) {
	if (enemy == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGuard::canAttack(): enemy is null (GnollGuard.java:125)");
	}
	levels::Level& level = levelOrThrow("GnollGuard::canAttack()");
	if (level.distance(enemy->pos, pos) > 2) return false;

	const mechanics::Ballistica forward(
		pos, enemy->pos, mechanics::Ballistica::PROJECTILE);
	if (!forward.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGuard::canAttack(): collisionPos is null "
			"(GnollGuard.java:126)");
	}
	if (*forward.collisionPos != enemy->pos) return false;

	const mechanics::Ballistica backward(
		enemy->pos, pos, mechanics::Ballistica::PROJECTILE);
	if (!backward.collisionPos.has_value()) {
		spd::throwJavaException(
			"NullPointerException",
			"GnollGuard::canAttack(): collisionPos is null "
			"(GnollGuard.java:127)");
	}
	return *backward.collisionPos == pos;
}

// Java: @Override public String description() (:130-137)
spd::String GnollGuard::description() {
	// Java: super.description() -- Mob::description() is a loud refusal in
	// the port; its Java body is exactly Messages.get(this, "desc"), inlined.
	const spd::String base =
		messages::Messages::get(gnollGuardMessageClass(), "desc");
	if (hasSapper()) {
		return base + "\n\n" +
		       messages::Messages::get(gnollGuardMessageClass(),
		                               "desc_armor");
	}
	return base;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:141-145)
void GnollGuard::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	bundle.putInt(SAPPER_ID, sapperID);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:147-151)
void GnollGuard::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);
	sapperID = bundle.getInt(SAPPER_ID);
}

// Java: public class Wandering extends Mob.Wandering (:153-162)
int32_t GnollGuard::Wandering::randomDestination() {
	if (guard_.hasSapper()) {
		const spd::Ref<Actor> sapper = Actor::findById(guard_.sapperID);
		if (!sapper) {
			// hasSapper() guarantees it exists.
			spd::throwJavaException(
				"NullPointerException",
				"GnollGuard$Wandering::randomDestination(): sapper is null "
				"(GnollGuard.java:157)");
		}
		return sapper->charPos();
	}
	return Mob::Wandering::randomDestination();
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
