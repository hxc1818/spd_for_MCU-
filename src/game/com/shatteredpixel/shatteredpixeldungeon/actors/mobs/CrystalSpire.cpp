// SPD-MCU -- port of ...actors.mobs.CrystalSpire. See CrystalSpire.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalSpire.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Statistics.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Cripple.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Haste.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Invisibility.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Paralysis.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Belongings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalGuardian.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalWisp.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/npcs/Blacksmith.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Splash.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/quest/Pickaxe.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Bestiary.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Terrain.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/mechanics/Ballistica.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/PixelScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CrystalSpireSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/BossHealthBar.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/utils/Callback.h"
#include "game/com/watabou/utils/GameMath.h"
#include "game/com/watabou/utils/PathFinder.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::GameMath;
using spd::game::com::watabou::utils::PathFinder;
using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire";

const char* const kSpireSpike =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire$"
	"SpireSpike";
const char* const kPickaxe =
	"com.shatteredpixel.shatteredpixeldungeon.items.quest.Pickaxe";
const char* const kCrystalGuardian =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalGuardian";
const char* const kCrystalWisp =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalWisp";
const char* const kCripple =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Cripple";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kParalysis =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Paralysis";
const char* const kHaste =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Haste";

// Java's save keys (:493-497).
const char* const SPRITE = "sprite";
const char* const HITS = "hits";
const char* const ABILITY_COOLDOWN = "ability_cooldown";
const char* const TARGETED_CELLS = "targeted_cells";

// Messages class chain for Messages.get(Char.class, "kill", name())
// (CrystalSpire.java:164): Char -> Actor -> java.lang.Object.
const messages::MessageClass kMsgObjectClass{"java.lang.Object", nullptr};
const messages::MessageClass kMsgActorClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Actor", &kMsgObjectClass};
const messages::MessageClass kMsgCharClass{
	"com.shatteredpixel.shatteredpixeldungeon.actors.Char", &kMsgActorClass};

// The sprite variants the constructor can select (CrystalSpire.java:
// 475-485). Visual selectors only.
const char* const kSpriteBase =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalSpireSprite";
const char* const kSpriteBlue =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalSpireSprite$Blue";
const char* const kSpriteGreen =
	"com.shatteredpixel.shatteredpixeldungeon.sprites."
	"CrystalSpireSprite$Green";
const char* const kSpriteRed =
	"com.shatteredpixel.shatteredpixeldungeon.sprites.CrystalSpireSprite$Red";

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.CrystalSpire",
	CrystalSpire);

// Static-archive anchors: named only by dotted strings here.
spd::Ref<buffs::Blindness> (*volatile const kLinkBlindness)() = []() {
	return spd::makeRef<buffs::Blindness>();
};
spd::Ref<CrystalWisp> (*volatile const kLinkWisp)() = []() {
	return spd::makeRef<CrystalWisp>();
};

levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

hero::Hero& requireHero(const char* where) {
	if (!Dungeon::hero) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.hero is null", where);
	}
	return *Dungeon::hero;
}

// Java indexes PathFinder.distance unchecked; the port's vector throws, so
// reproduce Java's exception instead of reading out of bounds.
int32_t pathDistanceAt(int32_t pos, const char* where) {
	if (pos < 0 || static_cast<std::size_t>(pos) >=
	                   PathFinder::distance.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d, length %d",
			where, pos, static_cast<int>(PathFinder::distance.size()));
	}
	return PathFinder::distance[static_cast<std::size_t>(pos)];
}

bool flagAt(const spd::game::com::watabou::utils::BoolArray& a, int32_t cell,
            const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= a.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(a.size()));
	}
	return a[static_cast<std::size_t>(cell)] != 0;
}

int32_t terrainAt(const levels::Level& level, int32_t cell, const char* what) {
	if (cell < 0 || static_cast<std::size_t>(cell) >= level.map.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException", "%s: index %d outside %d", what,
			cell, static_cast<int>(level.map.size()));
	}
	return level.map[static_cast<std::size_t>(cell)];
}

bool contains(const std::vector<int32_t>& v, int32_t value) {
	return std::find(v.begin(), v.end(), value) != v.end();
}

