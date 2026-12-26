// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel (SPN v4.0.3).
// See HallsBossLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsBossLevel.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Bones.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/AscensionChallenge.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogDzewa.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Amulet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsLevel.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/Tilemap.h"
#include "game/com/watabou/noosa/audio/Music.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

using spd::game::com::watabou::noosa::Music;
using spd::game::com::watabou::noosa::Tilemap;
using spd::game::com::watabou::utils::BoolArray;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

// Java (:71-77): the arena dimensions and the central room rectangle.
constexpr int32_t WIDTH = 32;
constexpr int32_t HEIGHT = 32;

constexpr int32_t ROOM_LEFT = WIDTH / 2 - 4;
constexpr int32_t ROOM_RIGHT = WIDTH / 2 + 4;
constexpr int32_t ROOM_TOP = 8;
constexpr int32_t ROOM_BOTTOM = ROOM_TOP + 8;

// Dotted names used where the concrete class is not available.
const char* const kYogDzewa =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.YogDzewa";
const char* const kAmulet =
	"com.shatteredpixel.shatteredpixeldungeon.items.Amulet";
const char* const kAscensionChallenge =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs."
	"AscensionChallenge";

// Static-archive linkage: AscensionChallenge is reached only through
// Buff::affect's template and its dotted name, so an explicit thunk keeps its
// TU (and SPD_REGISTER_CLASS initialiser) linked in.
spd::Ref<actors::buffs::AscensionChallenge> (*volatile const
	kLinkAscensionChallenge)() = []() {
	return spd::makeRef<actors::buffs::AscensionChallenge>();
};

// The nested CustomTilemap classes' JVM binary names (used for the -fno-rtti
// `instanceof` tests in unseal() and as the registry identities).
const char* const kCenterPieceVisuals =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$"
	"CenterPieceVisuals";
const char* const kCenterPieceWalls =
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$"
	"CenterPieceWalls";

// Messages.get(HallsLevel.class, key): the class chain Java walks on a miss
// (HallsLevel -> RegularLevel -> Level -> Object), as MessageClass links.
const messages::MessageClass* hallsLevelMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.Level", &kObjectClass};
	static const messages::MessageClass kRegularLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.RegularLevel",
		&kLevelClass};
	static const messages::MessageClass kHallsLevelClass{
		"com.shatteredpixel.shatteredpixeldungeon.levels.HallsLevel",
		&kRegularLevelClass};
	return &kHallsLevelClass;
}

// Bounds-checked boolean[] read: Java would throw AIOOBE, C++ indexing would
// be UB.
bool boolAt(const BoolArray& a, int32_t cell, const char* where) {
	if (cell < 0 || static_cast<size_t>(cell) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: boolean index %d, length %d", where, cell,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(cell)] != 0;
}

// Java indexes int[] unchecked and throws ArrayIndexOutOfBoundsException;
// std::vector would be undefined behaviour.
int32_t javaGet(const std::vector<int32_t>& a, int32_t i, const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	return a[static_cast<size_t>(i)];
}

void javaSet(std::vector<int32_t>& a, int32_t i, int32_t value,
             const char* where) {
	if (i < 0 || static_cast<size_t>(i) >= a.size()) {
		spd::throwJavaException("ArrayIndexOutOfBoundsException",
		                        "%s: index %d, length %d", where, i,
		                        static_cast<int>(a.size()));
	}
	a[static_cast<size_t>(i)] = value;
}

// Dungeon.level for Java's direct dereference.
Level& levelOrThrow(const char* method) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", method);
	}
	return *Dungeon::level;
}

// Java's anonymous WndOptions in activateTransition (:343-356): "Continue!"
// starts the ascension challenge and re-runs the base transition; "Stop for
// Now" just closes.
class AscentOptions : public windows::WndOptions {
public:
	AscentOptions(spd::Ref<watabou::noosa::Image> icon,
	              const std::string& title, const std::string& message,
	              const std::vector<std::string>& options,
	              HallsBossLevel& owner,
	              spd::Ref<actors::hero::Hero> hero,
	              spd::Ref<features::LevelTransition> transition)
	    : WndOptions(std::move(icon), title, message, options),
	      owner_(owner),
	      hero_(std::move(hero)),
	      transition_(std::move(transition)) {}

protected:
	void onSelect(int index) override {
		if (index == 0) {
			// Java: Buff.affect(hero, AscensionChallenge.class);
			//       Statistics.highestAscent = 25;
			//       HallsBossLevel.super.activateTransition(hero, transition);
			(void)kLinkAscensionChallenge;
			actors::buffs::Buff::affect<actors::buffs::AscensionChallenge>(
				hero_, kAscensionChallenge);
			Statistics::highestAscent = 25;
			owner_.Level::activateTransition(hero_, transition_);
		}
	}

private:
	HallsBossLevel& owner_;
	spd::Ref<actors::hero::Hero> hero_;
	spd::Ref<features::LevelTransition> transition_;
};

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel",
	HallsBossLevel);

