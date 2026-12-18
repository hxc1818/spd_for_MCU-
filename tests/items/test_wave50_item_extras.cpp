// Tests for Wave 50 lane C: the two per-item emitter() overrides, the
// HeroDisguise avatar branch and the read-only Item::image() accessor the
// WndUseTrinity button icons read.
//
// WHAT THIS PINS
//  1. Item::image() is const: a const Item& (the shape window code and tests
//     see) reads the sprite id, and ItemSprite built from that id frames the
//     same sheet cell.
//  2. CeremonialCandle::emitter(): an unlit candle emits nothing (Item's
//     null); an aflame one returns a fresh Emitter at (6, 0), fillTarget off,
//     pouring ElmoParticle's light-mode factory (Java :112-120).
//  3. MagesStaff::emitter(): no wand -> null; an imbued staff -> a fresh
//     Emitter at (12.5, 3) with fillTarget off (Java :365-372). The factory
//     pour is the documented seam (Wand::staffFx takes no particle yet), so
//     the emitter is deliberately not asserted to be pouring.
//  4. HeroDisguise (Java :57-68): fx without a hero or without a sprite does
//     nothing; with a real HeroSprite it picks a random HeroClass different
//     from the hero's own (once), disguises the sprite, and a class restored
//     from the save bundle is never re-rolled. detach() restores the hero's
//     own class. icon() is BuffIndicator.DISGUISE.
//
// No gtest: plain checks and a nonzero exit, following tests/items/
// test_mages_staff.cpp.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/CeremonialCandle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BuffIndicator.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace items = spdn::items;
namespace melee = items::weapon::melee;
namespace wands = items::wands;
namespace buffs = spdn::actors::buffs;
namespace hero_ns = spdn::actors::hero;
namespace levels = spdn::levels;
namespace sprites = spdn::sprites;
namespace actor_sprites = spdn::actors::sprites;
namespace watabou = spd::game::com::watabou;
namespace noosa = watabou::noosa;
namespace particles = watabou::noosa::particles;

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
	++g_checks;
	if (!ok) {
		std::fprintf(stderr, "FAIL: %s\n", what);
		++g_failures;
	}
}

void checkEq(long long got, long long want, const char* what) {
	++g_checks;
	if (got != want) {
		std::fprintf(stderr, "FAIL: %s (got %lld, want %lld)\n", what, got,
		             want);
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

// A concrete Item: image() only reads image_, so the base body is enough.
class ProbeItem : public items::Item {};

// Minimal concrete Level: setSize() fills the arrays the sprite maths reads.
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave50LaneCLevel";
	}
};

hero_ns::Hero* g_heroForProvider = nullptr;

spdn::actors::Char* heroCharProvider() {
	return g_heroForProvider;
}

// A blank world: empty scheduler/quickslot, one level and one hero.
struct World {
	spd::Ref<TestLevel> level;
	spd::Ref<hero_ns::Hero> hero;

	World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::actors::Actor::clear();
		spdn::Dungeon::quickslot.reset();

		level = spd::makeRef<TestLevel>();
		level->setSize(11, 11);
		spdn::Dungeon::level = level;

		hero = spd::makeRef<hero_ns::Hero>();
		spdn::Dungeon::hero = hero;
		g_heroForProvider = hero.get();
		spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
	}
	~World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		g_heroForProvider = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		spdn::actors::Actor::clear();
	}
};

