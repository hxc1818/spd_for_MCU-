// Wave 47 lane B tests: combat feedback visuals.
//
// WHAT THIS PINS, and why each section would fail if someone "improved" the
// port:
//
//  1. hit()'s hitMissIcon tracking: an invisible attacker answers
//     INFINITE_ACCURACY and the reason is HIT_SUPR (FloatingText.java:320);
//     attack()'s damage tail consumes it for physical damage and resets it.
//  2. The miss status selection in attack(): with a tracked reason icon the
//     sprite gets showStatusWithIcon(NEUTRAL, defenseVerb(), icon); without
//     one it gets the plain showStatus(NEUTRAL, defenseVerb()).
//  3. Floating damage numbers in damage(): the text is the pre-shield damage,
//     the colour is NEGATIVE, and the icon depends on the damage source
//     (physical default, Burning -> BURNING, AntiMagic-resisted -> MAGIC_DMG,
//     no-armor physical -> PHYS_DMG_NO_BLOCK with the +18 extra row when a
//     hit reason is tracked).
//  4. FloatingText's reason unwinding: the paralysed guaranteed hit, and the
//     Hex factor sorted and unwound for both hit and miss.
//  5. The Item::emitter() seam: the base item returns null.
//
// No exceptions, no RTTI, no gtest: plain checks and a nonzero exit.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/ShieldBuff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/FloatingText.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/watabou/noosa/Camera.h"
#include "game/com/watabou/noosa/Game.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkInt(int32_t got, int32_t want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what,
		             static_cast<int>(got), static_cast<int>(want));
		++g_failures;
	}
}

}  // namespace

// ---------------------------------------------------------------------------
// Test doubles, inside the real namespaces. Every name carries a test-only
// Wave47 prefix so nothing can collide with a production class.
// ---------------------------------------------------------------------------

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {

namespace levels {

// Minimal concrete Level: setSize() fills every array the combat paths read.
class Wave47TestLevel : public Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.wave47.TestLevel";
	}
};

}  // namespace levels

namespace actors {

class Wave47TestChar : public Char {
public:
	bool act() override { return false; }
	const char* javaClassName() const override {
		return "com.spdtest.wave47.TestChar";
	}
};

namespace buffs {

// Claims any dotted Java name (the -fno-rtti class identity), so the buff
// queries that Java answers with instanceof can be exercised.
class Wave47NamedBuff : public Buff {
public:
	explicit Wave47NamedBuff(const char* name) : name_(name) {}
	const char* javaClassName() const override { return name_; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, name_) == 0 || Buff::isInstanceOf(n);
	}

private:
	const char* name_;
};

// A ShieldBuff that shields 2, to pin damage()'s `dmg + shielded` text.
class Wave47ShieldBuff : public ShieldBuff {
public:
	static constexpr const char* kName = "com.spdtest.wave47.ShieldBuff";

	Wave47ShieldBuff() { setShield(2); }

	const char* javaClassName() const override { return kName; }
	bool isInstanceOf(const char* n) const override {
		return std::strcmp(n, kName) == 0 ||
		       std::strcmp(n, "com.shatteredpixel.shatteredpixeldungeon."
		                      "actors.buffs.ShieldBuff") == 0 ||
		       ShieldBuff::isInstanceOf(n);
	}
};

}  // namespace buffs
}  // namespace actors

namespace actors {
namespace sprites {

// Records the status lines Char pushes. showStatus/showStatusWithIcon became
// virtual in the port (Java's are), so this is a real override.
class Wave47RecordingSprite : public CharSprite {
public:
	struct Call {
		int color;
		std::string text;
		int icon;
		bool withIcon;
	};

	std::vector<Call> calls;

	void showStatus(int color, const spd::String& text) override {
		calls.push_back(Call{color, std::string(text.c_str()), 0, false});
	}
	void showStatusWithIcon(int color, const spd::String& text,
	                        int icon) override {
		calls.push_back(Call{color, std::string(text.c_str()), icon, true});
	}

