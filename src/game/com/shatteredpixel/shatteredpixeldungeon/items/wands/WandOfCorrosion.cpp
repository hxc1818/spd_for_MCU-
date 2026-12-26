// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfCorrosion (SPN v4.0.3), implementation. WandOfCorrosion.h owns the
// port's scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfCorrosion.h"

#include <cstring>
#include <memory>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/CorrosiveGas.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Ooze.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/DwarfKing.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/MagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/ColorMath.h"
#include "game/com/watabou/utils/PathFinder.h"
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
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion";
const char* const kCorrosiveGasName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.CorrosiveGas";
const char* const kOozeName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Ooze";
const char* const kDwarfKingName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.DwarfKing";

// Static-archive linkage anchors (the port's mandatory rule): each class
// below is named only through a dotted string plus a template/registry call,
// so a static library could drop its object file and its SPD_REGISTER_CLASS
// initializer. Constructing one in a never-called thunk names the constructor
// and vtable; the volatile read in the caller keeps it.
spd::Ref<actors::blobs::CorrosiveGas> (*volatile const kLinkCorrosiveGas)() =
	[]() { return spd::makeRef<actors::blobs::CorrosiveGas>(); };
spd::Ref<actors::buffs::Ooze> (*volatile const kLinkOoze)() =
	[]() { return spd::makeRef<actors::buffs::Ooze>(); };
spd::Ref<actors::mobs::DwarfKing> (*volatile const kLinkDwarfKing)() =
	[]() { return spd::makeRef<actors::mobs::DwarfKing>(); };

// Java dereferences Dungeon.level directly (pressCell): a null level is its
// NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Buff::affect takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one (shared_from_this would terminate), so refuse
// first -- the WandOfTransfusion convention.
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfCorrosion: %s has no shared owner, so Buff::affect "
			"cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

// The registry entry for a class the wand names by string only.
const spd::Class* requireClass(const char* name, const char* where) {
	const spd::Class* const cls = spd::findClass(name);
	if (cls == nullptr) {
		spd::throwJavaException("IllegalStateException",
		                        "%s: %s is not registered", where, name);
	}
	return cls;
}

}  // namespace

// Java (:51-55). image is an unported asset id; collisionProperties is real.
WandOfCorrosion::WandOfCorrosion() {
	image_ = sprites::ItemSpriteSheet::WAND_CORROSION;
	collisionProperties_ =
		mechanics::Ballistica::STOP_TARGET | mechanics::Ballistica::STOP_SOLID;
}

// Java (:57-79). Base seam -- see the header.
// Java (:57-79), the full body.
void WandOfCorrosion::onZap(const mechanics::Ballistica& bolt) {
	if (!bolt.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfCorrosion::onZap: Ballistica.collisionPos is null");
	}
	const int32_t cell = *bolt.collisionPos;
	levels::Level& level = requireLevel("WandOfCorrosion::onZap");

	// Java: CorrosiveGas gas = Blob.seed(bolt.collisionPos,
	//         50 + 10*buffedLvl(), CorrosiveGas.class);
	const spd::Ref<actors::blobs::Blob> seeded =
		actors::blobs::Blob::seed(cell, 50 + 10 * buffedLvl(),
		                         requireClass(kCorrosiveGasName,
		                                      "WandOfCorrosion::onZap"));
	if (!seeded) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfCorrosion::onZap: Blob.seed returned null (CorrosiveGas "
			"is not constructible)");
	}
	const spd::Ref<actors::blobs::CorrosiveGas> gas =
		std::static_pointer_cast<actors::blobs::CorrosiveGas>(seeded);

	// Java: CellEmitter.get(...).burst(Speck.factory(Speck.CORROSION), 10);
	// -- unported visual.

	// Java: gas.setStrength(2 + buffedLvl(), getClass());
	gas->setStrength(2 + buffedLvl(),
	                 requireClass(kName, "WandOfCorrosion::onZap"));

	scenes::GameScene::add(gas);
	// Java: Sample.INSTANCE.play(Assets.Sounds.GAS); -- audio, not ported.

	for (const int32_t i : com::watabou::utils::PathFinder::NEIGHBOURS9) {
		actors::Char* const ch = actors::Actor::findChar(cell + i);
		if (ch != nullptr) {
			wandProc(*ch, chargesPerCast());

			if (i == 0 && std::strcmp(ch->javaClassName(), kDwarfKingName) ==
			                  0) {
				Statistics::qualifiedForBossChallengeBadge = false;
			}
		}
	}

	if (actors::Actor::findChar(cell) == nullptr) {
		level.pressCell(cell);
	}

	// Linker anchors, not calls: see the thunks above.
	(void)kLinkCorrosiveGas;
	(void)kLinkOoze;
	(void)kLinkDwarfKing;
}

// Java (:92-108).
void WandOfCorrosion::onHit(actors::Char* attacker,
                            actors::Char* defender, int32_t damage) {
	(void)damage;
	const int32_t level = spd::Math::max(0, buffedLvl());

	if (attacker == nullptr || defender == nullptr) {
		// Java NPEs at attacker.sprite / defender.pos; callers (MagesStaff)
		// never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfCorrosion::onHit: %s is null (WandOfCorrosion.java:99)",
			attacker == nullptr ? "attacker" : "defender");
	}

	// lvl 0 - 33%, lvl 1 - 50%, lvl 2 - 60%.
	const float procChance =
		(static_cast<float>(level) + 1.0f) /
		(static_cast<float>(level) + 3.0f) * procChanceMultiplier(*attacker);

	if (com::watabou::utils::Random::Float() < procChance) {
		const float powerMulti = spd::Math::max(1.0f, procChance);

		actors::buffs::Buff::affect<actors::buffs::Ooze>(refOf(*defender),
		                                                kOozeName)
			->set(actors::buffs::Ooze::DURATION * powerMulti);
		// Java: CellEmitter.center(defender.pos).burst(
		//     CorrosionParticle.SPLASH, 5); -- unported visual.
	}

	// Linker anchor, not a call: see kLinkOoze.
	(void)kLinkOoze;
}

// Java (:81-90).
void WandOfCorrosion::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	fxBolt(effects::MagicMissile::CORROSION, bolt, callback,
	       Assets::Sounds::ZAP);
}

// Java (:110-118).
void WandOfCorrosion::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(watabou::utils::ColorMath::random(0xAAAAAA, 0xFF8800));
	particle.am = 0.6f;
	particle.setLifespan(1.0f);
	particle.acc.set(0, 20);
	particle.setSize(0.5f, 3.0f);
	particle.shuffleXY(1.0f);
}

// Java (:120-126).
spd::String WandOfCorrosion::statsDesc() {
	if (levelKnown) {
		return messages::Messages::get(messageClass(), "stats_desc",
		                               2 + buffedLvl());
	}
	return messages::Messages::get(messageClass(), "stats_desc", 2);
}

// Java (:128-131).
spd::String WandOfCorrosion::upgradeStat1(int32_t level) {
	return spd::String(std::to_string(level + 2));
}

// Java (:133-136): Messages.decimalFormat("#.##x", 1+.2f*level).
spd::String WandOfCorrosion::upgradeStat2(int32_t level) {
	return messages::Messages::decimalFormat(
		spd::String("#.##x"),
		static_cast<double>(1.0f + 0.2f * static_cast<float>(level)));
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfCorrosion::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfCorrosion::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Wand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfCorrosion::messageClass() const {
	return staticMessageClass();
}

bool WandOfCorrosion::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Wand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfCorrosion = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfCorrosion",
	WandOfCorrosion);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
