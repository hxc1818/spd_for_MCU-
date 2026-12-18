// Tests for the Wave 48 lane A effect call-site closures.
//
// WHAT THIS PINS
//  1. Mob::defenseProc spawns the surprise effect through the ported effect
//     classes: Surprise when the attacker has no Preparation, Wound when it
//     does (Java Mob.java:862-866), and nothing when the mob has no sprite
//     (Wound::hit keeps Java's null-sprite guard headless).
//  2. ItemSprite::view(Item) adopts Item::emitter() and attaches it to the
//     sprite's parent group; re-viewing erases the old emitter (Java's
//     Group.erase keeps `length` but nulls the slot) so the group holds
//     exactly one emitter for the sprite, and a plain Item detaches it.
//  3. ScrollingGridPane::GridItem's icon copy is typed for ItemSprite sources:
//     the glow survives (Image::copy alone would drop it without RTTI), while
//     an Image source still copies the base frame state.
//
// No gtest, no RTTI, no exceptions: plain checks and a nonzero exit on failure.

#include <cstdio>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Preparation.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Effects.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Surprise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Wound.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/ScrollingGridPane.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"

namespace {

namespace game = spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = game::actors;
namespace buffs = actors::buffs;
namespace effects = game::effects;
namespace items = game::items;
namespace levels = game::levels;
namespace mobs = actors::mobs;
namespace sprites = game::sprites;
namespace ui = game::ui;
namespace noosa = spd::game::com::watabou::noosa;
namespace particles = noosa::particles;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(int got, int want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %d, want %d)\n", what, got, want);
		++g_failures;
	}
}

void checkNear(float got, float want, const char* what) {
	++g_checks;
	const float diff = got - want;
	const float dist = diff < 0.0f ? -diff : diff;
	if (dist > 1e-4f) {
		std::fprintf(stderr, "FAIL: %s (got %f, want %f)\n", what,
		             static_cast<double>(got), static_cast<double>(want));
		++g_failures;
	}
}

// ------------------------------------------------------------- fixtures --

// The smallest concrete Mob.
class TestMob : public mobs::Mob {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave48.TestMob";
	}
};

// A hero stand-in for Dungeon::heroChar(): not a real Hero, just the Char the
// surprise test compares against.
class TestHero : public actors::Char {
public:
	const char* javaClassName() const override {
		return "com.spdtest.wave48.TestHero";
	}
	bool act() override { return false; }
	bool canSurpriseAttack() override { return true; }
};

// Level is abstract; the smallest concrete floor.
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.wave48.TestLevel";
	}
};

// The shape every Java Item emitter() override has (Armor, CeremonialCandle,
// HolyLance...): a fresh Emitter per call, adopted by whoever attaches it.
class EmitterItem : public items::Item {
public:
	particles::Emitter* emitter() override {
		return new particles::Emitter();
	}
};

// Exposes the protected emitter mirror.
class ProbeItemSprite : public sprites::ItemSprite {
public:
	ProbeItemSprite() = default;
	using ItemSprite::ItemSprite;

	particles::Emitter* emitterPtr() const { return emitter; }
};

actors::Char*& heroSlot() {
	static actors::Char* hero = nullptr;
	return hero;
}

actors::Char* heroProvider() {
	return heroSlot();
}

void resetWorld() {
	actors::Actor::clear();
	game::Dungeon::level = nullptr;
	game::Dungeon::hero = nullptr;
	game::Dungeon::setHeroCharProvider(nullptr);
	heroSlot() = nullptr;
}

// --------------------------------------------- 1: Wound from a mob hit --

void testWoundFromMobHit() {
	resetWorld();

	// A real effects sheet so the Wound has Java's frame size.
	auto sheet = spd::makeRef<noosa::Texture>(
	    spd::makeRef<noosa::Bitmap>(64, 64, 0xFFFFFFFFu));
	effects::Effects::setTexture(sheet);

	auto level = spd::makeRef<TestLevel>();
	level->setSize(8, 8);
	game::Dungeon::level = level;

	auto group = spd::makeRef<noosa::Group>();
	auto sprite = spd::makeRef<actors::sprites::CharSprite>();
	group->add(sprite);

	auto mob = spd::makeRef<TestMob>();
	// Mob declares sprite() as a method, which hides Char's sprite field;
	// go through the Char base to set the back-reference.
	static_cast<actors::Char&>(*mob).sprite = sprite.get();
	mob->pos = 27;
	mob->HP = 10;
	mob->HT = 10;
	mob->enemySeen = false;

	auto hero = spd::makeRef<TestHero>();
	hero->pos = 28;
	hero->HP = 10;
	hero->HT = 10;
	heroSlot() = hero.get();
	game::Dungeon::setHeroCharProvider(&heroProvider);

	// No Preparation on the attacker: Java takes the Surprise branch.
	{
		const int before = group->length;
		const int32_t returned = mob->defenseProc(hero.get(), 3);
		checkEq(returned, 3, "defenseProc returns Char::defenseProc's damage");
		checkEq(group->length, before + 1,
		        "a surprised mob spawns one effect");
		auto* const spawned = static_cast<effects::Surprise*>(
		    group->get(group->length - 1).get());
		check(spawned->alive, "the spawned effect is a live Surprise");
	}

	// Preparation on the attacker: Java takes the Wound branch.
	auto prep = spd::makeRef<buffs::Preparation>();
	check(prep->attachTo(*hero), "Preparation attaches to the hero stand-in");
	{
		const int before = group->length;
		mob->defenseProc(hero.get(), 3);
		checkEq(group->length, before + 1,
		        "a prepared attacker spawns a Wound");
		auto* const spawned =
		    static_cast<effects::Wound*>(group->get(group->length - 1).get());
		check(spawned->alive, "the spawned Wound is alive");
		checkNear(spawned->angle, 0.0f, "Wound::hit(ch) uses angle 0");
	}

	// Headless: no sprite means Wound::hit's null guard skips the spawn.
	static_cast<actors::Char&>(*mob).sprite = nullptr;
	{
		const int before = group->length;
		mob->defenseProc(hero.get(), 3);
		checkEq(group->length, before,
		        "no sprite: the effect is a headless no-op");
	}

	effects::Effects::setTexture(nullptr);
	resetWorld();
}