// Java: unseal()'s anonymous Callback (:311-321) -- once the 5s fade-out
// completes, start the finale theme.
class PlayFinaleCallback
    : public spd::game::com::watabou::utils::Callback {
public:
	void call() override {
		Music::instance().play(Assets::Music::THEME_FINALE, true);
	}
};

}  // namespace

// Java: the instance initializer (:64-69)
HallsBossLevel::HallsBossLevel() {
	color1 = 0x801500;
	color2 = 0xa68521;

	// Java: viewDistance = Math.min(4, viewDistance);
	viewDistance = spd::Math::min(static_cast<int32_t>(4), viewDistance);
}

const char* HallsBossLevel::javaClassName() const {
	return "com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel";
}

// Java: @Override public void playLevelMusic() (:80-93)
void HallsBossLevel::playLevelMusic() {
	if (locked && ui::BossHealthBar::isAssigned()) {
		if (ui::BossHealthBar::isBleeding()) {
			Music::instance().play(Assets::Music::HALLS_BOSS_FINALE, true);
		} else {
			Music::instance().play(Assets::Music::HALLS_BOSS, true);
		}
		// if exit isn't unlocked
	} else if (map[static_cast<std::size_t>(exit())] != Terrain::EXIT ||
	           Statistics::amuletObtained) {
		Music::instance().end();
	} else {
		Music::instance().playTracks(
			HallsLevel::HALLS_TRACK_LIST.data(),
			HallsLevel::HALLS_TRACK_CHANCES.data(),
			static_cast<int>(HallsLevel::HALLS_TRACK_LIST.size()), false);
	}
}

// Java: @Override public String tilesTex() (:96-98)
const char* HallsBossLevel::tilesTex() const {
	return Assets::Environment::TILES_HALLS;
}

// Java: @Override public String waterTex() (:101-103)
const char* HallsBossLevel::waterTex() const {
	return Assets::Environment::WATER_HALLS;
}

