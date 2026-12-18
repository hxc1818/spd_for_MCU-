// SPD-MCU -- Wave 51 lane B tests: the MagesStaff staff-particle factory,
// the HeroDisguise-aware hero avatar and the Trinity body-button icon.
//
// WHAT THIS PINS
//  1. MagesStaff::emitter() pours its factory at 0.1f (Java :365-372) and the
//     factory's lightMode() answers Java's wand blacklist (:500-508): the
//     default wand family draws in light mode, the five listed wands do not.
//  2. MagesStaff::StaffParticle / Wand::staffFx(StaffParticle&) (Java
//     MagesStaff :488-560, Wand :450-456): a spawned particle is white,
//     semi-transparent, has speed 2 and is radiated 0.5 away from the spawn
//     point; update() interpolates its size from minSize to maxSize by
//     left/lifespan; a dead particle is reused instead of adding a new one.
//  3. HeroSprite::avatar(Hero&) (Java :177-183): without a disguise it uses
//     hero.heroClass, with a HeroDisguise it uses the saved disguise class,
//     and both use Hero::tier() as the armor tier.
//  4. WndUseTrinity's BODY icon reads the equipped weapon's image (Java
//     :156-160), and the BODY click copies that image onto the temporary
//     WornShortsword before Enchanting.show slices it (Java :141-146) --
//     Item::setImage is the write half of Java's public image field.
//
// NOT CONSTRUCTED: the StatusPane refresh (HeroDisguise::updateAvatar) needs a
// live GameScene HUD, which the headless harness does not build; the scene
// hook is documented in HeroDisguise.cpp.
//
// No gtest: plain checks, int main returning nonzero on failure, following
// tests/ui/test_banner.cpp.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>

#include "hal/hal.h"
#include "hal_stub.h"

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/HeroDisguise.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/abilities/cleric/Trinity.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Enchanting.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/ClothArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/WarriorArmor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/enchantments/Crystal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/MagesStaff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/melee/WornShortsword.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfDisintegration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/wands/WandOfMagicMissile.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/HeroSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/RedButton.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndUseTrinity.h"
#include "game/com/watabou/noosa/Bitmap.h"
#include "game/com/watabou/noosa/Game.h"
#include "game/com/watabou/noosa/Group.h"
#include "game/com/watabou/noosa/Image.h"
#include "game/com/watabou/noosa/Scene.h"
#include "game/com/watabou/noosa/Texture.h"
#include "game/com/watabou/noosa/particles/Emitter.h"
#include "game/com/watabou/utils/BitmapCache.h"
#include "game/com/watabou/utils/RectF.h"

namespace {

namespace spdn =
	spd::game::com::shatteredpixel::shatteredpixeldungeon;
namespace actors = spdn::actors;
namespace hero_ns = actors::hero;
namespace cleric = hero_ns::abilities::cleric;
namespace buffs = actors::buffs;
namespace items = spdn::items;
namespace melee = items::weapon::melee;
namespace wands = items::wands;
namespace sprites = spdn::sprites;
namespace actor_sprites = actors::sprites;
namespace effects = spdn::effects;
namespace windows = spdn::windows;
namespace ui = spdn::ui;
namespace levels = spdn::levels;
namespace noosa = spd::game::com::watabou::noosa;
namespace particles = noosa::particles;
namespace wutils = spd::game::com::watabou::utils;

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

// Minimal concrete Level: setSize() fills the arrays HeroSprite::place reads.
class TestLevel : public levels::Level {
public:
	bool build() override { return true; }
	void createMobs() override {}
	void createItems() override {}
	const char* javaClassName() const override {
		return "com.spdtest.Wave51LaneBLevel";
	}
};

hero_ns::Hero* g_heroForProvider = nullptr;

actors::Char* heroCharProvider() {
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
		actors::Actor::clear();
		spdn::Dungeon::quickslot.reset();

		level = spd::makeRef<TestLevel>();
		level->setSize(11, 11);
		spdn::Dungeon::level = level;

		hero = spd::makeRef<hero_ns::Hero>();
		hero->pos = 40;
		spdn::Dungeon::hero = hero;
		g_heroForProvider = hero.get();
		spdn::Dungeon::setHeroCharProvider(&heroCharProvider);
	}
	~World() {
		spdn::Dungeon::setHeroCharProvider(nullptr);
		g_heroForProvider = nullptr;
		spdn::Dungeon::hero = nullptr;
		spdn::Dungeon::level = nullptr;
		actors::Actor::clear();
	}
};