// ---------------------------------------- 2: Item emitter attachment --

void testItemEmitterAttach() {
	auto parent = spd::makeRef<noosa::Group>();
	auto sprite = spd::makeRef<ProbeItemSprite>();
	parent->add(sprite);
	checkEq(parent->length, 1, "the sprite starts as the group's only child");

	EmitterItem item;
	sprite->view(&item);
	check(sprite->emitterPtr() != nullptr,
	      "view(Item) attaches the item's emitter");
	checkEq(parent->length, 2, "the emitter joins the sprite's parent group");
	check(parent->get(1).get() == sprite->emitterPtr(),
	      "the group holds the same emitter the sprite mirrors");
	check(sprite->emitterPtr()->parent == parent.get(),
	      "the emitter's parent is the sprite's group");

	// Re-viewing the same item: Java's view(int) killAndErase()s the old
	// emitter through Group.erase (nulls the slot, keeps length), so add()
	// reuses the hole and the group still holds EXACTLY ONE emitter for the
	// sprite.
	sprite->view(&item);
	check(sprite->emitterPtr() != nullptr,
	      "re-viewing attaches the new emitter");
	checkEq(parent->length, 2, "re-viewing keeps one emitter slot");
	int emitterSlots = 0;
	for (int i = 0; i < parent->length; i++) {
		const spd::Ref<noosa::Gizmo> member = parent->get(i);
		if (member != nullptr && member.get() == sprite->emitterPtr()) {
			++emitterSlots;
		}
	}
	checkEq(emitterSlots, 1, "the group holds exactly one emitter for the sprite");

	// The base Item hands back no emitter: view() killAndErase()s the old one.
	// Java's erase leaves a null hole, so length stays but the emitter is
	// gone -- assert on the slot, not on the length counter.
	items::Item plain;
	sprite->view(&plain);
	check(sprite->emitterPtr() == nullptr,
	      "a plain item attaches no emitter");
	check(parent->get(1) == nullptr,
	      "Java's erase nulls the old emitter's slot");
	checkEq(parent->countLiving(), 1, "only the sprite is left alive");
}

// ----------------------------------------- 3: typed grid icon copy --

void testGridTypedIconCopy() {
	sprites::ItemSprite::Glowing glow(0x3366FF, 0.5f);

	auto source = spd::makeRef<sprites::ItemSprite>();
	source->frame(sprites::ItemSpriteSheet::SOMETHING);
	source->glow(&glow);

	// The typed create() overload is the no-RTTI stand-in for Java's
	// `icon instanceof ItemSprite` in GridItem's constructor.
	auto gridItem = ui::ScrollingGridPane::GridItem::create(source);
	checkEq(gridItem->length, 2, "grid item is bg + icon");
	auto copied = gridItem->get(1);
	auto* const typed = static_cast<sprites::ItemSprite*>(copied.get());
	check(typed->glowing() == &glow,
	      "the typed copy carries the source glow");
	checkNear(typed->width, source->width, "the typed copy keeps the width");
	checkNear(typed->height, source->height, "the typed copy keeps the height");

	// An Image source still goes through the untyped copy.
	auto plain = spd::makeRef<noosa::Image>();
	plain->setTexture(
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(16, 16, 0u)));
	plain->frame(0, 0, 5, 7);
	checkNear(plain->width, 5.0f, "the plain source is 5 wide");
	auto plainItem = ui::ScrollingGridPane::GridItem::create(plain);
	auto plainCopy = plainItem->get(1);
	auto* const copiedImage = static_cast<noosa::Image*>(plainCopy.get());
	checkNear(copiedImage->width, 5.0f, "the untyped copy carries the width");
	checkNear(copiedImage->height, 7.0f,
	          "the untyped copy carries the height");
}

}  // namespace

int main() {
	sprites::ItemSpriteSheet::init(
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(256, 512, 0u)),
	    spd::makeRef<noosa::Texture>(spd::makeRef<noosa::Bitmap>(128, 64, 0u)));

	testWoundFromMobHit();
	testItemEmitterAttach();
	testGridTypedIconCopy();

	if (g_failures != 0) {
		std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
		return 1;
	}
	std::printf("wave48 effect sites: all %d checks passed\n", g_checks);
	return 0;
}
