// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// abilities.huntress.SpectralBlades (SPN v4.0.3), implementation. The header
// owns the port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/huntress/SpectralBlades.h"

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClassArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/ConeAOE.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/HeroIcon.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace hero {
namespace abilities {
namespace huntress {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.huntress."
	"SpectralBlades";
const char* const kSpiritBladesTracker =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SpiritBladesTracker";

// Buff::affect takes a Ref<Char> (Char is Ref-owned); an unmanaged Hero has no
// shared owner, so refuse first -- the FrostBomb.cpp convention.
spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner, so Buff::affect cannot take a "
			"Ref<Char>",
			where, ch.javaClassName());
	}
	return ref;
}

// Java dereferences Dungeon.level directly; a missing level is Java's NPE.
levels::Level& requireLevel() {
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"SpectralBlades: Dungeon.level is null (SpectralBlades.java:92)");
	}
	return *Dungeon::level;
}

// Java reads hero.fieldOfView[pos] directly (a null array is an NPE).
bool fovAt(Hero& hero, int32_t pos) {
	if (hero.fieldOfView.empty()) {
		spd::throwJavaException(
			"NullPointerException",
			"SpectralBlades: hero.fieldOfView is null "
			"(SpectralBlades.java:72)");
	}
	return hero.fieldOfView[static_cast<size_t>(pos)] != 0;
}

}  // namespace

// Java (:47-49).
SpectralBlades::SpectralBlades() {
	baseChargeUse = 25.0f;
}

// Java (:51-54).
spd::String SpectralBlades::targetingPrompt() {
	return messages::Messages::get(messageClass(), "prompt");
}

// Java (:56-136). The target scan runs; the attack visuals do not.
void SpectralBlades::activate(items::armor::ClassArmor& armor, Hero& hero,
                             int32_t target) {
	// int32_t target is Java's Integer; -1 is the port's null sentinel.
	if (target == -1) {
		return;
	}

	if (Actor::findChar(target) == &hero) {
		utils::GLog::w(messages::Messages::get(messageClass(), "self_target"));
		return;
	}

	mechanics::Ballistica b(hero.pos, target,
	                        mechanics::Ballistica::WONT_STOP);
	spd::HashSet<Char*> targets;

	Char* enemy = findChar(
		b, hero, 2 * hero.pointsInTalent(Talent::PROJECTING_BLADES), targets);

	if (enemy == nullptr || !fovAt(hero, enemy->pos)) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		return;
	}

	targets.add(enemy);

	if (hero.hasTalent(Talent::FAN_OF_BLADES)) {
		mechanics::ConeAOE cone(
			b, 30.0f * hero.pointsInTalent(Talent::FAN_OF_BLADES));
		for (mechanics::Ballistica& ray : cone.rays) {
			Char* toAdd = findChar(
				ray, hero,
				2 * hero.pointsInTalent(Talent::PROJECTING_BLADES), targets);
			if (toAdd != nullptr && fovAt(hero, toAdd->pos)) {
				targets.add(toAdd);
			}
		}
		const int32_t limit =
			1 + hero.pointsInTalent(Talent::FAN_OF_BLADES);
		while (targets.size() > limit) {
			Char* furthest = nullptr;
			for (Char* ch : targets) {
				if (furthest == nullptr) {
					furthest = ch;
				} else if (requireLevel().trueDistance(enemy->pos, ch->pos) >
				           requireLevel().trueDistance(enemy->pos,
				                                       furthest->pos)) {
					furthest = ch;
				}
			}
			targets.remove(furthest);
		}
	}

	// Java (:101-102).
	armor.charge -= chargeUse(hero);
	items::Item::updateQuickslot();

	// Java (:104-135): the Shuriken prototype and the MissileSprite resets are
	// animation-only. Each per-target Callback body runs inline, in the
	// port's deterministic (insertion-ordered) HashSet order; once every
	// callback has run, the completion tail runs too.
	for (Char* ch : targets) {
		const float dmgMulti = ch == enemy ? 1.0f : 0.5f;
		const float accmulti =
			1.0f + 0.25f *
			           hero.pointsInTalent(Talent::PROJECTING_BLADES);
		if (hero.hasTalent(Talent::SPIRIT_BLADES)) {
			buffs::Buff::affect<talent::SpiritBladesTracker>(
				requireCharRef(hero, "SpectralBlades::activate"),
				kSpiritBladesTracker, 0.0f);
		}
		hero.attack(ch, dmgMulti, 0.0f, accmulti);
	}
	buffs::Invisibility::dispel();
	hero.spendAndNext(hero.attackDelay());

	hero.busy();
}

// Java (:138-156).
Char* SpectralBlades::findChar(mechanics::Ballistica& path, Hero& hero,
                              int32_t wallPenetration,
                              spd::HashSet<Char*>& existingTargets) {
	levels::Level& level = requireLevel();
	for (int32_t cell : path.path) {
		Char* ch = Actor::findChar(cell);
		if (ch != nullptr) {
			if (ch == &hero || existingTargets.contains(ch) ||
			    ch->alignment == Char::Alignment::ALLY) {
				continue;
			} else {
				return ch;
			}
		}
		if (level.solid[static_cast<size_t>(cell)] != 0) {
			wallPenetration--;
			if (wallPenetration < 0) {
				return nullptr;
			}
		}
	}
	return nullptr;
}

// Java (:163-166), declaration order.
// Java (:159): HeroIcon::SPECTRAL_BLADES.
int32_t SpectralBlades::icon() {
	return ui::HeroIcon::SPECTRAL_BLADES;
}

std::vector<Talent> SpectralBlades::talents() {
	return {Talent::FAN_OF_BLADES, Talent::PROJECTING_BLADES,
	        Talent::SPIRIT_BLADES, Talent::HEROIC_ENERGY};
}

// Java's getClass().getName() for this concrete ability.
const char* SpectralBlades::javaClassName() const {
	return kName;
}

const messages::MessageClass* SpectralBlades::messageClass() const {
	static const messages::MessageClass kChain{
		kName, ArmorAbility::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(kName, SpectralBlades);

}  // namespace

}  // namespace huntress
}  // namespace abilities
}  // namespace hero
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