// ---------------------------------------------------------------------------
// 1-2. StaffParticleFactory and Wand::staffFx(StaffParticle&)
// ---------------------------------------------------------------------------
void testStaffParticles() {
	const spd::Ref<wands::WandOfMagicMissile> wand =
		spd::makeRef<wands::WandOfMagicMissile>();
	melee::MagesStaff staff(wand);

	// emitter(): the pour is wired (Java :370).
	{
		std::unique_ptr<particles::Emitter> emitter(staff.emitter());
		check(emitter != nullptr, "an imbued staff returns an emitter");
		if (emitter != nullptr) {
			check(emitter->on, "the staff emitter pours its factory");
			checkNear(emitter->x, 12.5f, "staff emitter x = 12.5");
			checkNear(emitter->y, 3.0f, "staff emitter y = 3");
			check(!emitter->fillTarget,
			      "staff emitter does not fill the target");
		}
	}

	// lightMode(): Java's five-wand blacklist (:500-508).
	{
		melee::MagesStaff::StaffParticleFactory factory(staff);
		check(factory.lightMode(),
		      "the default wand family draws staff particles in light mode");

		const spd::Ref<wands::WandOfDisintegration> dark =
			spd::makeRef<wands::WandOfDisintegration>();
		melee::MagesStaff darkStaff(dark);
		melee::MagesStaff::StaffParticleFactory darkFactory(darkStaff);
		check(!darkFactory.lightMode(),
		      "WandOfDisintegration draws staff particles without light "
		      "mode");
	}

	// The particle: Wand::staffFx applies colour, alpha, lifespan, speed,
	// size and the radiate step (Java Wand :450-456).
	{
		particles::Emitter emitter;
		emitter.pos(12.5f, 3.0f);
		melee::MagesStaff::StaffParticleFactory factory(staff);

		factory.emit(emitter, 0, 12.5f, 3.0f);
		checkEq(emitter.length, 1, "the factory adds one particle");
		const spd::Ref<noosa::Gizmo> member = emitter.get(0);
		check(member != nullptr, "the emitter holds the particle");
		if (member == nullptr) return;

		melee::MagesStaff::StaffParticle* const particle =
			static_cast<melee::MagesStaff::StaffParticle*>(member.get());
		checkNear(particle->am, 0.3f, "staffFx sets alpha 0.3");
		checkNear(particle->rm, 0.0f, "staffFx uses the additive colour path");
		checkNear(particle->ra, 1.0f, "staffFx sets red 1");
		checkNear(particle->ga, 1.0f, "staffFx sets green 1");
		checkNear(particle->ba, 1.0f, "staffFx sets blue 1");
		checkNear(particle->speed.length(), 2.0f,
		          "staffFx gives the speed a length of 2");
		const float dx = particle->x - 12.5f;
		const float dy = particle->y - 3.0f;
		checkNear(std::sqrt(dx * dx + dy * dy), 0.5f,
		          "staffFx radiates the particle 0.5 from the spawn point");
		checkNear(particle->sizeJitter, 0.0f,
		          "sizeJitter starts at Java's 0");

		// update(): size = min + (left/lifespan)*(max-min), with jitter 0.
		noosa::Game::elapsed = 0.25f;
		particle->update();
		checkNear(particle->scale.x, 1.75f,
		          "update interpolates the size from 1 to 2 over the "
		          "lifespan");

		// A dead particle is reused, not duplicated (Java's
		// getFirstAvailable(StaffParticle.class) branch).
		particle->kill();
		factory.emit(emitter, 1, 12.5f, 3.0f);
		checkEq(emitter.length, 1, "a dead particle is recycled");
		check(emitter.get(0).get() == member.get(),
		      "the recycled particle is the same member");
		check(member->exists, "reset() revives the recycled particle");
		noosa::Game::elapsed = 0.0f;
	}
}

