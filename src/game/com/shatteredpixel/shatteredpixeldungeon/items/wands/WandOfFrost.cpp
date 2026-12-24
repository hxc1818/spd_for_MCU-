// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfFrost (SPN v4.0.3), implementation. WandOfFrost.h owns the port's
// scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfFrost.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Fire.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace wands {

using items::unportedMethod;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost";
const char* const kFrostProcName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands."
	"WandOfFrost$FrostProc";
const char* const kFireName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Fire";
const char* const kChillName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kFrostName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";

// Static-archive linkage anchors: each class below is named only through a
// dotted string plus a template/registry call, so a static library could drop
// its object file and its SPD_REGISTER_CLASS initializer. The volatile reads
// in the callers keep these never-called thunks.
spd::Ref<actors::blobs::Fire> (*volatile const kLinkFire)() =
	[]() { return spd::makeRef<actors::blobs::Fire>(); };
spd::Ref<actors::buffs::Chill> (*volatile const kLinkChill)() =
	[]() { return spd::makeRef<actors::buffs::Chill>(); };
spd::Ref<actors::buffs::Frost> (*volatile const kLinkFrost)() =
	[]() { return spd::makeRef<actors::buffs::Frost>(); };

// Java dereferences Dungeon.level directly (heaps/blobs/water): a null level
// is its NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one, so refuse first (WandOfTransfusion).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfFrost: %s has no shared owner, so Buff::affect cannot "
			"take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

const spd::Class* requireClass(const char* name, const char* where) {
	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		spd::throwJavaException("IllegalStateException",
		                        "%s: %s is not registered", where, name);
	}
	return cls;
}

}  // namespace

// Java (:46-48): the initializer only sets an unported asset id.
WandOfFrost::WandOfFrost() {
	image_ = sprites::ItemSpriteSheet::WAND_FROST;
}

// Java (:50-52).
int WandOfFrost::min(int32_t lvl) {
	return 2 + lvl;
}

// Java (:54-56).
int WandOfFrost::max(int32_t lvl) {
	return 8 + 5 * lvl;
}

// Java (:58-110). Base seam -- see the header.
// Java (:58-110), the full body.
void WandOfFrost::onZap(const mechanics::Ballistica& bolt) {
	if (!bolt.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFrost::onZap: Ballistica.collisionPos is null");
	}
	const int32_t cell = *bolt.collisionPos;
	levels::Level& level = requireLevel("WandOfFrost::onZap");

	// Java: Heap heap = Dungeon.level.heaps.get(bolt.collisionPos);
	//       if (heap != null) heap.freeze();
	if (level.heaps.containsKey(cell)) {
		level.heaps.get(cell)->freeze();
	}

	// Java: Fire fire = (Fire) Dungeon.level.blobs.get(Fire.class);
	//       if (fire != null && fire.volume > 0) fire.clear(collisionPos);
	const spd::Ref<actors::blobs::Blob> fire =
		level.blobs.get(requireClass(kFireName, "WandOfFrost::onZap"));
	if (fire != nullptr && fire->volume > 0) {
		fire->clear(cell);
	}

	// Java: MagicalFireRoom.EternalFire eternalFire = ...
	//       if (eternalFire != null && eternalFire.volume > 0) { ... }
	// MagicalFireRoom is not ported, so no EternalFire instance can exist in
	// this build; nothing to clear (the branch is kept in spirit once the
	// room lands).

	actors::Char* const ch = actors::Actor::findChar(cell);
	if (ch != nullptr) {

		int32_t damage = damageRoll();

		if (ch->buff(kFrostName) != nullptr) {
			return;  // do nothing, can't affect a frozen target
		}

		const spd::Ref<actors::buffs::Buff> chill = ch->buff(kChillName);
		if (chill != nullptr) {
			// 6.67% less damage per turn of chill remaining, to a max of
			// 10 turns (50% dmg).
			const float chillTurns =
				spd::Math::min(10.0f, chill->cooldown());
			damage = chillScaledDamage(damage, chillTurns);
		} else {
			// Java: ch.sprite.burst(0xFF99CCFF, buffedLvl()/2 + 2);
			// -- unported visual (the headless sprite is null).
		}

		wandProc(*ch, chargesPerCast());
		ch->damage(damage, actors::Char::DamageSource(kName));
		// Java: Sample.INSTANCE.play(Assets.Sounds.HIT_MAGIC, ...);
		// -- audio, not ported.

		if (ch->isAlive()) {
			actors::buffs::Buff::affect<actors::buffs::Chill>(
				refOf(*ch), kChillName,
				chillDuration(flagAt(level.water, ch->pos,
				                     "WandOfFrost::onZap(water)")));
		}
	} else {
		level.pressCell(cell);
	}

	// Linker anchors, not calls: see the thunks above.
	(void)kLinkFire;
	(void)kLinkChill;
	(void)kLinkFrost;
}