// Java: @Override protected boolean build() (:106-197)
bool HallsBossLevel::build() {
	setSize(WIDTH, HEIGHT);

	for (int32_t i = 0; i < 5; i++) {
		int32_t top;
		int32_t bottom;

		if (i == 0 || i == 4) {
			top = Random::IntRange(ROOM_TOP - 1, ROOM_TOP + 3);
			bottom = Random::IntRange(ROOM_BOTTOM + 2, ROOM_BOTTOM + 6);
		} else if (i == 1 || i == 3) {
			top = Random::IntRange(ROOM_TOP - 5, ROOM_TOP - 1);
			bottom = Random::IntRange(ROOM_BOTTOM + 6, ROOM_BOTTOM + 10);
		} else {
			top = Random::IntRange(ROOM_TOP - 6, ROOM_TOP - 3);
			bottom = Random::IntRange(ROOM_BOTTOM + 8, ROOM_BOTTOM + 12);
		}

		painters::Painter::fill(*this, 4 + i * 5, top, 5, bottom - top + 1,
		                        Terrain::EMPTY);

		if (i == 2) {
			const int32_t entranceCell = (6 + i * 5) + (bottom - 1) * width();
			transitions.add(spd::makeRef<features::LevelTransition>(
				*this, entranceCell,
				features::LevelTransition::Type::REGULAR_ENTRANCE));
		}
	}

	const int32_t exitCell = width() / 2 + ((ROOM_TOP + 1) * width());
	const int32_t bossPos = exitCell + width() * 3;

	BoolArray patch = Patch::generate(width(), height(), 0.20f, 0, true);
	for (int32_t i = 0; i < length(); i++) {
		if (map[static_cast<size_t>(i)] == Terrain::EMPTY &&
		    patch[static_cast<size_t>(i)] != 0) {
			map[static_cast<size_t>(i)] =
				distance(i, bossPos) + Random::Int(5) >= 10
					? Terrain::REGION_DECO
					: Terrain::STATUE;
		}
	}

	map[static_cast<size_t>(entrance())] = Terrain::ENTRANCE;

	painters::Painter::fill(*this, ROOM_LEFT - 1, ROOM_TOP - 1, 11, 11,
	                        Terrain::EMPTY);

	patch = Patch::generate(width(), height(), 0.30f, 3, true);
	for (int32_t i = 0; i < length(); i++) {
		const int32_t tile = map[static_cast<size_t>(i)];
		if ((tile == Terrain::EMPTY || tile == Terrain::STATUE ||
		     tile == Terrain::REGION_DECO) &&
		    patch[static_cast<size_t>(i)] != 0) {
			map[static_cast<size_t>(i)] = Terrain::WATER;
		}
	}

	for (int32_t i = 0; i < length(); i++) {
		if (map[static_cast<size_t>(i)] == Terrain::EMPTY &&
		    Random::Int(4) == 0) {
			map[static_cast<size_t>(i)] = Terrain::EMPTY_DECO;
		}
	}

	painters::Painter::fill(*this, ROOM_LEFT, ROOM_TOP, 9, 9,
	                        Terrain::EMPTY_SP);

	painters::Painter::fill(*this, ROOM_LEFT, ROOM_TOP, 9, 2,
	                        Terrain::WALL_DECO);
	painters::Painter::fill(*this, ROOM_LEFT, ROOM_BOTTOM - 1, 2, 2,
	                        Terrain::WALL_DECO);
	painters::Painter::fill(*this, ROOM_RIGHT - 1, ROOM_BOTTOM - 1, 2, 2,
	                        Terrain::WALL_DECO);

	painters::Painter::fill(*this, ROOM_LEFT + 3, ROOM_TOP + 2, 3, 4,
	                        Terrain::EMPTY);

	const spd::Ref<features::LevelTransition> exitTransition =
		spd::makeRef<features::LevelTransition>(
			*this, exitCell,
			features::LevelTransition::Type::REGULAR_EXIT);
	exitTransition->top--;
	exitTransition->left--;
	exitTransition->right++;
	transitions.add(exitTransition);

	// Java (:176-182): the central-room custom tilemaps of the arena.
	spd::Ref<tiles::CustomTilemap> vis =
		spd::makeRef<CenterPieceVisuals>();
	vis->pos(ROOM_LEFT, ROOM_TOP + 1);
	customTiles.add(vis);

	vis = spd::makeRef<CenterPieceWalls>();
	vis->pos(ROOM_LEFT, ROOM_TOP);
	customWalls.add(vis);

	for (int32_t i = 0; i < length(); i++) {
		if (map[static_cast<size_t>(i)] == Terrain::REGION_DECO &&
		    Random::Int(2) == 0) {
			map[static_cast<size_t>(i)] = Terrain::REGION_DECO_ALT;
		}
	}

	// basic version of building flag maps for the pathfinder test
	for (int32_t i = 0; i < length(); i++) {
		passable[static_cast<size_t>(i)] =
			(Terrain::flags[static_cast<size_t>(map[static_cast<size_t>(i)])] &
			 Terrain::PASSABLE) != 0;
	}

	// ensures a path to the exit exists
	return PathFinder::getStep(entrance(), exit(), passable) != -1;
}

// Java: @Override protected void createMobs() (:200-201) -- empty.
void HallsBossLevel::createMobs() {}

// Java: public Actor addRespawner() (:203-205) -- null.
spd::Ref<actors::Actor> HallsBossLevel::addRespawner() { return nullptr; }

// Java: @Override protected void createItems() (:208-221)
void HallsBossLevel::createItems() {
	// Java (:208-221): one Long from the main generator, pushed as the
	// generator the Bones work runs on. Replaying the push/pop keeps the main
	// generator's state identical.
	Random::pushGenerator(Random::Long());
	{
		const std::optional<spd::ArrayList<spd::Ref<items::Item>>> bonesItems =
			Bones::get();
		if (bonesItems.has_value()) {
			int pos;
			do {
				pos = randomRespawnCell(nullptr);
			} while (pos == entrance());
			for (const spd::Ref<items::Item>& i : bonesItems->vec()) {
				drop(i, pos)->setHauntedIfCursed().type =
					items::Heap::Type::REMAINS;
			}
		}
	}
	Random::popGenerator();
}

