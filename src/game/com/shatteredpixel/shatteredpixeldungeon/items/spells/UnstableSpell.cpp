// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.spells.
// UnstableSpell (SPN v4.0.3), implementation. UnstableSpell.h owns the
// port's scope.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/spells/UnstableSpell.h"

#include <cstring>
#include <utility>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfIdentify.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfLullaby.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMagicMapping.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfMirrorImage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRage.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRecharging.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRemoveCurse.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfRetribution.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTeleportation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTerror.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/ScrollOfTransmutation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace spells {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.UnstableSpell";

// Java (:45-59), insertion order (see the header's TABLE ORDER note).
const std::vector<std::pair<const char*, float>>& scrollChances() {
	static const std::vector<std::pair<const char*, float>> table = {
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfIdentify", 3.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfRemoveCurse", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfMagicMapping", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfMirrorImage", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfRecharging", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfLullaby", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfRetribution", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfRage", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfTeleportation", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfTerror", 2.0f},
		{"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		 "ScrollOfTransmutation", 1.0f},
	};
	return table;
}

// Java (:61-72): nonCombatScrolls.
const std::vector<const char*>& nonCombatScrolls() {
	static const std::vector<const char*> names = {
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfIdentify",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfRemoveCurse",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfMagicMapping",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfRecharging",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfLullaby",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfTeleportation",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfTransmutation",
	};
	return names;
}

// Java (:74-85): combatScrolls (ScrollOfRecharging is in both sets in Java).
const std::vector<const char*>& combatScrolls() {
	static const std::vector<const char*> names = {
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfMirrorImage",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfRecharging",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfLullaby",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfRetribution",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfRage",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfTeleportation",
		"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
		"ScrollOfTerror",
	};
	return names;
}

bool containsName(const std::vector<const char*>& names, const char* name) {
	for (const char* const candidate : names) {
		if (std::strcmp(candidate, name) == 0) {
			return true;
		}
	}
	return false;
}

// Linker anchors: onCast() names these scroll classes only through dotted
// strings and the registry, so a static archive could drop their TUs and
// registrations. The never-invoked thunks keep them; the volatile reads in
// onCast() keep the thunks.
spd::Ref<scrolls::ScrollOfIdentify> (*volatile const kLinkScrollOfIdentify)() =
	[]() { return spd::makeRef<scrolls::ScrollOfIdentify>(); };
spd::Ref<scrolls::ScrollOfRemoveCurse>
	(*volatile const kLinkScrollOfRemoveCurse)() =
		[]() { return spd::makeRef<scrolls::ScrollOfRemoveCurse>(); };
spd::Ref<scrolls::ScrollOfMagicMapping>
	(*volatile const kLinkScrollOfMagicMapping)() =
		[]() { return spd::makeRef<scrolls::ScrollOfMagicMapping>(); };
spd::Ref<scrolls::ScrollOfMirrorImage>
	(*volatile const kLinkScrollOfMirrorImage)() =
		[]() { return spd::makeRef<scrolls::ScrollOfMirrorImage>(); };
spd::Ref<scrolls::ScrollOfRecharging>
	(*volatile const kLinkScrollOfRecharging)() =
		[]() { return spd::makeRef<scrolls::ScrollOfRecharging>(); };
spd::Ref<scrolls::ScrollOfLullaby> (*volatile const kLinkScrollOfLullaby)() =
	[]() { return spd::makeRef<scrolls::ScrollOfLullaby>(); };
spd::Ref<scrolls::ScrollOfRetribution>
	(*volatile const kLinkScrollOfRetribution)() =
		[]() { return spd::makeRef<scrolls::ScrollOfRetribution>(); };
spd::Ref<scrolls::ScrollOfRage> (*volatile const kLinkScrollOfRage)() =
	[]() { return spd::makeRef<scrolls::ScrollOfRage>(); };