// ---------------------------------------------------------------------------
// 1. Item::image(), the read-only accessor WndUseTrinity's icons read
// ---------------------------------------------------------------------------
void testImageAccessor() {
	ProbeItem item;
	item.image_ = sprites::ItemSpriteSheet::GOLD;
	const items::Item& equipped = item;
	checkEq(equipped.image(), sprites::ItemSpriteSheet::GOLD,
	        "a const Item& reads its sprite id through image()");
	checkEq(item.image(), sprites::ItemSpriteSheet::GOLD,
	        "image() on a mutable item returns the same id");

	// The icon path: the id feeds an ItemSprite, which frames that sheet cell.
	const spd::Ref<noosa::Texture> itemsTex = spd::makeRef<noosa::Texture>(
		spd::makeRef<noosa::Bitmap>(256, 512, 0u));
	const spd::Ref<noosa::Texture> iconsTex = spd::makeRef<noosa::Texture>(
		spd::makeRef<noosa::Bitmap>(128, 64, 0u));
	sprites::ItemSpriteSheet::init(itemsTex, iconsTex);

	const watabou::utils::RectF* const goldFrame =
		sprites::ItemSpriteSheet::film.get(equipped.image());
	check(goldFrame != nullptr, "the item's image id has a sheet frame");
	if (goldFrame != nullptr) {
		sprites::ItemSprite icon(equipped.image(), nullptr);
		checkNear(icon.frame().left, goldFrame->left,
		          "the icon frames the item's sheet column");
		checkNear(icon.frame().top, goldFrame->top,
		          "the icon frames the item's sheet row");
	}
}

// ---------------------------------------------------------------------------
// 2. CeremonialCandle::emitter() (Java :112-120)
// ---------------------------------------------------------------------------
void testCandleEmitter() {
	items::quest::CeremonialCandle candle;

	std::unique_ptr<particles::Emitter> unlit(candle.emitter());
	check(unlit == nullptr, "an unlit candle emits nothing (Item's null)");

	candle.aflame = true;
	std::unique_ptr<particles::Emitter> lit(candle.emitter());
	check(lit != nullptr, "an aflame candle returns an emitter");
	if (lit != nullptr) {
		checkNear(lit->x, 6.0f, "candle emitter x = 6");
		checkNear(lit->y, 0.0f, "candle emitter y = 0");
		check(!lit->fillTarget, "candle emitter does not fill the target");
		check(lit->on, "candle emitter is pouring the flame factory");
	}

	std::unique_ptr<particles::Emitter> again(candle.emitter());
	check(again != nullptr && again.get() != lit.get(),
	      "each call returns a fresh emitter, like Java's new Emitter()");

	check(spdn::effects::particles::ElmoParticle::FACTORY != nullptr,
	      "ElmoParticle's factory is installed");
	check(spdn::effects::particles::ElmoParticle::FACTORY->lightMode(),
	      "Elmo particles are drawn in light mode");
}

// ---------------------------------------------------------------------------
// 3. MagesStaff::emitter() (Java :365-372)
// ---------------------------------------------------------------------------
void testStaffEmitter() {
	melee::MagesStaff bare;
	std::unique_ptr<particles::Emitter> none(bare.emitter());
	check(none == nullptr, "a staff with no wand emits nothing");

	const spd::Ref<wands::WandOfMagicMissile> wand =
		spd::makeRef<wands::WandOfMagicMissile>();
	melee::MagesStaff staff(wand);
	std::unique_ptr<particles::Emitter> staffEmitter(staff.emitter());
	check(staffEmitter != nullptr, "an imbued staff returns an emitter");
	if (staffEmitter != nullptr) {
		checkNear(staffEmitter->x, 12.5f, "staff emitter x = 12.5");
		checkNear(staffEmitter->y, 3.0f, "staff emitter y = 3");
		check(!staffEmitter->fillTarget,
		      "staff emitter does not fill the target");
	}

	std::unique_ptr<particles::Emitter> second(staff.emitter());
	check(second != nullptr && second.get() != staffEmitter.get(),
	      "each call returns a fresh emitter, like Java's new Emitter()");
}