bool isA(const Char* ch, const char* name) {
	return ch != nullptr && std::strcmp(ch->javaClassName(), name) == 0;
}

spd::Ref<Char> charRef(Char& ch, const char* where) {
	if (ch.weak_from_this().expired()) {
		spd::throwJavaException(
			"IllegalStateException",
			"%s: %s has no shared owner; construct it with spd::makeRef or "
			"the class registry",
			where, ch.javaClassName());
	}
	return ch.shared_from_this();
}

void putClassObject(spd::Bundle& bundle, const char* key, const char* name) {
	if (name == nullptr) return;
	bundle.putString(key, std::string("class ") + name);
}

const char* knownSpireSprite(const std::string& saved) {
	static const char* const kSprites[] = {kSpriteBase, kSpriteBlue,
	                                      kSpriteGreen, kSpriteRed};
	for (const char* const s : kSprites) {
		if (saved == s) return s;
	}
	return nullptr;
}

}  // namespace

// Java's instance initializer (:62-80), the constructor's variant switch
// (:473-486) and the trailing immunity block (:538-540).
CrystalSpire::CrystalSpire() {
	// this translates to roughly 33/27/23/20/18/16 pickaxe hits at +0/1/2/3/4/5
	HP = HT = 300;
	spriteClass = kSpriteBase;

	EXP = 20;

	// acts after other mobs, which makes baiting crystal guardians more
	// consistent
	actPriority_ = Actor::MOB_PRIO - 1;

	state = PASSIVE;

	alignment = Alignment::NEUTRAL;

	properties_.add(Char::Property::IMMOVABLE);
	properties_.add(Char::Property::BOSS);
	properties_.add(Char::Property::INORGANIC);
	properties_.add(Char::Property::STATIC);

	(void)kLinkBlindness;
	(void)kLinkWisp;
	immunities.add(spd::String(kBlindness));

	switch (Random::Int(3)) {
	case 0:
	default:
		spriteClass = kSpriteBlue;
		break;
	case 1:
		spriteClass = kSpriteGreen;
		break;
	case 2:
		spriteClass = kSpriteRed;
		break;
	}
}

const char* CrystalSpire::javaClassName() const {
	return kName;
}