// ---------------------------------------------------------------------------
// 3. HeroSprite::avatar(Hero&) consults HeroDisguise and Hero::tier()
// ---------------------------------------------------------------------------

// Distinct placeholder hero sheets so the avatar's texture choice is
// observable (Texture::get caches one Texture per asset path).
std::shared_ptr<noosa::Bitmap> heroSheetLoader(const std::string&) {
	return std::make_shared<noosa::Bitmap>(96, 240, 0xFF404040u);
}

void testDisguisedAvatar() {
	World world;
	world.hero->heroClass = hero_ns::HeroClass::MAGE;

	wutils::BitmapCache::setLoader(&heroSheetLoader);

	const spd::Ref<noosa::Image> mageAvatar =
		actor_sprites::HeroSprite::avatar(*world.hero);
	check(mageAvatar != nullptr, "the avatar image is built");
	check(mageAvatar->texture ==
	          noosa::Texture::get(actor_sprites::HeroSprite::sheetFor(
	              hero_ns::HeroClass::MAGE)),
	      "without a disguise the avatar uses hero.heroClass");

	// Hero::tier() is the armor tier (a cloth armor is tier 1).
	world.hero->belongings.armor_ = spd::makeRef<items::armor::ClothArmor>();
	checkEq(world.hero->tier(), 1, "cloth armor puts the hero at tier 1");
	const spd::Ref<noosa::Image> tieredAvatar =
		actor_sprites::HeroSprite::avatar(*world.hero);
	check(tieredAvatar->frame().top != mageAvatar->frame().top,
	      "the avatar frame follows Hero::tier()");

	// A saved disguise is consulted instead of hero.heroClass.
	const spd::Ref<buffs::HeroDisguise> disguise =
		spd::makeRef<buffs::HeroDisguise>();
	spd::Bundle bundle;
	bundle.putEnum("class", "ROGUE");
	disguise->restoreFromBundle(bundle);
	check(disguise->getDisguise() == hero_ns::HeroClass::ROGUE,
	      "the disguise class is restored from the save");
	check(disguise->attachTo(*world.hero), "the disguise attaches");
	check(world.hero->buff(
	          "com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	          "HeroDisguise") != nullptr,
	      "the hero owns the disguise buff");

	const spd::Ref<noosa::Image> disguisedAvatar =
		actor_sprites::HeroSprite::avatar(*world.hero);
	check(disguisedAvatar->texture ==
	          noosa::Texture::get(actor_sprites::HeroSprite::sheetFor(
	              hero_ns::HeroClass::ROGUE)),
	      "with a disguise the avatar uses HeroDisguise.getDisguise()");
	check(disguisedAvatar->texture != mageAvatar->texture,
	      "the disguised avatar differs from the mage sheet");

	disguise->detach();
	wutils::BitmapCache::setLoader(nullptr);
}

// ---------------------------------------------------------------------------
// 4. WndUseTrinity's body icon and the BODY click's image copy
// ---------------------------------------------------------------------------

spd::Ref<noosa::Scene> g_scene;

spd::Ref<noosa::Scene> sceneFactory() {
	g_scene = spd::makeRef<noosa::Scene>();
	return g_scene;
}

void testTrinityBody() {
	World world;
	world.hero->ready_ = true;

	const spd::Ref<items::armor::WarriorArmor> armor =
		spd::makeRef<items::armor::WarriorArmor>();
	world.hero->belongings.armor_ = armor;
	armor->charge = 200.0f;

	const spd::Ref<cleric::Trinity> trinity =
		spd::makeRef<cleric::Trinity>();
	world.hero->armorAbility = trinity;
	const spd::Ref<items::weapon::enchantments::Crystal> crystal =
		spd::makeRef<items::weapon::enchantments::Crystal>();
	trinity->setForm(cleric::Trinity::Form::BODY, crystal);

	const spd::Ref<melee::WornShortsword> sword =
		spd::makeRef<melee::WornShortsword>();
	// A public, non-default sheet cell so the icon/frame checks are meaningful.
	sword->setImage(sprites::ItemSpriteSheet::GOLD);
	world.hero->belongings.weapon_ = sword;

	// The items sheet the icon and the enchant glow slice.
	const spd::Ref<noosa::Texture> itemsTex = spd::makeRef<noosa::Texture>(
		spd::makeRef<noosa::Bitmap>(256, 512, 0u));
	const spd::Ref<noosa::Texture> iconsTex = spd::makeRef<noosa::Texture>(
		spd::makeRef<noosa::Bitmap>(128, 64, 0u));
	sprites::ItemSpriteSheet::init(itemsTex, iconsTex);

	const spd::Ref<windows::WndUseTrinity> wnd =
		spd::makeRef<windows::WndUseTrinity>(*trinity, *armor);
	g_scene->add(wnd);

	// Only a body form is imbued, so the body button is child 5.
	const spd::Ref<noosa::Gizmo> child = wnd->get(5);
	check(child != nullptr, "the body button exists");
	if (child == nullptr) {
		wnd->hide();
		return;
	}
	ui::RedButton* const button = static_cast<ui::RedButton*>(child.get());
	const spd::Ref<noosa::Image> icon = button->icon();
	check(icon != nullptr, "the body button has an icon");
	const wutils::RectF* const equippedFrame =
		sprites::ItemSpriteSheet::film.get(sword->image());
	check(equippedFrame != nullptr, "the equipped image has a sheet frame");
	if (icon != nullptr && equippedFrame != nullptr) {
		checkNear(icon->frame().left, equippedFrame->left,
		          "the body icon frames the equipped weapon's column");
		checkNear(icon->frame().top, equippedFrame->top,
		          "the body icon frames the equipped weapon's row");
	}

	// A sprite in a group: Enchanting.show adds its glow there, with the
	// frame of the image the BODY click copied.
	const spd::Ref<actor_sprites::HeroSprite> sprite =
		spd::makeRef<actor_sprites::HeroSprite>();
	const spd::Ref<noosa::Group> glowParent = spd::makeRef<noosa::Group>();
	glowParent->add(sprite);
	checkEq(glowParent->length, 1, "the sprite is in the glow group");

	const float chargeBefore = armor->charge;
	wnd->useBodyForm(crystal);
	check(armor->charge < chargeBefore, "the body click spends charge");
	checkEq(glowParent->length, 2,
	        "the body click adds one Enchanting glow to the sprite's parent");
	if (glowParent->length == 2) {
		const spd::Ref<effects::Enchanting> glow =
			std::static_pointer_cast<effects::Enchanting>(glowParent->get(1));
		check(glow != nullptr, "the added effect is an Enchanting");
		if (glow != nullptr && equippedFrame != nullptr) {
			checkNear(glow->frame().left, equippedFrame->left,
			          "the glow slices the copied weapon image (column)");
			checkNear(glow->frame().top, equippedFrame->top,
			          "the glow slices the copied weapon image (row)");
		}
	}
}

}  // namespace

int main() {
	hal_stub_reset_display();
	hal_stub_reset_input();
	if (hal_display_init(480, 320) != HAL_OK) {
		std::fprintf(stderr, "FAIL: display init\n");
		return 1;
	}

	testStaffParticles();
	testDisguisedAvatar();

	{
		noosa::Game game(sceneFactory, 480, 320);
		game.create();
		game.render();
		testTrinityBody();
		game.destroy();
	}

	if (g_failures != 0) {
		std::fprintf(stderr, "wave51_staff_avatar: %d of %d checks FAILED\n",
		             g_failures, g_checks);
		return 1;
	}
	std::printf("wave51_staff_avatar: all %d checks passed\n", g_checks);
	return 0;
}
