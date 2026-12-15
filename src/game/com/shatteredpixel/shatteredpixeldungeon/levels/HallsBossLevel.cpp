// SPD-MCU -- port of
// com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel (SPN v4.0.3).
// See HallsBossLevel.h for what is ported and what is guarded.
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/HallsBossLevel.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/YogDzewa.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Patch.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/features/LevelTransition.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/painters/Painter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace levels {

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

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through a constant): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.levels.HallsBossLevel",
	HallsBossLevel);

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
	// unported: Music, Assets (HALLS_BOSS/HALLS_BOSS_FINALE/THEME_FINALE,
	// HallsLevel's track tables), BossHealthBar.isAssigned()/isBleeding() and
	// Statistics.amuletObtained. There is no audio layer in the port;
	// Level::playLevelMusic() is a no-op too.
}

// Java: @Override public String tilesTex() (:96-98)
const char* HallsBossLevel::tilesTex() const {
	// unported: Assets.Environment.TILES_HALLS. nullptr is the base class's
	// safe value (Level::tilesTex()).
	return nullptr;
}

// Java: @Override public String waterTex() (:101-103)
const char* HallsBossLevel::waterTex() const {
	// unported: Assets.Environment.WATER_HALLS.
	return nullptr;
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

	// unported: customTiles.add(new CenterPieceVisuals()) and
	// customWalls.add(new CenterPieceWalls()) -- CustomTilemap and the noosa
	// tilemap layer are not ported (the nested classes stay unported).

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
	// Java draws one Long from the main generator and pushes it as the
	// generator the Bones work runs on. Replaying the push/pop keeps the main
	// generator's state identical even though the payload is unported.
	Random::pushGenerator(Random::Long());
	// unported: Bones.get() -- the remains of a previous run are not ported,
	// so there is nothing to drop. Java only does work when it is non-null.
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
	// Level::seal() is the faithful super call; while `locked` is false it
	// refuses loudly because it was written before Buff::affect landed.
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
		// unported: Actor.add(new Pushing(ch, boss.pos, ch.pos)) -- Pushing is
		// the visual-only actor and has no sprite in the headless port. The
		// position change itself is reproduced above.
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
	Dungeon::level->mobs.add(boss);
	actors::Actor::add(boss);
}

// Java: @Override public void unseal() (:287-322)
void HallsBossLevel::unseal() {
	Level::unseal();

	set(entrance(), Terrain::ENTRANCE);
	scenes::GameScene::updateMap(entrance());

	set(exit(), Terrain::EXIT);
	scenes::GameScene::updateMap(exit());

	// unported: the three CellEmitter ShadowParticle bursts, the
	// CenterPieceVisuals/CenterPieceWalls updateState() calls and the Music
	// fadeOut/play callback -- VFX, CustomTilemap and audio are not ported.

	Dungeon::observe();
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
		// Java: hero.belongings.getItem(Amulet.class) != null. Amulet is
		// ported in parallel; the dotted name is the stable identity.
		const bool hasAmulet = hero->belongings.getItem(kAmulet) != nullptr;
		// Java: hero.buff(AscensionChallenge.class) == null. The buff is
		// unported, so the query can only be null -- but ask by name so the
		// check stays correct when it lands.
		const bool hasAscension =
			hero->buff(kAscensionChallenge) != nullptr;
		if (hasAmulet && !hasAscension) {
			// unported: the GameScene WndOptions prompt (Amulet title/desc/
			// yes/no), whose onSelect does Buff.affect(hero,
			// AscensionChallenge), Statistics.highestAscent = 25 and then
			// super.activateTransition(). The window UI and the buff do not
			// exist in the port; refusing is the documented policy, never a
			// silent false.
			spd::throwJavaException(
				"UnsupportedOperationException",
				"HallsBossLevel::activateTransition(REGULAR_ENTRANCE with "
				"the Amulet) is not implemented yet: it needs the "
				"WndOptions ascent prompt, AscensionChallenge and "
				"InterlevelScene, which are not ported");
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

}  // namespace levels
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