// Java (:89-93), extracted for the tests.
int32_t WandOfFrost::chillScaledDamage(int32_t damage, float chillTurns) {
	return static_cast<int32_t>(spd::Math::round(
		static_cast<double>(damage) *
		spd::Math::pow(static_cast<double>(0.9333f),
		               static_cast<double>(chillTurns))));
}

// Java (:101-106), extracted for the tests.
float WandOfFrost::chillDuration(bool onWater) {
	return (onWater ? 4.0f : 2.0f) + static_cast<float>(buffedLvl());
}

// Java (:112-115).
spd::String WandOfFrost::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(2 + level));
}

// Java (:127-154).
void WandOfFrost::onHit(actors::Char* attacker,
                        actors::Char* defender, int32_t damage) {
	(void)damage;
	if (attacker == nullptr || defender == nullptr) {
		// Java NPEs at defender.buff / attacker.id; callers (MagesStaff)
		// never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFrost::onHit: %s is null (WandOfFrost.java:129)",
			attacker == nullptr ? "attacker" : "defender");
	}

	const spd::Ref<actors::buffs::Buff> chill = defender->buff(kChillName);
	if (chill != nullptr) {

		// 1/9 at 2 turns of chill, scaling to 9/9 at 10 turns.
		float procChance =
			static_cast<float>(static_cast<int32_t>(
				spd::Math::floor(chill->cooldown())) -
			                   1) /
			9.0f;
		procChance *= procChanceMultiplier(*attacker);

		if (com::watabou::utils::Random::Float() < procChance) {

			const float powerMulti = spd::Math::max(1.0f, procChance);

			// Need to delay this through an actor so that the freezing isn't
			// broken by taking damage from the staff hit. Java attaches its
			// anonymous FlavourBuff here; FrostProc is the named port.
			const spd::Ref<FrostProc> proc = spd::makeRef<FrostProc>();
			proc->powerMulti = powerMulti;
			proc->attachTo(*defender);
		}
	}

	// Linker anchors, not calls: see the thunks above.
	(void)kLinkChill;
	(void)kLinkFrost;
}

// Java (:118-125).
void WandOfFrost::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::FROST, bolt, callback, Assets::Sounds::ZAP);
}

// Java (:157-166).
void WandOfFrost::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0x88CCFF);
	particle.am = 0.6f;
	particle.setLifespan(2.0f);
	const float angle = watabou::utils::Random::Float(
		watabou::utils::PointF::PI2);
	particle.speed.polar(angle, 2.0f);
	particle.acc.set(0.0f, 1.0f);
	particle.setSize(0.0f, 1.5f);
	particle.radiateXY(watabou::utils::Random::Float(1.0f));
}

// ---------------------------------------------------------------------------
// FrostProc (:142-151)
// ---------------------------------------------------------------------------

// Java's instance initializer: { actPriority = VFX_PRIO; }.
WandOfFrost::FrostProc::FrostProc() {
	actPriority_ = actors::Actor::VFX_PRIO;
}

// Java (:147-150).
bool WandOfFrost::FrostProc::act() {
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"WandOfFrost$FrostProc::act: target is null (Java NPE'd at "
			"target.name(), Frost.java:57)");
	}
	actors::buffs::Buff::affect<actors::buffs::Frost>(
		refOf(*target), kFrostName,
		static_cast<float>(spd::Math::round(
			actors::buffs::Frost::DURATION * powerMulti)));
	return actors::buffs::FlavourBuff::act();
}

const char* WandOfFrost::FrostProc::javaClassName() const {
	return kFrostProcName;
}

bool WandOfFrost::FrostProc::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kFrostProcName) == 0 ||
	       actors::buffs::FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* WandOfFrost::FrostProc::messageClass() const {
	static const messages::MessageClass kChain{
		kFrostProcName, actors::buffs::FlavourBuff::messageClass()};
	return &kChain;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfFrost::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfFrost::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfFrost::messageClass() const {
	return staticMessageClass();
}

bool WandOfFrost::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredWandOfFrost = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfFrost",
	WandOfFrost);

// FrostProc is deliberately NOT registered: it stands in for Java's
// anonymous FlavourBuff, which Java's own Bundle cannot restore either (an
// anonymous inner class has no no-arg constructor). It lives one actor turn
// and carries no saved state.

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