// Java: @Override public int randomRespawnCell( Char ch ) (:224-240)
int HallsBossLevel::randomRespawnCell(actors::Char* ch) {
	std::vector<int32_t> candidates;
	for (const int32_t i : PathFinder::NEIGHBOURS8) {
		const int32_t cell = entrance() + i;
		if (boolAt(passable, cell, "HallsBossLevel::randomRespawnCell") &&
		    actors::Actor::findChar(cell) == nullptr &&
		    (!actors::Char::hasProp(ch, actors::Char::Property::LARGE) ||
		     boolAt(openSpace, cell,
		            "HallsBossLevel::randomRespawnCell(openSpace)"))) {
			candidates.push_back(cell);
		}
	}

	if (candidates.empty()) {
		return -1;
	}
	return *Random::element(candidates);
}

// Java: @Override public void occupyCell( Char ch ) (:243-250)
void HallsBossLevel::occupyCell(actors::Char& ch) {
	if (map[static_cast<size_t>(entrance())] == Terrain::ENTRANCE &&
	    map[static_cast<size_t>(exit())] != Terrain::EXIT &&
	    Dungeon::hero.get() == &ch && Dungeon::level &&
	    Dungeon::level->distance(ch.pos, entrance()) >= 2) {
		seal();
	}

	Level::occupyCell(ch);
}

// Java: @Override public void seal() (:253-284)
void HallsBossLevel::seal() {
	// Java: super.seal() -- the base body (locked + LockedFloor on the hero).
	Level::seal();

	Statistics::qualifiedForBossChallengeBadge = true;
	const int32_t entranceCell = entrance();
	set(entranceCell, Terrain::EMPTY_SP);
	scenes::GameScene::updateMap(entranceCell);
	// unported: CellEmitter.get(entrance).start(FlameParticle.FACTORY, ...).

	Dungeon::observe();

	spd::Ref<actors::mobs::YogDzewa> boss =
		spd::makeRef<actors::mobs::YogDzewa>();
	boss->pos = exit() + width() * 3;

	// push any char that is already here away
	actors::Char* const occupant = actors::Actor::findChar(boss->pos);
	if (occupant != nullptr) {
		std::vector<int32_t> candidates;
		for (const int32_t i : PathFinder::NEIGHBOURS8) {
			if (actors::Actor::findChar(boss->pos + i) == nullptr) {
				candidates.push_back(boss->pos + i);
			}
		}
		if (!candidates.empty()) {
			occupant->pos = *Random::element(candidates);
		} else {
			occupant->pos = boss->pos + 2 * width();
		}
		// Actor.add(new Pushing(ch, boss.pos, ch.pos)) is not scheduled:
		// Pushing is ported but purely visual (it slides the sprite), and the
		// headless port has no sprite. The position change itself is
		// reproduced above.
	}

	// Java: GameScene.add(boss), whose first two lines are
	//   Dungeon.level.mobs.add( mob );
	//   Actor.add( (Actor)mob );
	// (the third adds the sprite, unported). Reproduce both bookkeeping steps.
	if (!Dungeon::level) {
		spd::throwJavaException(
			"NullPointerException",
			"HallsBossLevel::seal(): Dungeon.level is null (Java's "
			"GameScene.add dereferenced it)");
	}
	if (scenes::GameScene::scene != nullptr) {
		scenes::GameScene::add(boss);
	} else {
		Dungeon::level->mobs.add(boss);
		actors::Actor::add(boss);
	}
}

// Java: @Override public void unseal() (:287-322)
void HallsBossLevel::unseal() {
	// Java: super.unseal() -- the base body.
	Level::unseal();

	set(entrance(), Terrain::ENTRANCE);
	scenes::GameScene::updateMap(entrance());

	set(exit(), Terrain::EXIT);
	scenes::GameScene::updateMap(exit());

	// unported: the three CellEmitter ShadowParticle bursts -- VFX only.

	// Java (:298-307): refresh the central piece overlays now that the exit
	// is a real EXIT tile. Each class has no subclasses, so the exact dotted
	// name is the -fno-rtti equivalent of `instanceof`.
	for (const spd::Ref<tiles::CustomTilemap>& t : customTiles.vec()) {
		if (t != nullptr &&
		    std::strcmp(t->javaClassName(), kCenterPieceVisuals) == 0) {
			static_cast<CenterPieceVisuals*>(t.get())->updateState();
		}
	}
	for (const spd::Ref<tiles::CustomTilemap>& t : customWalls.vec()) {
		if (t != nullptr &&
		    std::strcmp(t->javaClassName(), kCenterPieceWalls) == 0) {
			static_cast<CenterPieceWalls*>(t.get())->updateState();
		}
	}

	Dungeon::observe();

	// Java: Game.runOnRenderThread(... Music fadeOut(5f, -> THEME_FINALE) ...).
	// The fade is armed inline instead of on a render thread.
	Music::instance().fadeOut(5.0f, spd::makeRef<PlayFinaleCallback>());
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:325-332)
void HallsBossLevel::restoreFromBundle(spd::Bundle& bundle) {
	Level::restoreFromBundle(bundle);
	for (const spd::Ref<actors::mobs::Mob>& m : mobs.vec()) {
		if (m != nullptr &&
		    std::strcmp(m->javaClassName(), kYogDzewa) == 0) {
			// YogDzewa has no subclasses, so the exact dotted name is the
			// -fno-rtti equivalent of `m instanceof YogDzewa` (RotHeart
			// precedent).
			static_cast<actors::mobs::YogDzewa*>(m.get())
				->updateVisibility(*this);
		}
	}
}

