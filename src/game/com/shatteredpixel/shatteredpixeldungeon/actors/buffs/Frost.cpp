// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.buffs.
// Frost (SPN v4.0.3), implementation. Frost.h owns the port's scope and its
// guarded gaps.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Frost.h"

#include <cstring>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Chill.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Thief.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/food/generated_food.generated.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/Potion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace buffs {

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost";

// The classes Frost.java names. Unported ones stay dotted names so the
// representable checks work the day their port lands.
const char* const kBurning =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning";
const char* const kChill =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Chill";
const char* const kHero =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Hero";
const char* const kThief =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Thief";
const char* const kPotion =
	"com.shatteredpixel.shatteredpixeldungeon.items.potions.Potion";
const char* const kMysteryMeat =
	"com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat";
const char* const kVaultLevel =
	"com.shatteredpixel.shatteredpixeldungeon.levels.VaultLevel";

// Chill is named here only as a string (Buff::prolong takes the dotted name)
// and through the compile-time Chill::DURATION, so this TU would otherwise
// reference no out-of-line Chill symbol. A static library then drops
// Chill.cpp.obj and its SPD_REGISTER_CLASS initializer never runs, which is
// the ClassNotFoundException the prolong in detach() would throw. This
// never-called thunk supplies the missing reference: constructing a Chill
// names Chill::Chill(). The volatile read in detach() stops the optimiser
// from discarding it -- GrippingTrap's kLinkCripple pattern.
spd::Ref<Chill> (*volatile const kLinkChill)() = []() {
	return spd::makeRef<Chill>();
};

// Java dereferences Dungeon.level directly (NPE when null). Keep that loud.
levels::Level& requireLevel(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

bool flagAt(const watabou::utils::BoolArray& a, int32_t pos,
            const char* where) {
	if (pos < 0 || static_cast<size_t>(pos) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, pos,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(pos)] != 0;
}

bool hasJavaClass(const Char& ch, const char* javaName) {
	return std::strcmp(ch.javaClassName(), javaName) == 0;
}

// VaultLevel is unported, so no level can currently be an instance of it.
bool isVaultLevel(const levels::Level& level) {
	return std::strcmp(level.javaClassName(), kVaultLevel) == 0;
}

spd::Ref<Char> requireCharRef(Char& ch, const char* where) {
	spd::Ref<Char> ref = ch.weak_from_this().lock();
	if (!ref) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: unmanaged Char (%s); Buff::detach needs the shared "
			"reference Java's GC always had",
			where, ch.javaClassName());
	}
	return ref;
}

// Java (:63-85): the hero-inventory freeze.
void freezeHeroItems(hero::Hero& heroChar,
                     const messages::MessageClass* msgClass) {
	std::vector<spd::Ref<items::Item>> freezable;
	// does not reach inside of containers
	if (!heroChar.belongings.lostInventory()) {
		for (const spd::Ref<items::Item>& i :
		     heroChar.belongings.backpack.items) {
			if (i == nullptr) continue;  // Java lists never hold null
			if (!i->unique &&
			    (i->isInstanceOf(kPotion) ||
			     i->isInstanceOf(kMysteryMeat))) {
				freezable.push_back(i);
			}
		}
	}

	if (!freezable.empty()) {
		const spd::Ref<items::Item>* const picked =
			watabou::utils::Random::element(freezable);
		const spd::Ref<items::Item> toFreeze =
			(*picked)->detach(&heroChar.belongings.backpack);
		if (toFreeze != nullptr) {
			utils::GLog::w(messages::Messages::capitalize(
				messages::Messages::get(msgClass, "freezes",
				                        toFreeze->title())));
			if (toFreeze->isInstanceOf(kPotion)) {
				static_cast<items::potions::Potion*>(toFreeze.get())
					->shatter(heroChar.pos);
			} else if (toFreeze->isInstanceOf(kMysteryMeat)) {
				const spd::Ref<items::food::FrozenCarpaccio> carpaccio =
					spd::makeRef<items::food::FrozenCarpaccio>();
				if (!carpaccio->collect(&heroChar.belongings.backpack)) {
					const spd::Ref<items::Heap> dropped =
						Dungeon::level->drop(carpaccio, heroChar.pos);
					if (dropped != nullptr && dropped->sprite != nullptr) {
						dropped->sprite->drop();
					}
				}
			}
		}
	}
}

}  // namespace