// Java: @Override protected boolean act() (:88-212)
bool CrystalSpire::act() {
	levels::Level& level = levelOrThrow("CrystalSpire::act()");

	// char logic
	if (fieldOfView.empty() ||
	    fieldOfView.size() != static_cast<std::size_t>(level.length())) {
		fieldOfView.assign(static_cast<std::size_t>(level.length()), 0);
	}
	level.updateFieldOfView(*this, fieldOfView);

	throwItems();

	// Java: sprite.hideAlert(); sprite.hideLost();
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->hideAlert();
		static_cast<Char&>(*this).sprite->hideLost();
	}

	// mob logic
	Char* const hero = Dungeon::heroChar();
	enemy = hero;

	if (hero == nullptr) {
		// Java NPEs at enemy.isAlive on the next line.
		spd::throwJavaException(
			"NullPointerException",
			"CrystalSpire::act(): Dungeon.hero is null (Java NPEs at "
			"enemy.isAlive, CrystalSpire.java:104)");
	}
	// crystal can still track an invisible hero
	enemySeen = hero->isAlive() &&
	            flagAt(fieldOfView, hero->pos,
	                   "CrystalSpire::act(): fieldOfView");

	if (!targetedCells.empty()) {
		const std::vector<int32_t> cellsToAttack = targetedCells.front();
		targetedCells.erase(targetedCells.begin());

		for (const int32_t i : cellsToAttack) {
			Char* const ch = Actor::findChar(i);
			// don't spawn crystals on itself
			if (isA(ch, kName)) continue;

			levels::Level::set(i, levels::Terrain::MINE_CRYSTAL);
			scenes::GameScene::updateMap(i);
			// SEAM: Splash.at(i, 0xFFFFFF, 5); -- VFX.
		}

		for (const int32_t i : cellsToAttack) {
			Char* const ch = Actor::findChar(i);

			if (ch != nullptr && !isA(ch, kCrystalWisp) && !isA(ch, kName)) {
				int32_t dmg = Random::NormalIntRange(6, 15);

				// guardians are hit harder by the attack
				if (isA(ch, kCrystalGuardian)) {
					dmg += 12;  // 18-27 damage
					buffs::Buff::prolong<buffs::Cripple>(
						charRef(*ch, "CrystalSpire::act()"), kCripple, 30.0f);
				} else if (ch == hero) {
					if (Statistics::questScores.size() < 3) {
						spd::throwJavaException(
							"ArrayIndexOutOfBoundsException",
							"CrystalSpire::act(): questScores length %d",
							static_cast<int>(
								Statistics::questScores.size()));
					}
					Statistics::questScores[2] -= 100;
				}
				ch->damage(dmg, Char::DamageSource(kSpireSpike));

				int32_t movePos = i;
				// crystal guardians get knocked away from the hero, others
				// get knocked away from the spire
				if (isA(ch, kCrystalGuardian)) {
					for (const int32_t j : PathFinder::NEIGHBOURS8) {
						const int32_t cell = i + j;
						if (!flagAt(level.solid, cell,
						            "CrystalSpire::act(): solid") &&
						    Actor::findChar(cell) == nullptr &&
						    level.trueDistance(cell, hero->pos) >
						        level.trueDistance(movePos, hero->pos)) {
							movePos = cell;
						}
					}
				} else if (!Char::hasProp(ch, Char::Property::IMMOVABLE)) {
					for (const int32_t j : PathFinder::NEIGHBOURS8) {
						const int32_t cell = i + j;
						if (!flagAt(level.solid, cell,
						            "CrystalSpire::act(): solid") &&
						    Actor::findChar(cell) == nullptr &&
						    level.trueDistance(cell, pos) >
						        level.trueDistance(movePos, pos)) {
							movePos = cell;
						}
					}
				}

				if (ch->isAlive()) {
					if (movePos != i) {
						// SEAM: Actor.add(new Pushing(ch, i, movePos)); --
						// the move is applied here directly.
						ch->pos = movePos;
						level.occupyCell(*ch);
					}
				} else if (ch == hero) {
					// Java: GLog.n(Messages.capitalize(
					//           Messages.get(Char.class, "kill", name())));
					//       Dungeon.fail(this); (:164-165)
					utils::GLog::n(messages::Messages::capitalize(
						messages::Messages::get(&kMsgCharClass, "kill",
						                        name())));
					Dungeon::fail(spd::findClass(kName));
				}
			}
		}

		scenes::PixelScene::shake(1, 0.7f);
		// SEAM: Sample SHATTER -- SFX.

		if (!targetedCells.empty()) {
			for (const int32_t i : targetedCells.front()) {
				scenes::GameScene::targetedCell(i, Actor::TICK);
			}
		}
	}

	if (hits < 3 || !enemySeen) {
		spend(Actor::TICK);
		return true;
	}

	if (abilityCooldown <= 0.0f) {
		if (Random::Int(2) == 0) {
			diamondAOEAttack();
		} else {
			lineAttack();
		}

		const float delay = GameMath::gate(
			Actor::TICK,
			static_cast<float>(static_cast<int32_t>(
				std::ceil(static_cast<double>(hero->cooldown())))),
			3.0f * Actor::TICK);

		if (targetedCells.empty()) {
			// diamondAOEAttack/lineAttack always add one entry.
			spd::throwJavaException(
				"IndexOutOfBoundsException",
				"CrystalSpire::act(): targetedCells is empty "
				"(CrystalSpire.java:196)");
		}
		for (const int32_t i : targetedCells.front()) {
			scenes::GameScene::targetedCell(i, delay);
		}

		abilityCooldown += static_cast<float>(ABILITY_CD);

		spend(delay);
		if (!Dungeon::hero) {
			spd::throwJavaException(
				"NullPointerException",
				"CrystalSpire::act(): Dungeon.hero is null "
				"(CrystalSpire.java:203)");
		}
		Dungeon::hero->interrupt();
	} else {
		abilityCooldown -= 1.0f;
		spend(Actor::TICK);
	}

	return true;
}

