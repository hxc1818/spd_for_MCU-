// SPD-MCU -- port of ...mobs.quest.vault.VaultShaman. See VaultShaman.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/quest/vault/VaultShaman.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Hex.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Vulnerable.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Weakness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/DwarfToken.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {
namespace quest {
namespace vault {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultShaman";

// The buffs the Java body names: Buff::prolong takes the dotted class name in
// the registry-based port.
const char* const kWeakness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Weakness";
const char* const kVulnerable =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Vulnerable";
const char* const kHex =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";

// Java: public static final String TYPE = "type"; (:94)
const char* const TYPE = "type";

// The three debuff buffs are named here only as strings (Buff::prolong takes
// the dotted name) and through their compile-time DURATION, so this TU would
// otherwise reference no out-of-line symbol of theirs. A static library then
// drops Weakness.cpp.obj / Vulnerable.cpp.obj / Hex.cpp.obj and their
// SPD_REGISTER_CLASS initializers never run, which is exactly the
// ClassNotFoundException the registry lookup throws. These never-called thunks
// supply the missing references: constructing the buff names its constructor.
// The volatile reads in debuff() stop the optimiser from discarding them
// (Shaman.cpp's identical anchors).
spd::Ref<buffs::Weakness> (*volatile const kLinkWeakness)() = []() {
	return spd::makeRef<buffs::Weakness>();
};
spd::Ref<buffs::Vulnerable> (*volatile const kLinkVulnerable)() = []() {
	return spd::makeRef<buffs::Vulnerable>();
};
spd::Ref<buffs::Hex> (*volatile const kLinkHex)() = []() {
	return spd::makeRef<buffs::Hex>();
};

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A null enemy is
// Java's null target (the factory in Buff.h refuses it with a
// NullPointerException, exactly where Java NPE'd); a char without a shared
// owner cannot yield a Ref, so refuse first -- the Elemental.cpp convention.
spd::Ref<Char> refOf(Char* ch) {
	if (ch == nullptr) {
		return spd::Ref<Char>();
	}
	if (ch->weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"VaultShaman::debuff: %s has no shared owner, so Buff::prolong "
			"cannot take a Ref<Char> (VaultShaman.java:71/74/77)",
			ch->javaClassName());
	}
	return ch->shared_from_this();
}

}  // namespace

// Java's instance initializer (:38-48), then the `type` field initializer
// (:65) -- Java runs initializer blocks and field initializers in textual
// order, so the Random.Int(5) draw happens last.
VaultShaman::VaultShaman() {
	activateSteathGameplayBehaviour();
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.ShamanSprite$Vault";

	defenseSkill_ = 18;

	maxLvl = 30;
	EXP = 0;
	// Java's single Object loot is overwritten by this assignment; the
	// port's two typed slots must not both stay set (Mob::createLoot).
	lootCategory.reset();
	loot = "com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken";
	lootChance_ = 1.0f;

	type = Random::Int(5);
}

const char* VaultShaman::javaClassName() const {
	return kName;
}

// Java: return 25; (:52)
int32_t VaultShaman::attackSkill(Char* target) {
	(void)target;
	return 25;
}

// Java: return 1; (:57)
float VaultShaman::lootChance() {
	return 1.0f;
}

// Java: return new DwarfToken(); (:62)
spd::Ref<items::Item> VaultShaman::createLoot() {
	return spd::makeRef<items::quest::DwarfToken>();
}

// Java: @Override protected void debuff( Char enemy ) (:67-80)
//   switch (type){
//       case 0: case 1: Buff.prolong(enemy, Weakness.class, Weakness.DURATION);
//                       break;
//       case 2: case 3: Buff.prolong(enemy, Vulnerable.class,
//                                    Vulnerable.DURATION); break;
//       case 4: Buff.prolong(enemy, Hex.class, Hex.DURATION); break;
//   }
void VaultShaman::debuff(Char* enemy) {
	switch (type) {
		case 0:
		case 1:
			buffs::Buff::prolong<buffs::Weakness>(refOf(enemy), kWeakness,
			                                     buffs::Weakness::DURATION);
			// Linker anchor, not a call: see kLinkWeakness.
			(void)kLinkWeakness;
			break;
		case 2:
		case 3:
			buffs::Buff::prolong<buffs::Vulnerable>(
				refOf(enemy), kVulnerable, buffs::Vulnerable::DURATION);
			// Linker anchor, not a call: see kLinkVulnerable.
			(void)kLinkVulnerable;
			break;
		case 4:
			buffs::Buff::prolong<buffs::Hex>(refOf(enemy), kHex,
			                                 buffs::Hex::DURATION);
			// Linker anchor, not a call: see kLinkHex.
			(void)kLinkHex;
			break;
		default:
			// Java's switch has no default: an out-of-range `type` (only
			// possible through a corrupt save) applies nothing.
			break;
	}
}

// Java: return Random.NormalIntRange( 5, 25 ); (:85)
int32_t VaultShaman::damageRoll() {
	return Random::NormalIntRange(5, 25);
}

// Java: return super.drRoll() + 5; (:91)
// The two calls are sequenced explicitly: Shaman::drRoll draws from Random and
// C++ does not order the operands of `+`, while Java evaluates left to right.
int32_t VaultShaman::drRoll() {
	const int32_t base = Shaman::drRoll();
	return base + 5;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:96-100)
//   super.storeInBundle(bundle);
//   bundle.put(TYPE, type);
void VaultShaman::storeInBundle(spd::Bundle& bundle) const {
	// Shaman does not override it, so this is Mob's save, exactly Java's
	// super.storeInBundle.
	Shaman::storeInBundle(bundle);
	bundle.putInt(TYPE, type);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:102-106)
//   super.restoreFromBundle(bundle);
//   type = bundle.getInt(TYPE);
void VaultShaman::restoreFromBundle(spd::Bundle& bundle) {
	Shaman::restoreFromBundle(bundle);
	type = bundle.getInt(TYPE);
}

namespace {

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegisteredVaultShaman = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.quest.vault."
	"VaultShaman",
	VaultShaman);

}  // namespace

}  // namespace vault
}  // namespace quest
}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