	const Call& last() const {
		static const Call kNone{0, std::string(), 0, false};
		return calls.empty() ? kNone : calls.back();
	}
};

}  // namespace sprites
}  // namespace actors

}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd

namespace {

namespace dungeon = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = dungeon::actors;
namespace buffs = dungeon::actors::buffs;
namespace effects = dungeon::effects;
namespace items = dungeon::items;
namespace levels = dungeon::levels;
namespace sprites = dungeon::actors::sprites;

using actors::Char;
using actors::Wave47TestChar;
using effects::FloatingText;
using sprites::CharSprite;
using sprites::Wave47RecordingSprite;

void installLevel() {
	spd::Ref<levels::Wave47TestLevel> level =
		spd::makeRef<levels::Wave47TestLevel>();
	level->setSize(11, 11);
	dungeon::Dungeon::level = level;
	dungeon::Dungeon::hero = nullptr;
	actors::Actor::clear();
}

spd::Ref<Wave47TestChar> makeChar(int32_t pos) {
	spd::Ref<Wave47TestChar> ch = spd::makeRef<Wave47TestChar>();
	ch->pos = pos;
	ch->HP = ch->HT = 100;
	return ch;
}

const char* const kHexName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Hex";
const char* const kFocusName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MonkEnergy$"
	"MonkAbility$Focus$FocusBuff";
const char* const kLiquidEvaName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"LiquidAgilEVATracker";

// 1. hit() tracks the reason icon; attack()'s damage tail consumes it.
void testHitMissIconTracking() {
	installLevel();
	const spd::Ref<Wave47TestChar> attacker = makeChar(0);
	const spd::Ref<Wave47TestChar> defender = makeChar(1);
	const spd::Ref<Wave47RecordingSprite> sprite =
		spd::makeRef<Wave47RecordingSprite>();
	sprite->link(*defender);

	attacker->invisible = 1;
	check(Char::hit(attacker.get(), defender.get(), false),
	      "an invisible surprise attacker always hits");
	checkInt(Char::hitMissIconForTest(), FloatingText::HIT_SUPR,
	         "hit() tracks HIT_SUPR for the surprise hit");

	// attack() hits (infinite accuracy) and damage() consumes the icon for
	// physical damage: base damageRoll is 1, no armor, no shield.
	check(attacker->attack(defender.get()), "the surprise attack lands");
	checkInt(defender->HP, 99, "the attack dealt the base 1 damage");
	check(sprite->calls.size() == 1 && sprite->last().withIcon,
	      "damage() pushed one icon status line");
	check(sprite->last().text == "1", "the floating number is the damage");
	checkInt(sprite->last().color, CharSprite::NEGATIVE,
	         "damage numbers are NEGATIVE");
	checkInt(sprite->last().icon, FloatingText::HIT_SUPR,
	         "the tracked hit reason became the damage icon");
	checkInt(Char::hitMissIconForTest(), -1,
	         "damage() consumes and resets hitMissIcon");
}

// 2. attack()'s miss branch: plain status without a tracked reason, the icon
// overload with one.
void testMissStatusSelection() {
	installLevel();
	const spd::Ref<Wave47TestChar> attacker = makeChar(0);
	attacker->invisible = 1;  // infinite accuracy
	const spd::Ref<Wave47TestChar> defender = makeChar(1);
	const spd::Ref<Wave47RecordingSprite> sprite =
		spd::makeRef<Wave47RecordingSprite>();
	sprite->link(*defender);

	// Focus on the defender: infinite evasion beats infinite accuracy.
	const spd::Ref<buffs::Wave47NamedBuff> focus =
		spd::makeRef<buffs::Wave47NamedBuff>(kFocusName);
	check(focus->attachTo(*defender), "Focus double attaches");
	check(!attacker->attack(defender.get()),
	      "infinite evasion beats infinite accuracy");
	check(sprite->calls.size() == 1 && !sprite->last().withIcon,
	      "no tracked reason -> the plain status line");
	checkInt(sprite->last().color, CharSprite::NEUTRAL,
	         "miss text is NEUTRAL");
	check(sprite->last().text == defender->defenseVerb().c_str(),
	      "the miss line is the defense verb");

	// The LiquidAgility tracker turns the same miss into an icon line.
	const spd::Ref<buffs::Wave47NamedBuff> liquid =
		spd::makeRef<buffs::Wave47NamedBuff>(kLiquidEvaName);
	check(liquid->attachTo(*defender), "LiquidAgility double attaches");
	check(!attacker->attack(defender.get()), "still a miss");
	check(sprite->calls.size() == 2 && sprite->last().withIcon,
	      "a tracked reason -> the icon status line");
	checkInt(sprite->last().icon, FloatingText::MISS_LIQ,
	         "the miss reason is MISS_LIQ");
	checkInt(Char::hitMissIconForTest(), -1,
	         "the miss line consumes and resets hitMissIcon");
}

// 3. Floating damage numbers: text, colour and icon per damage type.
void testFloatingDamageNumbers() {
	installLevel();
	const spd::Ref<Wave47TestChar> ch = makeChar(3);
	const spd::Ref<Wave47RecordingSprite> sprite =
		spd::makeRef<Wave47RecordingSprite>();
	sprite->link(*ch);

	// The physical default.
	ch->damage(5, Char::DamageSource("com.spdtest.wave47.Physical"));
	check(sprite->last().withIcon, "damage pushes an icon line");
	checkInt(sprite->last().icon, FloatingText::PHYS_DMG,
	         "physical damage defaults to PHYS_DMG");
	checkInt(sprite->last().color, CharSprite::NEGATIVE,
	         "damage numbers are NEGATIVE");
	check(sprite->last().text == "5", "the number is the damage");
	checkInt(ch->HP, 95, "the damage reached HP");

	// A Burning buff source.
	const spd::Ref<buffs::Wave47NamedBuff> burning =
		spd::makeRef<buffs::Wave47NamedBuff>(
			"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Burning");
	check(burning->attachTo(*ch), "Burning double attaches");
	ch->damage(6, Char::DamageSource(*burning));
	checkInt(sprite->last().icon, FloatingText::BURNING,
	         "a Burning source uses the BURNING icon");
	check(sprite->last().text == "6", "the Burning number is the damage");
	burning->detach();

	// An AntiMagic-resisted source (MagicalSleep is in AntiMagic.RESISTS and
	// has no later icon override).
	ch->damage(7, Char::DamageSource(
	                  "com.shatteredpixel.shatteredpixeldungeon.actors."
	                  "buffs.MagicalSleep"));
	checkInt(sprite->last().icon, FloatingText::MAGIC_DMG,
	         "an AntiMagic-resisted source uses MAGIC_DMG");

	// Shield absorption: the number is dmg + shielded, the pre-shield damage.
	const spd::Ref<buffs::Wave47ShieldBuff> shield =
		spd::makeRef<buffs::Wave47ShieldBuff>();
	check(shield->attachTo(*ch), "the shield attaches");
	const int32_t hpBefore = ch->HP;
	ch->damage(5, Char::DamageSource("com.spdtest.wave47.Shielded"));
	checkInt(ch->HP, hpBefore - 3, "the shield absorbed 2 of the 5");
	check(sprite->last().text == "5",
	      "the number is dmg + shielded (the full 5)");

	// A tracked hit reason on no-armor physical damage adds the extra row.
	const spd::Ref<Wave47TestChar> attacker = makeChar(0);
	attacker->invisible = 1;
	Char::hit(attacker.get(), ch.get(), false);
	checkInt(Char::hitMissIconForTest(), FloatingText::HIT_SUPR,
	         "the surprise hit is tracked again");
	ch->damage(9, Char::DamageSource(
	                  "com.shatteredpixel.shatteredpixeldungeon.actors."
	                  "buffs.LifeLink"));
	checkInt(sprite->last().icon, FloatingText::HIT_SUPR + 18,
	         "no-armor physical adds the +18 extra icon row");
	checkInt(Char::hitMissIconForTest(), -1, "the icon is consumed");
}

// 4. FloatingText's reason unwinding over ported Char state.
void testReasonIcons() {
	installLevel();
	const spd::Ref<Wave47TestChar> attacker = makeChar(0);
	const spd::Ref<Wave47TestChar> defender = makeChar(1);

	// A paralysed non-hero defender is a guaranteed hit, before any map.
	defender->paralysed = 1;
	checkInt(FloatingText::getHitReasonIcon(*attacker, 1.0f, *defender, 5.0f),
	         FloatingText::HIT_SUPR, "paralysed defender is a guaranteed hit");
	defender->paralysed = 0;

	// Hex on the defender: factor 0.8, unwound on the defence roll.
	const spd::Ref<buffs::Wave47NamedBuff> hexOnDefender =
		spd::makeRef<buffs::Wave47NamedBuff>(kHexName);
	check(hexOnDefender->attachTo(*defender), "Hex double attaches");
	checkInt(FloatingText::getHitReasonIcon(*attacker, 1.0f, *defender, 10.0f),
	         FloatingText::HIT_HEX, "Hex is the hit reason once unwound");
	hexOnDefender->detach();

	// Hex on the attacker: the miss-side reduction.
	const spd::Ref<buffs::Wave47NamedBuff> hexOnAttacker =
		spd::makeRef<buffs::Wave47NamedBuff>(kHexName);
	check(hexOnAttacker->attachTo(*attacker), "Hex double attaches");
	checkInt(FloatingText::getMissReasonIcon(*attacker, 10.0f, *defender, 1.0f),
	         FloatingText::MISS_HEX, "Hex on the attacker is the miss reason");
	hexOnAttacker->detach();

	// Infinite evasion + LiquidAgility: guaranteed MISS_LIQ.
	const spd::Ref<buffs::Wave47NamedBuff> liquid =
		spd::makeRef<buffs::Wave47NamedBuff>(kLiquidEvaName);
	check(liquid->attachTo(*defender), "LiquidAgility double attaches");
	checkInt(FloatingText::getMissReasonIcon(
	             *attacker, 1.0f, *defender,
	             static_cast<float>(Char::INFINITE_EVASION)),
	         FloatingText::MISS_LIQ,
	         "infinite evasion + LiquidAgility is MISS_LIQ");
	liquid->detach();

	// No modifiers: Java's no-icon value.
	checkInt(FloatingText::getHitReasonIcon(*attacker, 2.0f, *defender, 3.0f),
	         -1, "no modifiers -> no hit icon");
	checkInt(FloatingText::getMissReasonIcon(*attacker, 3.0f, *defender, 2.0f),
	         -1, "no modifiers -> no miss icon");
}

// 5. The Item::emitter() seam.
void testItemEmitter() {
	const spd::Ref<items::Item> item = spd::makeRef<items::Item>();
	check(item->emitter() == nullptr, "the base Item has no emitter");
}

}  // namespace

int main() {
	// The headless defaults the sprite maths relies on.
	spd::game::com::watabou::noosa::Camera::main = nullptr;
	spd::game::com::shatteredpixel::shatteredpixeldungeon::scenes::PixelScene::
		defaultZoom = 1.0f;
	spd::game::com::watabou::noosa::Game::elapsed = 0.0f;

	testHitMissIconTracking();
	testMissStatusSelection();
	testFloatingDamageNumbers();
	testReasonIcons();
	testItemEmitter();

	if (g_failures == 0) {
		std::printf("OK: %d checks\n", g_checks);
		return 0;
	}
	std::fprintf(stderr, "%d of %d checks failed\n", g_failures, g_checks);
	return 1;
}