// Java's instance initializers (:46-49 and :141-144).
Frost::Frost() {
	type = buffType::NEGATIVE;
	announced = true;
	// can't chill what's frozen!
	immunities_.add(spd::String(kChill));
}

// Java (:51-104).
bool Frost::attachTo(Char& target) {
	Buff::detach(requireCharRef(target, "Frost::attachTo"), kBurning);

	if (!FlavourBuff::attachTo(target)) {
		return false;
	}

	target.paralysed++;
	Buff::detach(requireCharRef(target, "Frost::attachTo"), kChill);

	if (hasJavaClass(target, kHero)) {
		levels::Level& level = requireLevel("Frost::attachTo");
		// potions don't shatter in the vault level, as the hero cannot access
		// the bandolier there
		if (!isVaultLevel(level)) {
			hero::Hero& heroChar = static_cast<hero::Hero&>(target);
			freezeHeroItems(heroChar, messageClass());
		}
	} else if (hasJavaClass(target, kThief)) {
		mobs::Thief& thief = static_cast<mobs::Thief&>(target);
		if (thief.item != nullptr) {
			if (!thief.item->unique &&
			    thief.item->isInstanceOf(kPotion)) {
				// Java: ((Potion)((Thief)target).item).shatter(target.pos);
				//       ((Thief)target).item = null;
				// The static_cast is Java's unchecked cast, valid because
				// isInstanceOf just established the Potion chain.
				items::potions::Potion& potion =
					static_cast<items::potions::Potion&>(*thief.item);
				potion.shatter(target.pos);
				thief.item = nullptr;
			} else if (thief.item->isInstanceOf(kMysteryMeat)) {
				// Java: ((Thief)target).item = new FrozenCarpaccio();
				thief.item = spd::makeRef<items::food::FrozenCarpaccio>();
			}
		}
	}

	return true;
}

// Java (:106-113).
void Frost::detach() {
	FlavourBuff::detach();
	if (target == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"Frost::detach: target is null (Java NPE'd at "
			"target.paralysed, Frost.java:109)");
	}
	if (target->paralysed > 0) {
		target->paralysed--;
	}
	levels::Level& level = requireLevel("Frost::detach");
	if (flagAt(level.water, target->pos, "Frost::detach(water)")) {
		Buff::prolong<Chill>(requireCharRef(*target, "Frost::detach"),
		                     kChill, Chill::DURATION / 2.0f);
		// Linker anchor, not a call: see kLinkChill. The volatile load is
		// what keeps Chill.cpp.obj (and its registration) in the link.
		(void)kLinkChill;
	}
}

// Java (:115-118).
int32_t Frost::icon() {
	return ui::BuffIndicator::FROST;
}

// Java (:120-123): icon.hardlight(0f, 0.75f, 1f). noosa Image/Visual are
// ported, so the tint is real.
void Frost::tintIcon(watabou::noosa::Image& icon) {
	icon.hardlight(0.0f, 0.75f, 1.0f);
}

// Java (:125-128).
float Frost::iconFadePercent() {
	return spd::Math::max(0.0f, (DURATION - visualcooldown()) / DURATION);
}

// Java (:130-139): CharSprite.State.FROZEN/PARALYSED. CharSprite is unported;
// with the headless null sprite the framework never calls this, and a direct
// call with a real sprite refuses loudly.
void Frost::fx(bool on) {
	if (target == nullptr || target->sprite == nullptr) {
		return;
	}
	if (on) {
		target->sprite->add(sprites::CharSprite::State::FROZEN);
		target->sprite->add(sprites::CharSprite::State::PARALYSED);
	} else {
		target->sprite->remove(sprites::CharSprite::State::FROZEN);
		if (target->paralysed <= 1) {
			target->sprite->remove(sprites::CharSprite::State::PARALYSED);
		}
	}
}

const char* Frost::javaClassName() const {
	return kName;
}

bool Frost::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       FlavourBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* Frost::messageClass() const {
	static const messages::MessageClass kChain{kName,
	                                            FlavourBuff::messageClass()};
	return &kChain;
}

namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Frost", Frost);

}  // namespace

}  // namespace buffs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
