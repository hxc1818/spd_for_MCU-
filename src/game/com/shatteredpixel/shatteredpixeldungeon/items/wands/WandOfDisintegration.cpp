// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.wands.
// WandOfDisintegration (SPN v4.0.3), implementation. WandOfDisintegration.h
// owns the port's scope, its seams and its loud stubs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfDisintegration.h"

#include <cstring>
#include <string>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Blob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/blobs/Web.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/noosa/audio/Sample.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration";
const char* const kWebName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.blobs.Web";

// Static-archive linkage anchor: Web is named only through the registry, so
// this never-called thunk keeps its object file (and registration) linked.
spd::Ref<actors::blobs::Web> (*volatile const kLinkWeb)() =
	[]() { return spd::makeRef<actors::blobs::Web>(); };

// Java dereferences Dungeon.level directly (blobs/solid/...): a null level is
// its NullPointerException.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java array access throws ArrayIndexOutOfBoundsException; C++ would be UB.
bool flagAt(const wu::BoolArray& a, int32_t pos, const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:48-52). image is an unported asset id; collisionProperties is real.
WandOfDisintegration::WandOfDisintegration() {
	image_ = sprites::ItemSpriteSheet::WAND_DISINTEGRATION;
	collisionProperties_ = mechanics::Ballistica::WONT_STOP;
}

// Java (:55-57).
int WandOfDisintegration::min(int32_t lvl) {
	return 2 + lvl;
}

// Java (:59-61).
int WandOfDisintegration::max(int32_t lvl) {
	return 8 + 4 * lvl;
}

// Java (:63-70). super.targetingPos() is Wand's loud stub in this build.
int32_t WandOfDisintegration::targetingPos(actors::hero::Hero* user,
                                           int32_t dst) {
	if (!cursed || !cursedKnown) {
		return dst;
	}
	return Wand::targetingPos(user, dst);
}

// Java (:137-139). Private in Java; protected in the port for the tests.
int32_t WandOfDisintegration::distance() {
	return buffedLvl() * 2 + 6;
}

// Java (:72-130). Base seam -- see the header.
// Java (:72-130), the full body.
void WandOfDisintegration::onZap(const mechanics::Ballistica& beam) {
	levels::Level& level = requireLevel("WandOfDisintegration::onZap");

	bool terrainAffected = false;

	const int32_t wandLevel = buffedLvl();

	const int32_t maxDistance = spd::Math::min(distance(), beam.dist);

	// Char is Ref-owned; this list holds non-owning pointers (Java
	// references), exactly like WandOfLightning::affected.
	spd::ArrayList<actors::Char*> chars;

	// Java: Blob web = Dungeon.level.blobs.get(Web.class); -- Java never
	// reads it afterwards. Fetched anyway so the port matches the Java body
	// (and the registry lookup is exercised).
	const spd::Class* const webClass = spd::findClass(kWebName);
	const spd::Ref<actors::blobs::Blob> web =
		webClass != nullptr ? level.blobs.get(webClass)
		                    : spd::Ref<actors::blobs::Blob>();
	(void)web;

	int32_t terrainPassed = 2;
	int32_t terrainBonus = 0;
	for (const int32_t c : beam.subPath(1, maxDistance)) {

		actors::Char* const ch = actors::Actor::findChar(c);
		if (ch != nullptr) {

			// we don't want to count passed terrain after the last enemy
			// hit. That would be a lot of bonus levels. terrainPassed starts
			// at 2, equivalent of rounding up when /3 for integer arithmetic.
			terrainBonus += terrainPassed / 3;
			terrainPassed = terrainPassed % 3;

			// Java: ch instanceof Mob && ((Mob) ch).state == PASSIVE &&
			//       !(mapped[c] || visited[c]) -- avoid harming undiscovered
			//       passive chars. Char::asHero() is the port's hierarchy
			//       seam: every non-hero Char here is a Mob.
			actors::mobs::Mob* const mob =
				ch->asHero() == nullptr
					? static_cast<actors::mobs::Mob*>(ch)
					: nullptr;
			if (mob != nullptr && mob->state == mob->PASSIVE &&
			    !(flagAt(level.mapped, c,
			             "WandOfDisintegration::onZap(mapped)") ||
			      flagAt(level.visited, c,
			             "WandOfDisintegration::onZap(visited)"))) {
				// avoid harming undiscovered passive chars
			} else {
				chars.add(ch);
			}
		}

		if (flagAt(level.solid, c, "WandOfDisintegration::onZap(solid)")) {
			terrainPassed++;
		}

		if (flagAt(level.flamable, c,
		           "WandOfDisintegration::onZap(flamable)")) {

			level.destroy(c);
			scenes::GameScene::updateMap(c);
			terrainAffected = true;
		}

		// Java: CellEmitter.center(c).burst(PurpleParticle.BURST,
		//       Random.IntRange(1, 2)); -- unported visual.
	}

	if (terrainAffected) {
		Dungeon::observe();
	}

	const int32_t lvl = beamDamageLevel(
		wandLevel, static_cast<int32_t>(chars.size()), terrainBonus);
	for (actors::Char* ch : chars) {
		wandProc(*ch, chargesPerCast());
		ch->damage(damageRoll(lvl),
		           actors::Char::DamageSource(kName));
		// Java: ch.sprite.centerEmitter().burst(...); ch.sprite.flash();
		// -- unported visual (the headless sprite is null).
	}

	// Linker anchor, not a call: see kLinkWeb.
	(void)kLinkWeb;
}

// Java (:132-135): no direct effect, see magesStaff.reachfactor.
void WandOfDisintegration::onHit(actors::Char* attacker,
                                 actors::Char* defender, int32_t damage) {
	(void)attacker;
	(void)defender;
	(void)damage;
}

// Java (:123), extracted for the tests.
int32_t WandOfDisintegration::beamDamageLevel(int32_t wandLevel,
                                              int32_t charCount,
                                              int32_t terrainBonus) {
	return wandLevel + (charCount - 1) + terrainBonus;
}

// Java (:141-144).
spd::String WandOfDisintegration::upgradeStat2(int32_t level) {
	return spd::String(std::to_string(6 + level * 2));
}

// Java (:146-153).
void WandOfDisintegration::fx(
	const mechanics::Ballistica& bolt,
	const spd::Ref<com::watabou::utils::Callback>& callback) {
	(void)bolt;
	// Java draws a Beam.DeathRay and starts it from the hero sprite; the
	// beam is VFX. The sound and the callback are real.
	watabou::noosa::Sample::instance().play(Assets::Sounds::RAY);
	if (callback != nullptr) {
		callback->call();
	}
}

// Java (:155-163).
void WandOfDisintegration::staffFx(
	weapon::melee::MagesStaff::StaffParticle& particle) {
	particle.color(0x220022);
	particle.am = 0.6f;
	particle.setLifespan(1.0f);
	particle.acc.set(10, -10);
	particle.setSize(0.5f, 3.0f);
	particle.shuffleXY(1.0f);
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* WandOfDisintegration::javaClassName() const {
	return kName;
}

const messages::MessageClass* WandOfDisintegration::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, DamageWand::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* WandOfDisintegration::messageClass() const {
	return staticMessageClass();
}

bool WandOfDisintegration::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       DamageWand::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for this name when this
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegisteredWandOfDisintegration = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.wands.WandOfDisintegration",
	WandOfDisintegration);

}  // namespace

}  // namespace wands
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