// Java: private void diamondAOEAttack() (:216-232)
void CrystalSpire::diamondAOEAttack() {
	targetedCells.clear();

	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalSpire::diamondAOEAttack(): Dungeon.hero is null "
			"(CrystalSpire.java:220)");
	}

	std::vector<int32_t> aoeCells;
	aoeCells.push_back(hero->pos);
	const std::vector<int32_t> first = spreadDiamondAOE(aoeCells);
	aoeCells.insert(aoeCells.end(), first.begin(), first.end());
	targetedCells.push_back(aoeCells);

	if (static_cast<float>(HP) < 2.0f * static_cast<float>(HT) / 3.0f) {
		const std::vector<int32_t> second = spreadDiamondAOE(aoeCells);
		aoeCells.insert(aoeCells.end(), second.begin(), second.end());
		targetedCells.push_back(aoeCells);
		if (static_cast<float>(HP) < static_cast<float>(HT) / 3.0f) {
			const std::vector<int32_t> third = spreadDiamondAOE(aoeCells);
			aoeCells.insert(aoeCells.end(), third.begin(), third.end());
			targetedCells.push_back(aoeCells);
		}
	}
}

// Java: private ArrayList<Integer> spreadDiamondAOE(
//         ArrayList<Integer> currentCells) (:234-245)
std::vector<int32_t> CrystalSpire::spreadDiamondAOE(
	const std::vector<int32_t>& currentCells) {
	levels::Level& level = levelOrThrow("CrystalSpire::spreadDiamondAOE()");
	std::vector<int32_t> spreadCells;
	for (const int32_t i : currentCells) {
		for (const int32_t j : PathFinder::NEIGHBOURS4) {
			const int32_t cell = i + j;
			const bool solid =
				flagAt(level.solid, cell,
			           "CrystalSpire::spreadDiamondAOE(): solid");
			const bool crystal =
				terrainAt(level, cell,
				          "CrystalSpire::spreadDiamondAOE()") ==
				levels::Terrain::MINE_CRYSTAL;
			if ((!solid || crystal) && !contains(spreadCells, cell) &&
			    !contains(currentCells, cell)) {
				spreadCells.push_back(cell);
			}
		}
	}
	return spreadCells;
}

// Java: private void lineAttack() (:247-269)
void CrystalSpire::lineAttack() {
	targetedCells.clear();

	Char* const hero = Dungeon::heroChar();
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"CrystalSpire::lineAttack(): Dungeon.hero is null "
			"(CrystalSpire.java:251)");
	}
	levels::Level& level = levelOrThrow("CrystalSpire::lineAttack()");

	std::vector<int32_t> lineCells;
	const mechanics::Ballistica aim(pos, hero->pos,
	                                mechanics::Ballistica::WONT_STOP);
	for (const int32_t i : aim.subPath(1, 7)) {
		if (!flagAt(level.solid, i, "CrystalSpire::lineAttack(): solid") ||
		    terrainAt(level, i, "CrystalSpire::lineAttack()") ==
			    levels::Terrain::MINE_CRYSTAL) {
			lineCells.push_back(i);
		} else {
			break;
		}
	}

	targetedCells.push_back(lineCells);
	if (static_cast<float>(HP) < 2.0f * static_cast<float>(HT) / 3.0f) {
		const std::vector<int32_t> second = spreadDiamondAOE(lineCells);
		lineCells.insert(lineCells.end(), second.begin(), second.end());
		targetedCells.push_back(lineCells);
		if (static_cast<float>(HP) < static_cast<float>(HT) / 3.0f) {
			const std::vector<int32_t> third = spreadDiamondAOE(lineCells);
			lineCells.insert(lineCells.end(), third.begin(), third.end());
			targetedCells.push_back(lineCells);
		}
	}
}

// Java: @Override public void beckon(int cell) (:284-287) -- do nothing.
// C++ SHADOW of the non-virtual Mob::beckon.
void CrystalSpire::beckon(int32_t cell) {
	(void)cell;
}

// Java: @Override public boolean reset() (:289-292) -- return true.
bool CrystalSpire::reset() {
	return true;
}

// Java: @Override public void damage(int dmg, Object src) (:294-300)
void CrystalSpire::damage(int32_t dmg, const Char::DamageSource& src) {
	if (!src.isInstanceOf(kPickaxe)) {
		dmg = 0;
	}
	Mob::damage(dmg, src);
}