spd::Ref<scrolls::ScrollOfTeleportation>
	(*volatile const kLinkScrollOfTeleportation)() =
		[]() { return spd::makeRef<scrolls::ScrollOfTeleportation>(); };
spd::Ref<scrolls::ScrollOfTerror> (*volatile const kLinkScrollOfTerror)() =
	[]() { return spd::makeRef<scrolls::ScrollOfTerror>(); };
spd::Ref<scrolls::ScrollOfTransmutation>
	(*volatile const kLinkScrollOfTransmutation)() =
		[]() { return spd::makeRef<scrolls::ScrollOfTransmutation>(); };

// Java: Reflection.newInstance(Random.chances(scrollChances)).
spd::Ref<scrolls::Scroll> randomScroll() {
	const char* const* const chosen = Random::chances(scrollChances());
	if (chosen == nullptr) {
		// Java: Random.chances returned null and newInstance(null) NPE'd.
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpell::randomScroll: no scroll was chosen (the weight "
			"sum is <= 0)");
	}
	spd::Bundlable* const raw = spd::newInstance(*chosen);
	if (raw == nullptr) {
		spd::throwJavaException(
			"ClassNotFoundException",
			"UnstableSpell::randomScroll: no C++ class is registered under "
			"the Java name \"%s\"", *chosen);
	}
	return spd::Ref<scrolls::Scroll>(static_cast<scrolls::Scroll*>(raw));
}

}  // namespace

UnstableSpell::UnstableSpell() {
	image_ = sprites::ItemSpriteSheet::UNSTABLE_SPELL;
}

// Java (:89-114).
void UnstableSpell::onCast(actors::hero::Hero& hero) {
	if (curUser == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpell::onCast: curUser is null (Java NPE'd at "
			"curUser.belongings, UnstableSpell.java:91)");
	}

	(void)kLinkScrollOfIdentify;
	(void)kLinkScrollOfRemoveCurse;
	(void)kLinkScrollOfMagicMapping;
	(void)kLinkScrollOfMirrorImage;
	(void)kLinkScrollOfRecharging;
	(void)kLinkScrollOfLullaby;
	(void)kLinkScrollOfRetribution;
	(void)kLinkScrollOfRage;
	(void)kLinkScrollOfTeleportation;
	(void)kLinkScrollOfTerror;
	(void)kLinkScrollOfTransmutation;

	// detach(curUser.belongings.backpack) -- Item::detach ends in the loud
	// detachAll() stub at quantity 1, so the spell is not consumed.
	updateQuickslot();

	spd::Ref<scrolls::Scroll> s = randomScroll();

	// Reroll the scroll until it is relevant for the situation.
	if (hero.visibleEnemies() == 0) {
		while (!containsName(nonCombatScrolls(), s->javaClassName())) {
			s = randomScroll();
		}
	} else {
		while (!containsName(combatScrolls(), s->javaClassName())) {
			s = randomScroll();
		}
	}

	s->anonymize();
	s->talentChance = 1.0f;
	s->talentFactor = 1.0f;
	curItem = s;
	s->doRead();

	// Catalog.countUse(getClass()) -- Catalog is unported. Talents are not
	// triggered here; the read scroll triggers them.
}

// Java (:116-119).
int UnstableSpell::value() {
	return 40 * quantity();
}

// Java (:121-124).
int UnstableSpell::energyVal() {
	return 8 * quantity();
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* UnstableSpell::javaClassName() const {
	return kName;
}

const messages::MessageClass* UnstableSpell::staticMessageClass() {
	static const messages::MessageClass kUnstableSpellClass{
		kName, Spell::staticMessageClass()};
	return &kUnstableSpellClass;
}

const messages::MessageClass* UnstableSpell::messageClass() const {
	return staticMessageClass();
}

bool UnstableSpell::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Spell::isInstanceOf(javaClassName);
}

namespace {

const bool kRegisteredUnstableSpell = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.spells.UnstableSpell",
	UnstableSpell);

}  // namespace

}  // namespace spells
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