// Java: @Override public boolean activateTransition(Hero hero,
// LevelTransition transition) (:335-364)
bool HallsBossLevel::activateTransition(
	spd::Ref<actors::hero::Hero> hero,
	spd::Ref<features::LevelTransition> transition) {
	if (transition == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"HallsBossLevel::activateTransition(): transition is null");
	}

	if (transition->type ==
	    features::LevelTransition::Type::REGULAR_ENTRANCE) {
		if (hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"HallsBossLevel::activateTransition(): hero is null");
		}
		// Java: hero.belongings.getItem(Amulet.class) != null.
		const bool hasAmulet = hero->belongings.getItem(kAmulet) != nullptr;
		// Java: hero.buff(AscensionChallenge.class) == null.
		const bool hasAscension =
			hero->buff(kAscensionChallenge) != nullptr;
		if (hasAmulet && !hasAscension) {
			// Java: Game.runOnRenderThread(() -> GameScene.show(
			//           new WndOptions( new ItemSprite(ItemSpriteSheet.AMULET),
			//               Messages.get(Amulet.class, "ascent_title"),
			//               Messages.get(Amulet.class, "ascent_desc"),
			//               Messages.get(Amulet.class, "ascent_yes"),
			//               Messages.get(Amulet.class, "ascent_no") ){ ... }));
			//       return false; (:340-359)
			// The render thread runs inline in the port.
			const messages::MessageClass* const amuletMessages =
				items::Amulet::staticMessageClass();
			scenes::GameScene::show(spd::makeRef<AscentOptions>(
				spd::makeRef<sprites::ItemSprite>(
					sprites::ItemSpriteSheet::AMULET),
				messages::Messages::get(amuletMessages, "ascent_title").str(),
				messages::Messages::get(amuletMessages, "ascent_desc").str(),
				std::vector<std::string>{
					messages::Messages::get(amuletMessages, "ascent_yes").str(),
					messages::Messages::get(amuletMessages, "ascent_no").str()},
				*this, hero, transition));
			return false;
		}
	}

	return Level::activateTransition(hero, transition);
}

// Java: @Override public String tileName(int tile) (:367-384)
spd::String HallsBossLevel::tileName(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_name");
	case Terrain::GRASS:
		return messages::Messages::get(hallsLevelMessageClass(), "grass_name");
	case Terrain::HIGH_GRASS:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "high_grass_name");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_name");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_name");
	default:
		return Level::tileName(tile);
	}
}

// Java: @Override public String tileDesc(int tile) (:387-402)
spd::String HallsBossLevel::tileDesc(int tile) {
	switch (tile) {
	case Terrain::WATER:
		return messages::Messages::get(hallsLevelMessageClass(), "water_desc");
	case Terrain::STATUE:
	case Terrain::STATUE_SP:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "statue_desc");
	case Terrain::BOOKSHELF:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "bookshelf_desc");
	case Terrain::REGION_DECO:
	case Terrain::REGION_DECO_ALT:
		return messages::Messages::get(hallsLevelMessageClass(),
		                               "region_deco_desc");
	default:
		return Level::tileDesc(tile);
	}
}

// ---------------------------------------------------------------------------
// CenterPieceVisuals (:411-448)
// ---------------------------------------------------------------------------

// Java's instance initializer (:413-418):
//   texture = Assets.Environment.HALLS_SP; tileW = 9; tileH = 8;
HallsBossLevel::CenterPieceVisuals::CenterPieceVisuals() {
	textureAsset = Assets::Environment::HALLS_SP;
	// Java: texture = Assets.Environment.HALLS_SP.
	texture = watabou::noosa::Texture::get(Assets::Environment::HALLS_SP);
	tileW = 9;
	tileH = 8;
}