// Java: @Override public boolean isInvulnerable(Class effect) (:302-305)
bool CrystalSpire::isInvulnerable(const char* effect) {
	if (Mob::isInvulnerable(effect)) return true;
	// Java: effect != Pickaxe.class -- a null Class is != Pickaxe.class too.
	return effect == nullptr || std::strcmp(effect, kPickaxe) != 0;
}

// Java: @Override public boolean add( Buff buff ) (:307-310) -- immune to all
// buffs and debuffs.
bool CrystalSpire::add(const spd::Ref<buffs::Buff>& buff) {
	(void)buff;
	return false;
}

// Java: @Override public boolean interact(Char c) (:314-471)
bool CrystalSpire::interact(Char* c) {
	if (c != Dungeon::heroChar()) {
		// Java: return true.
		return true;
	}

	hero::Hero& hero = requireHero("CrystalSpire::interact()");

	// Java: final Pickaxe p = Dungeon.hero.belongings.getItem(Pickaxe.class);
	//       if (p == null) return true;
	const spd::Ref<items::Item> pickaxeItem =
		hero.belongings.getItem(kPickaxe);
	if (pickaxeItem == nullptr) {
		return true;
	}
	const spd::Ref<items::quest::Pickaxe> p =
		std::static_pointer_cast<items::quest::Pickaxe>(pickaxeItem);

	// Java's anonymous Callback (:323-466): the pickaxe swing's completion.
	// A local class in a member function keeps the enclosing class's access.
	class PickaxeCallback : public watabou::utils::Callback {
	public:
		PickaxeCallback(CrystalSpire& spire, hero::Hero& hero,
		                const spd::Ref<items::quest::Pickaxe>& pickaxe)
			: spire_(spire), hero_(hero), p_(pickaxe) {}

		void call() override {
			// does its own special damage calculation that's only influenced
			// by pickaxe level and augment. The spire is pretended to be the
			// owner so hero str/equipment do not factor in.
			const int32_t dmg = p_->damageRoll(&spire_);

			spire_.damage(dmg, Char::DamageSource(p_->javaClassName()));
			spire_.abilityCooldown -= static_cast<float>(dmg) / 10.0f;

			if (static_cast<Char&>(spire_).sprite != nullptr) {
				if (hero_.sprite != nullptr) {
					static_cast<Char&>(spire_)
						.sprite->bloodBurstA(
							hero_.sprite->center(), dmg);
				}
				static_cast<Char&>(spire_).sprite->flash();
			}

			ui::BossHealthBar::bleed(spire_.HP <= spire_.HT / 3);

			if (spire_.isAlive()) {
				// Java: Sample.INSTANCE.play(Assets.Sounds.SHATTER, ...);
				// -- audio.
				if (static_cast<Char&>(spire_).sprite != nullptr) {
					static_cast<sprites::CrystalSpireSprite*>(
						static_cast<Char&>(spire_).sprite)
						->updateIdle();
				}
			} else {
				// Java: Sample SHATTER/ROCKS, Game.runOnRenderThread's
				// Music fadeOut/end -- audio and UI, skipped.
				scenes::PixelScene::shake(3.0f, 0.7f);
				npcs::Blacksmith::Quest::beatBoss();

				// SEAM: GameScene.bossSlain(); -- unported scene banner.

				const spd::Class* const spireClass = spd::findClass(kName);
				if (spireClass == nullptr) {
					spd::throwJavaException(
						"IllegalStateException",
						"CrystalSpire::interact(): CrystalSpire is not "
						"registered");
				}
				journal::Bestiary::setSeen(spireClass);
				journal::Bestiary::countEncounter(spireClass);

				levels::Level& level = levelOrThrow(
					"CrystalSpire::interact(attack callback)");
				if (spire_.fieldOfView.empty() ||
				    spire_.fieldOfView.size() !=
					    static_cast<std::size_t>(level.length())) {
					spire_.fieldOfView.assign(
						static_cast<std::size_t>(level.length()), 0);
					level.updateFieldOfView(spire_, spire_.fieldOfView);
				}

				for (int32_t i = 0; i < level.length(); i++) {
					if (flagAt(spire_.fieldOfView, i,
					           "CrystalSpire::interact(fieldOfView)") &&
					    terrainAt(level, i,
					              "CrystalSpire::interact(map)") ==
					        levels::Terrain::MINE_CRYSTAL) {
						levels::Level::set(i, levels::Terrain::EMPTY);
						scenes::GameScene::updateMap(i);
						effects::Splash::at(i, 0xFFFFFF, 5);
					}
				}

				journal::Bestiary::skipCountingEncounters = true;
				for (const spd::Ref<Actor>& actor : Actor::chars()) {
					Char* const ch = actor->asChar();
					if (ch == nullptr) continue;
					if (!flagAt(spire_.fieldOfView, ch->pos,
					            "CrystalSpire::interact(fieldOfView)")) {
						continue;
					}
					if (isA(ch, kCrystalGuardian)) {
						// Java: ch.damage(ch.HT, new SpireSpike());
						ch->damage(ch->HT,
						           Char::DamageSource(kSpireSpike));
					}
					if (isA(ch, kCrystalWisp)) {
						buffs::Buff::affect<buffs::Blindness>(
							charRef(*ch, "CrystalSpire::interact()"),
							kBlindness, 5.0f);
					}
				}
				journal::Bestiary::skipCountingEncounters = false;
			}

			spire_.hits++;

			if (spire_.hits == 1) {
				utils::GLog::w(messages::Messages::get(
					spire_.messageClass(), "warning"));
				scenes::PixelScene::shake(1.0f, 0.7f);
				// Java: Sample.INSTANCE.play(Assets.Sounds.MINE); -- audio.
			} else if (spire_.hits >= 3) {
				if (spire_.hits == 3) {
					// Java: Sample ROCKS -- audio.
					scenes::PixelScene::shake(3.0f, 0.7f);
					utils::GLog::n(messages::Messages::get(
						spire_.messageClass(), "alert"));
					if (!spire_.weak_from_this().expired()) {
						ui::BossHealthBar::assignBoss(
							std::static_pointer_cast<Mob>(
								spire_.shared_from_this()));
					}

					// delay first attack by 1 turn
					spire_.abilityCooldown = 1.0f;
				}

				bool affectingGuardians = false;
				for (const spd::Ref<Actor>& actor : Actor::chars()) {
					Char* const ch = actor->asChar();
					if (ch == nullptr) continue;
					if (isA(ch, kCrystalWisp)) {
						CrystalWisp& wisp =
							static_cast<CrystalWisp&>(*ch);
						if (wisp.state != wisp.HUNTING &&
						    wisp.target != spire_.pos) {
							wisp.beckon(spire_.pos);
						}
					} else if (isA(ch, kCrystalGuardian)) {
						CrystalGuardian& guardian =
							static_cast<CrystalGuardian&>(*ch);
						if (guardian.state != guardian.HUNTING &&
						    guardian.target != spire_.pos) {
							affectingGuardians = true;
						}
					}
				}

				// build a pathfind route to the guardians: cripple close
				// sleeping guardians to give more time, haste far awake
				// guardians to punish waking them.
				if (affectingGuardians) {
					levels::Level& level = levelOrThrow(
						"CrystalSpire::interact(guardians)");

					watabou::utils::BoolArray passable(
						static_cast<std::size_t>(level.length()), 0);
					for (int32_t i = 0; i < level.length(); i++) {
						if (terrainAt(
							    level, i,
							    "CrystalSpire::interact(passable)") ==
						    levels::Terrain::MINE_CRYSTAL) {
							passable[static_cast<std::size_t>(i)] =
								1;
						} else {
							// grab from tiles themselves, ignore blobs
							// that affect terrain
							const int32_t terr = terrainAt(
								level, i,
								"CrystalSpire::interact(passable)");
							if (terr < 0 || terr >= 256) {
								spd::throwJavaException(
									"ArrayIndexOutOfBoundsException",
									"CrystalSpire::interact(passable): "
									"terrain %d outside 256",
									terr);
							}
							passable[static_cast<std::size_t>(i)] =
								(levels::Terrain::flags[static_cast<
									 std::size_t>(terr)] &
								 levels::Terrain::PASSABLE) != 0;
						}
					}
					PathFinder::buildDistanceMap(spire_.pos, passable);

					for (const spd::Ref<Actor>& actor : Actor::chars()) {
						Char* const ch = actor->asChar();
						if (ch == nullptr) continue;
						if (!isA(ch, kCrystalGuardian)) continue;
						CrystalGuardian& guardian =
							static_cast<CrystalGuardian&>(*ch);
						const int32_t distance = pathDistanceAt(
							guardian.pos,
							"CrystalSpire::interact(distance)");

						if (guardian.state == guardian.SLEEPING) {
							guardian.aggro(Dungeon::hero.get());
							guardian.beckon(spire_.pos);

							// delays sleeping guardians that happen to be
							// near to the crystal
							if (distance < 20) {
								buffs::Buff::affect<buffs::Paralysis>(
									charRef(
										guardian,
										"CrystalSpire::interact()"),
									kParalysis,
									static_cast<float>(20 -
									                   distance));
							}
						} else if (guardian.state !=
							       guardian.HUNTING &&
						           guardian.target != spire_.pos) {
							guardian.beckon(spire_.pos);
							if (guardian.state != spire_.HUNTING) {
								guardian.aggro(Dungeon::hero.get());
							}

							// speeds up already woken guardians that
							// aren't very close
							if (distance > 8) {
								buffs::Buff::affect<buffs::Haste>(
									charRef(
										guardian,
										"CrystalSpire::interact()"),
									kHaste,
									static_cast<float>(spd::Math::max(
										15,
										spd::Math::round(
											static_cast<float>(
												distance - 8) /
											2.0f))));
							}
						}
					}
				}
			}

			buffs::Invisibility::dispel(hero_);
			hero_.spendAndNext(p_->delayFactor(&spire_));
		}

	private:
		CrystalSpire& spire_;
		hero::Hero& hero_;
		spd::Ref<items::quest::Pickaxe> p_;
	};

	// Java: Dungeon.hero.sprite.attack(pos, callback);
	const spd::Ref<watabou::utils::Callback> callback =
		spd::makeRef<PickaxeCallback>(*this, hero, p);
	if (static_cast<Char&>(hero).sprite != nullptr) {
		static_cast<Char&>(hero).sprite->attack(pos, callback);
	} else {
		// Headless: no attack animation will ever invoke the callback, so run
		// it now (its only delayed part is the hero turn spend).
		callback->call();
	}
	return false;
}