// ---------------------------------------------------------------------------
// 4. HeroDisguise::fx / icon (Java :48-51, :57-68)
// ---------------------------------------------------------------------------
void testDisguise() {
	checkEq(static_cast<long long>(
	            spd::makeRef<buffs::HeroDisguise>()->icon()),
	        static_cast<long long>(spdn::ui::BuffIndicator::DISGUISE),
	        "the buff icon is BuffIndicator.DISGUISE");

	// No sprite: Java's `target.sprite instanceof HeroSprite` is false.
	{
		World world;
		world.hero->heroClass = hero_ns::HeroClass::MAGE;
		const spd::Ref<buffs::HeroDisguise> disguise =
			spd::makeRef<buffs::HeroDisguise>();
		check(disguise->attachTo(*world.hero), "the disguise attaches");
		check(world.hero->buff(
		          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
		          "HeroDisguise") != nullptr,
		      "the hero owns the disguise buff");
		check(!disguise->getDisguise().has_value(),
		      "no sprite: no disguise class is chosen at attach");
		disguise->fx(true);
		check(!disguise->getDisguise().has_value(),
		      "fx(true) without a sprite does nothing");
		disguise->detach();
	}

	// A real HeroSprite: the class is rolled once, never the hero's own.
	{
		World world;
		world.hero->heroClass = hero_ns::HeroClass::MAGE;
		const spd::Ref<buffs::HeroDisguise> disguise =
			spd::makeRef<buffs::HeroDisguise>();

		// The sprite links itself to Dungeon.hero; attach afterwards so fx()
		// is not re-entered from inside the HeroSprite constructor.
		actor_sprites::HeroSprite sprite;

		check(disguise->attachTo(*world.hero), "the disguise attaches");
		check(disguise->getDisguise().has_value(),
		      "a HeroSprite triggers the disguise roll");
		if (disguise->getDisguise().has_value()) {
			const hero_ns::HeroClass chosen = *disguise->getDisguise();
			check(chosen != hero_ns::HeroClass::MAGE,
			      "the disguise differs from the hero's own class");
			check(static_cast<int>(chosen) >= 0 &&
			          static_cast<int>(chosen) < hero_ns::HERO_CLASS_COUNT,
			      "the disguise is one of the six hero classes");

			// A second fx keeps the remembered class (Java's cls != null).
			disguise->fx(true);
			checkEq(static_cast<long long>(*disguise->getDisguise()),
			        static_cast<long long>(chosen),
			        "a second fx does not re-roll the disguise");
		}

		// detach restores the hero's own class on the sprite; the remembered
		// disguise class stays for the next attach.
		const bool hadClass = disguise->getDisguise().has_value();
		const hero_ns::HeroClass remembered = hadClass
			? *disguise->getDisguise()
			: hero_ns::HeroClass::WARRIOR;
		disguise->detach();
		checkEq(static_cast<long long>(disguise->getDisguise().value_or(
		           hero_ns::HeroClass::WARRIOR)),
		        static_cast<long long>(remembered),
		        "detach restores the hero class but keeps the remembered one");
	}

	// A saved disguise is restored, not re-rolled.
	{
		spd::Bundle bundle;
		bundle.putEnum("class", "ROGUE");
		const spd::Ref<buffs::HeroDisguise> disguise =
			spd::makeRef<buffs::HeroDisguise>();
		disguise->restoreFromBundle(bundle);
		check(disguise->getDisguise() == hero_ns::HeroClass::ROGUE,
		      "restoreFromBundle reads Java's \"class\" key");

		World world;
		world.hero->heroClass = hero_ns::HeroClass::CLERIC;
		actor_sprites::HeroSprite sprite;
		check(disguise->attachTo(*world.hero), "the restored disguise attaches");
		check(disguise->getDisguise() == hero_ns::HeroClass::ROGUE,
		      "a known disguise is not re-rolled on attach");
		disguise->detach();
	}
}

}  // namespace

int main() {
	testImageAccessor();
	testCandleEmitter();
	testStaffEmitter();
	testDisguise();

	if (g_failures == 0) {
		std::printf("test_wave50_item_extras: all %d checks passed\n",
		            g_checks);
		return 0;
	}
	std::fprintf(stderr, "test_wave50_item_extras: %d of %d checks FAILED\n",
	             g_failures, g_checks);
	return 1;
}