// Java: private static final int[] map (:420-429), 9 columns by 8 rows.
const std::vector<int32_t> HallsBossLevel::CenterPieceVisuals::map = {
	8,  9,  10, 11, 11, 11, 12, 13, 14,
	16, 17, 18, 27, 19, 27, 20, 21, 22,
	24, 25, 26, 19, 19, 19, 28, 29, 30,
	24, 25, 26, 19, 19, 19, 28, 29, 30,
	24, 25, 26, 19, 19, 19, 28, 29, 30,
	24, 25, 34, 35, 35, 35, 34, 29, 30,
	40, 41, 36, 36, 36, 36, 36, 40, 41,
	48, 49, 36, 36, 36, 36, 36, 48, 49};

const char* HallsBossLevel::CenterPieceVisuals::javaClassName() const {
	return kCenterPieceVisuals;
}

// Java: @Override public Tilemap create() (:431-436)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
HallsBossLevel::CenterPieceVisuals::create() {
	// Java: Tilemap v = super.create();
	// TODO(Assets): the base create() asserts on the missing texture; the
	// call is kept so the refusal names the real site.
	spd::Ref<Tilemap> v = CustomTilemap::create();
	updateState();
	return v;
}

// Java: private void updateState() (:438-447)
void HallsBossLevel::CenterPieceVisuals::updateState() {
	if (vis != nullptr) {
		std::vector<int32_t> data = map;
		Level& level =
			levelOrThrow("HallsBossLevel$CenterPieceVisuals::updateState");
		if (javaGet(level.map, level.exit(),
		            "CenterPieceVisuals::updateState(map)") == Terrain::EXIT) {
			javaSet(data, 4, 19, "CenterPieceVisuals::updateState(data)");
			javaSet(data, 12, 31, "CenterPieceVisuals::updateState(data)");
			javaSet(data, 14, 31, "CenterPieceVisuals::updateState(data)");
		}
		vis->map(data, tileW);
	}
}

// ---------------------------------------------------------------------------
// CenterPieceWalls (:450-490)
// ---------------------------------------------------------------------------

// Java's instance initializer (:452-457):
//   texture = Assets.Environment.HALLS_SP; tileW = 9; tileH = 9;
HallsBossLevel::CenterPieceWalls::CenterPieceWalls() {
	textureAsset = Assets::Environment::HALLS_SP;
	tileW = 9;
	tileH = 9;
}

// Java: private static final int[] map (:459-468). The literal holds 8 rows
// even though tileH is 9; that is Java's exact data and is kept verbatim.
const std::vector<int32_t> HallsBossLevel::CenterPieceWalls::map = {
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1,
	32, 33, -1, -1, -1, -1, -1, 32, 33,
	40, 41, -1, -1, -1, -1, -1, 40, 41};

const char* HallsBossLevel::CenterPieceWalls::javaClassName() const {
	return kCenterPieceWalls;
}

// Java: @Override public Tilemap create() (:470-475)
spd::Ref<spd::game::com::watabou::noosa::Tilemap>
HallsBossLevel::CenterPieceWalls::create() {
	spd::Ref<Tilemap> v = CustomTilemap::create();
	updateState();
	return v;
}

// Java: private void updateState() (:477-488)
void HallsBossLevel::CenterPieceWalls::updateState() {
	if (vis != nullptr) {
		std::vector<int32_t> data = map;
		Level& level =
			levelOrThrow("HallsBossLevel$CenterPieceWalls::updateState");
		if (javaGet(level.map, level.exit(),
		            "CenterPieceWalls::updateState(map)") == Terrain::EXIT) {
			javaSet(data, 3, 1, "CenterPieceWalls::updateState(data)");
			javaSet(data, 4, 0, "CenterPieceWalls::updateState(data)");
			javaSet(data, 5, 2, "CenterPieceWalls::updateState(data)");
			javaSet(data, 13, 23, "CenterPieceWalls::updateState(data)");
		}
		vis->map(data, tileW);
	}
}

// The generated registry drops its unportedClass() stubs for these names once
// these registrations exist (tools/gen_class_registry.py).
namespace {

const bool kRegisteredCenterPieceVisuals = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$"
	"CenterPieceVisuals",
	HallsBossLevel::CenterPieceVisuals);

const bool kRegisteredCenterPieceWalls = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel$"
	"CenterPieceWalls",
	HallsBossLevel::CenterPieceWalls);

}  // namespace

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
