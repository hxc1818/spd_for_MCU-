// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfPrismaticLight (SPN v4.0.3), implementation. WandOfPrismaticLight.h
// owns the port's scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfPrismaticLight.h"

#include <cstring>
#include <string>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/PointF.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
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

namespace wu = ::spd::game::com::watabou::utils;

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfPrismaticLight";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kCrippleName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kLightName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";

// Static-archive linkage anchors: each class below is named only through a
// dotted string plus a template call, so a static library could drop its
// object file and its SPD_REGISTER_CLASS initializer. The volatile reads in
// the callers keep these never-called thunks.
spd::Ref<actors::buffs::Blindness> (*volatile const kLinkBlindness)() =
	[]() { return spd::makeRef<actors::buffs::Blindness>(); };
spd::Ref<actors::buffs::Cripple> (*volatile const kLinkCripple)() =
	[]() { return spd::makeRef<actors::buffs::Cripple>(); };
spd::Ref<actors::buffs::Light> (*volatile const kLinkLight)() =
	[]() { return spd::makeRef<actors::buffs::Light>(); };

// Java dereferences Dungeon.level directly (map arrays): a null level is its
// NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const wu::BoolArray& a, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

int32_t intAt(const std::vector<int32_t>& a, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)];
}

// Buff::prolong takes a Ref<Char> because Char is Ref-owned. A Char without a
// shared owner cannot yield one, so refuse first (WandOfTransfusion).
spd::Ref<actors::Char> refOf(actors::Char& ch) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"WandOfPrismaticLight: %s has no shared owner, so "
			"Buff::prolong cannot take a Ref<Char>",
			ch.javaClassName());
	}
	return ch.shared_from_this();
}

}  // namespace

// Java (:54-58).
WandOfPrismaticLight::WandOfPrismaticLight() {
	image_ = sprites::ItemSpriteSheet::WAND_PRISMATIC_LIGHT;
	collisionProperties_ = mechanics::Ballistica::MAGIC_BOLT;
}

// Java (:60-62).
int WandOfPrismaticLight::min(int32_t lvl) {
	return 1 + lvl;
}

// Java (:64-66).
int WandOfPrismaticLight::max(int32_t lvl) {
	return 5 + 3 * lvl;
}

// Java (:68-85). Base seam -- see the header.
// Java (:68-85), the full body.
void WandOfPrismaticLight::onZap(const mechanics::Ballistica& beam) {
	levels::Level& level = requireLevel("WandOfPrismaticLight::onZap");

	affectMap(beam);

	if (level.viewDistance < 6) {
		if (curUser == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"WandOfPrismaticLight::onZap: curUser is null (Java NPE'd at "
				"Buff.prolong, WandOfPrismaticLight.java:74)");
		}
		float duration;
		if (Challenges::isChallenged(Challenges::DARKNESS)) {
			duration = 2.0f + static_cast<float>(buffedLvl());
		} else {
			duration = 10.0f + static_cast<float>(buffedLvl()) * 5.0f;
		}
		actors::buffs::Buff::prolong<actors::buffs::Light>(
			refOf(*curUser), kLightName, duration);
	}

	if (!beam.collisionPos.has_value()) {
		// Java unboxes the Integer collisionPos: null is its NPE.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfPrismaticLight::onZap: Ballistica.collisionPos is null");
	}
	actors::Char* const ch = actors::Actor::findChar(*beam.collisionPos);
	if (ch != nullptr) {
		wandProc(*ch, chargesPerCast());
		affectTarget(*ch);
	}

	// Linker anchor, not a call: see kLinkLight.
	(void)kLinkLight;
}

// Java (:87-107). Private in Java; protected in the port for the tests.
void WandOfPrismaticLight::affectTarget(actors::Char& ch) {
	const int32_t dmg = damageRoll();

	// three in (5+lvl) chance of failing.
	const int32_t chanceDenominator = 5 + buffedLvl();
	if (chanceDenominator <= 0) {
		// Java's Random.Int(n) throws IllegalArgumentException for n <= 0.
		spd::throwJavaException(
			"IllegalArgumentException",
			"WandOfPrismaticLight::affectTarget: Random.Int(%d)",
			chanceDenominator);
	}
	if (com::watabou::utils::Random::Int(chanceDenominator) >= 3) {
		actors::buffs::Buff::prolong<actors::buffs::Blindness>(
			refOf(ch), kBlindnessName,
			2.0f + static_cast<float>(buffedLvl()) * 0.333f);
		// Java: ch.sprite.emitter().burst(Speck.factory(Speck.LIGHT), 6);
		// -- unported visual.
	}

	if (ch.properties().contains(actors::Char::Property::DEMONIC) ||
	    ch.properties().contains(actors::Char::Property::UNDEAD)) {
		// Java: ch.sprite.emitter().start(ShadowParticle.UP, ...);
		//       Sample.INSTANCE.play(Assets.Sounds.BURNING);
		// -- unported visual/audio.
		ch.damage(spd::Math::round(static_cast<float>(dmg) * 1.333f),
		          actors::Char::DamageSource(kName));
	} else {
		// Java: ch.sprite.centerEmitter().burst(RainbowParticle.BURST, ...);
		// -- unported visual.
		ch.damage(dmg, actors::Char::DamageSource(kName));
	}

	// Linker anchors, not calls: see the thunks above.
	(void)kLinkBlindness;
	(void)kLinkCripple;
}