// Java: @Override public float spawningWeight() (:488-491) -- return 0.
float CrystalSpire::spawningWeight() {
	return 0.0f;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:499-513)
void CrystalSpire::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	putClassObject(bundle, SPRITE, spriteClass);
	bundle.putInt(HITS, hits);

	bundle.putFloat(ABILITY_COOLDOWN, abilityCooldown);
	for (std::size_t i = 0; i < targetedCells.size(); i++) {
		const std::vector<int32_t>& cells = targetedCells[i];
		const std::vector<int> bundleArr(cells.begin(), cells.end());
		const std::string key =
			std::string(TARGETED_CELLS) + std::to_string(i);
		bundle.putIntArray(key.c_str(), bundleArr);
	}
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:515-536)
void CrystalSpire::restoreFromBundle(spd::Bundle& bundle) {
	Mob::restoreFromBundle(bundle);

	std::string saved = bundle.getString(SPRITE);
	const std::string prefix = "class ";
	if (saved.compare(0, prefix.size(), prefix) == 0) {
		saved.erase(0, prefix.size());
	}
	if (const char* const known = knownSpireSprite(saved)) {
		spriteClass = known;
	}

	hits = bundle.getInt(HITS);

	if (hits >= 3) {
		if (!weak_from_this().expired()) {
			ui::BossHealthBar::assignBoss(
				std::static_pointer_cast<Mob>(shared_from_this()));
		}
	}

	abilityCooldown = bundle.getFloat(ABILITY_COOLDOWN);
	targetedCells.clear();
	int i = 0;
	for (;;) {
		const std::string key =
			std::string(TARGETED_CELLS) + std::to_string(i);
		if (!bundle.contains(key.c_str())) break;
		const std::vector<int32_t> targets = [&]() {
			std::vector<int32_t> out;
			for (const int j : bundle.getIntArray(key.c_str())) {
				out.push_back(static_cast<int32_t>(j));
			}
			return out;
		}();
		targetedCells.push_back(targets);
		i++;
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
