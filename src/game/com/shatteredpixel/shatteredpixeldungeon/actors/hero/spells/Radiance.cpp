// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. Radiance (SPN v4.0.3), implementation. Radiance.h owns the port's
// scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/Radiance.h"

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Light.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/watabou/utils/BArray.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace spells {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.Radiance";
const char* const kGuidingLight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.GuidingLight";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kWasIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$WasIlluminatedTracker";
const char* const kLight =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Light";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";

// Java: HeroIcon.RADIANCE (:45). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_RADIANCE = 50;

Radiance& radianceInstance() {
	static Radiance instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

levels::Level& requireLevel(const char* where) {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff cannot take a Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

bool boolAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t i,
            const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)] != 0;
}

}  // namespace

Radiance& Radiance::INSTANCE = radianceInstance();

// Java (:43-46).
int32_t Radiance::icon() {
	return HERO_ICON_RADIANCE;
}

// Java (:48-51).
float Radiance::chargeUse(Hero& hero) {
	(void)hero;
	return 2.0f;
}

// Java (:53-56).
bool Radiance::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.subClass == HeroSubClass::PRIEST;
}

// Java (:58-89).
void Radiance::onCast(items::artifacts::HolyTome& tome, Hero& hero) {
	// GameScene.flash(0x80FFFFFF) -- the scene flash is visual only.
	// Sample.INSTANCE.play(Assets.Sounds.BLAST) -- audio only.

	levels::Level& level = requireLevel("Radiance::onCast");

	if (level.viewDistance < 6) {
		buffs::Buff::prolong<buffs::Light>(
			charRef(hero, "Radiance::onCast"), kLight,
			Dungeon::isChallenged(Challenges::DARKNESS) ? 20.0f : 100.0f);
	}

	// Java: Dungeon.level.mobs.toArray(new Mob[0]) -- a snapshot, because a
	// dying mob removes itself from the set during the walk.
	std::vector<spd::Ref<mobs::Mob>> mobs(level.mobs.begin(), level.mobs.end());
	for (const spd::Ref<mobs::Mob>& mob : mobs) {
		if (mob->alignment != Char::Alignment::ALLY &&
		    boolAt(level.heroFOV, mob->pos, "Radiance::onCast(heroFOV)")) {

			if (mob->buff(kIlluminated) != nullptr) {
				// Java: mob.damage(hero.lvl+5, GuidingLight.INSTANCE). The
				// DamageSource carries the spell's dotted class name (see the
				// header).
				mob->damage(hero.lvl + 5, Char::DamageSource(kGuidingLight));
			} else {
				buffs::Buff::affect<GuidingLight::Illuminated>(
					mob, kIlluminated);
				buffs::Buff::affect<GuidingLight::WasIlluminatedTracker>(
					mob, kWasIlluminated);
			}
			if (mob->isActive()) {
				buffs::Buff::affect<buffs::Paralysis>(mob, kParalysis, 3.0f);
			}
		}
	}

	hero.spend(1.0f);
	hero.busy();
	// hero.sprite.operate(hero.pos) -- the sprite layer.

	onSpellCast(tome, hero);
}

const messages::MessageClass* Radiance::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                           ClericSpell::messageClass()};
	return &kChain;
}

}  // namespace spells
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