// Java (:109-139). Private in Java; protected in the port for the tests.
void WandOfPrismaticLight::affectMap(const mechanics::Ballistica& beam) {
	levels::Level& level =
		requireLevel("WandOfPrismaticLight::affectMap");

	bool noticed = false;
	for (const int32_t c : beam.subPath(0, beam.dist)) {
		if (!level.insideMap(c)) {
			continue;
		}
		for (const int32_t n : wu::PathFinder::NEIGHBOURS9) {
			const int32_t cell = c + n;

			// Java indexes the level arrays unchecked; out-of-range is its
			// ArrayIndexOutOfBoundsException.
			if (flagAt(level.discoverable, cell,
			           "WandOfPrismaticLight::affectMap(discoverable)")) {
				level.mapped[static_cast<size_t>(cell)] = true;
			}

			const int32_t terr =
				intAt(level.map, cell,
				      "WandOfPrismaticLight::affectMap(map)");
			if (terr < 0 ||
			    terr >= static_cast<int32_t>(levels::Terrain::flags.size())) {
				spd::throwJavaException(
					"ArrayIndexOutOfBoundsException",
					"WandOfPrismaticLight::affectMap: Terrain.flags[%d]",
					terr);
			}
			if ((levels::Terrain::flags[static_cast<size_t>(terr)] &
			     levels::Terrain::SECRET) != 0) {

				level.discover(cell);

				// Java: GameScene.discoverTile(cell, terr);
				//       ScrollOfMagicMapping.discover(cell);
				// -- rendering/particle-only (the scroll's own port documents
				// discover() as pure VFX), so omitted in the headless core.

				noticed = true;
			}
		}

		// Java: CellEmitter.center(c).burst(RainbowParticle.BURST, ...);
		// -- unported visual.
	}
	if (noticed) {
		// Java: Sample.INSTANCE.play(Assets.Sounds.SECRET); -- audio.
	}

	scenes::GameScene::updateFog();
}

// Java (:163-167). The MagesStaff parameter is dropped by the seam; see the
// header for why buffedLvl() is the staff's level on the proc path.
void WandOfPrismaticLight::onHit(actors::Char* attacker,
                                actors::Char* defender, int32_t damage) {
	(void)damage;
	if (attacker == nullptr || defender == nullptr) {
		// Java NPEs at defender.buff; callers (MagesStaff) never pass null.
		spd::throwJavaException(
			"NullPointerException",
			"WandOfPrismaticLight::onHit: %s is null "
			"(WandOfPrismaticLight.java:166)",
			attacker == nullptr ? "attacker" : "defender");
	}
	// Java: Buff.prolong(defender, Cripple.class,
	//     Math.round((1+staff.buffedLvl())*procChanceMultiplier(attacker)));
	const float duration = static_cast<float>(spd::Math::round(
		(1.0f + static_cast<float>(buffedLvl())) *
		Wand::procChanceMultiplier(*attacker)));
	actors::buffs::Buff::prolong<actors::buffs::Cripple>(
		refOf(*defender), kCrippleName, duration);

	// Linker anchor, not a call: see kLinkCripple.
	(void)kLinkCripple;
}

// Java (:141-144).
spd::String WandOfPrismaticLight::upgradeStat2(int32_t level) {
	// Java computes in float, then decimalFormat widens to double.
	const float chance =
		100.0f * (1.0f - (3.0f / static_cast<float>(5 + level)));
	return messages::Messages::decimalFormat(spd::String("#"),
	                                          static_cast<double>(chance)) +
	       "%";
}

// Java (:146-153).
spd::String WandOfPrismaticLight::upgradeStat3(int32_t level) {
	if (Challenges::isChallenged(Challenges::DARKNESS)) {
		return spd::String(std::to_string(2 + level));
	}
	return spd::String(std::to_string(10 + 5 * level));
}

// Java (:155-161).
void WandOfPrismaticLight::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	(void)bolt;
	// Java adds a Beam.LightRay from the hero sprite to the collision cell;
	// the beam is VFX. The sound and the callback are real.
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:169-177).
void WandOfPrismaticLight::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(watabou::utils::Random::Int(0x1000000));
	particle.am = 0.5f;
	particle.setLifespan(1.0f);
	particle.speed.polar(
		watabou::utils::Random::Float(watabou::utils::PointF::PI2), 2.0f);
	particle.setSize(1.0f, 2.0f);
	particle.radiateXY(0.5f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfPrismaticLight::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfPrismaticLight::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfPrismaticLight::messageClass() const {
	return staticMessageClass();
}

bool WandOfPrismaticLight::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfPrismaticLight = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfPrismaticLight",
	WandOfPrismaticLight);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
