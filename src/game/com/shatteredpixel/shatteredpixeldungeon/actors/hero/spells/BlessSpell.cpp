// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.actors.hero.
// spells. BlessSpell (SPN v4.0.3), implementation. BlessSpell.h owns the
// port's scope and its TODOs.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/BlessSpell.h"

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Barrier.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Bless.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/HolyTome.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"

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
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells.BlessSpell";
const char* const kBless =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Bless";
const char* const kBarrier =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Barrier";
const char* const kPowerBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.abilities.cleric."
	"PowerOfMany$PowerBuff";
const char* const kLifeLinkSpellBuff =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"LifeLinkSpell$LifeLinkSpellBuff";

// Java: HeroIcon.BLESS (:50). HeroIcon is UI-only.
constexpr int32_t HERO_ICON_BLESS = 48;

BlessSpell& blessSpellInstance() {
	static BlessSpell instance;
	return instance;
}

Hero& requireHero(const char* where) {
	if (Dungeon::hero == nullptr) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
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

// Java: PowerOfMany.getPoweredAlly() (PowerOfMany.java:192-199), reproduced
// because PowerOfMany is unported and the body only needs the PowerBuff name.
spd::Ref<Char> poweredAlly() {
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		Char* const ch = a->asChar();
		if (ch != nullptr && ch->buff(kPowerBuff) != nullptr) {
			return charRef(*ch, "BlessSpell::onTargetSelected(PowerOfMany)");
		}
	}
	return nullptr;
}

}  // namespace

BlessSpell& BlessSpell::INSTANCE = blessSpellInstance();

// Java (:48-51).
int32_t BlessSpell::icon() {
	return HERO_ICON_BLESS;
}

// Java (:53-56): auto-targeting behaviour is often wrong, so it is off.
int32_t BlessSpell::targetingFlags() {
	return -1;
}

// Java (:58-61).
bool BlessSpell::canCast(Hero& hero) {
	return ClericSpell::canCast(hero) && hero.hasTalent(Talent::BLESS);
}

// Java (:63-98).
void BlessSpell::onTargetSelected(items::artifacts::HolyTome& tome, Hero& hero,
                                 std::optional<int32_t> target) {
	if (!target.has_value()) {
		return;
	}
	const int32_t cell = *target;

	Char* ch = Actor::findChar(cell);
	bool inFov;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"BlessSpell::onTargetSelected: Dungeon.level is null (Java "
			"NPE'd at Dungeon.level.heroFOV, BlessSpell.java:70)");
	}
	const spd::game::com::watabou::utils::BoolArray& fov =
		Dungeon::level->heroFOV;
	if (cell < 0 || static_cast<size_t>(cell) >= fov.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"BlessSpell::onTargetSelected: heroFOV[%d], length %d", cell,
			static_cast<int>(fov.size()));
	}
	inFov = fov[static_cast<size_t>(cell)] != 0;

	if (ch == nullptr || !inFov) {
		utils::GLog::w(messages::Messages::get(messageClass(), "no_target"));
		return;
	}

	// Sample.INSTANCE.play(Assets.Sounds.TELEPORT) -- audio only.

	affectChar(hero, *ch);

	if (ch == &hero) {
		hero.busy();
		// hero.sprite.operate(ch.pos) -- the sprite layer.
		hero.spend(1.0f);
	} else {
		// hero.sprite.zap(ch.pos) -- the sprite layer.
		hero.spendAndNext(1.0f);
	}

	const spd::Ref<Char> ally = poweredAlly();
	if (ally != nullptr && ally->buff(kLifeLinkSpellBuff) != nullptr) {
		if (ch == &hero) {
			affectChar(hero, *ally);  // if cast on hero, duplicate to ally
		} else if (ally.get() == ch) {
			affectChar(hero, hero);  // if cast on ally, duplicate to hero
		}
	}

	onSpellCast(tome, hero);
}

// Java (:100-129).
void BlessSpell::affectChar(Hero& hero, Char& ch) {
	// new Flare(6, 32).color(0xFFFF00, true).show(ch.sprite, 2f) -- VFX only.

	const int32_t points = hero.pointsInTalent(Talent::BLESS);
	if (&ch == &hero) {
		buffs::Buff::prolong<buffs::Bless>(
			charRef(ch, "BlessSpell::affectChar"), kBless, 2.0f + 4 * points);
		buffs::Buff::affect<buffs::Barrier>(
			charRef(ch, "BlessSpell::affectChar"), kBarrier)
			->setShield(5 + 5 * points);
		// ch.sprite.showStatusWithIcon(...) -- floating text, not ported.
	} else {
		buffs::Buff::prolong<buffs::Bless>(
			charRef(ch, "BlessSpell::affectChar"), kBless, 5.0f + 5 * points);
		const int32_t totalHeal = 5 + 5 * points;
		if (ch.HT - ch.HP < totalHeal) {
			int32_t barrier = totalHeal - (ch.HT - ch.HP);
			barrier = spd::Math::max(barrier, 0);
			if (ch.HP != ch.HT) {
				ch.HP = ch.HT;
				// ch.sprite.showStatusWithIcon(...) -- floating text.
			}
			if (barrier > 0) {
				buffs::Buff::affect<buffs::Barrier>(
					charRef(ch, "BlessSpell::affectChar"), kBarrier)
					->setShield(barrier);
				// ch.sprite.showStatusWithIcon(...) -- floating text.
			}
		} else {
			ch.HP = ch.HP + totalHeal;
			// ch.sprite.showStatusWithIcon(...) -- floating text.
		}
	}

	if (ch.alignment != Char::Alignment::ALLY &&
	    hero.subClass == HeroSubClass::PRIEST) {
		buffs::Buff::affect<GuidingLight::Illuminated>(
			charRef(ch, "BlessSpell::affectChar"),
			"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
			"GuidingLight$Illuminated");
	}
}

// Java (:131-134).
spd::String BlessSpell::desc() {
	Hero& hero = requireHero("BlessSpell::desc");
	const int32_t talentLvl = hero.pointsInTalent(Talent::BLESS);
	return messages::Messages::get(messageClass(), "desc", 2 + 4 * talentLvl,
	                               5 + 5 * talentLvl, 5 + 5 * talentLvl,
	                               5 + 5 * talentLvl) +
	       "\n\n" +
	       messages::Messages::get(
		       messageClass(), "charge_cost",
		       static_cast<int32_t>(chargeUse(hero)));
}

const messages::MessageClass* BlessSpell::messageClass() const {
	static const messages::MessageClass kChain{
		kName, TargetedClericSpell::messageClass()};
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
