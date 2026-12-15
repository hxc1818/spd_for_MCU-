// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.journal.Catalog
// (SPN v4.0.3). See Catalog.h for the scope and the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"

#include <cstring>
#include <initializer_list>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/Badges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/armor/Armor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/potions/exotic/ExoticPotion.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/weapon/missiles/darts/TippedDart.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Journal.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace journal {

namespace {

const char* const kCatalogName =
	"com.shatteredpixel.shatteredpixeldungeon.journal.Catalog";
const messages::MessageClass kMessageClass = {kCatalogName, nullptr};

const char* const CATALOG_CLASSES = "catalog_classes";
const char* const CATALOG_SEEN = "catalog_seen";
const char* const CATALOG_USES = "catalog_uses";

constexpr int32_t INT_MAX_VALUE = std::numeric_limits<int32_t>::max();

}  // namespace

const std::array<Catalog::Type, Catalog::COUNT>& Catalog::values() {
	static const std::array<Type, COUNT> kValues = {
		Type::MELEE_WEAPONS,    Type::ARMOR,
		Type::ENCHANTMENTS,     Type::GLYPHS,
		Type::THROWN_WEAPONS,   Type::WANDS,
		Type::RINGS,            Type::ARTIFACTS,
		Type::TRINKETS,         Type::MISC_EQUIPMENT,

		Type::POTIONS,          Type::SEEDS,
		Type::SCROLLS,          Type::STONES,
		Type::FOOD,             Type::EXOTIC_POTIONS,
		Type::EXOTIC_SCROLLS,   Type::BOMBS,
		Type::TIPPED_DARTS,     Type::BREWS_ELIXIRS,
		Type::SPELLS,           Type::MISC_CONSUMABLES,
	};
	return kValues;
}

const char* Catalog::typeName(Type cat) {
	static const char* const kNames[COUNT] = {
		"MELEE_WEAPONS", "ARMOR",         "ENCHANTMENTS", "GLYPHS",
		"THROWN_WEAPONS", "WANDS",        "RINGS",        "ARTIFACTS",
		"TRINKETS",      "MISC_EQUIPMENT",

		"POTIONS",       "SEEDS",         "SCROLLS",      "STONES",
		"FOOD",          "EXOTIC_POTIONS", "EXOTIC_SCROLLS", "BOMBS",
		"TIPPED_DARTS",  "BREWS_ELIXIRS", "SPELLS",       "MISC_CONSUMABLES",
	};
	return kNames[static_cast<int32_t>(cat)];
}

Catalog::Type Catalog::typeValueOf(const char* name) {
	for (Type cat : values()) {
		if (std::strcmp(typeName(cat), name) == 0) return cat;
	}
	spd::throwJavaException("IllegalArgumentException",
	                        "Catalog.valueOf(%s): no such constant",
	                        name != nullptr ? name : "null");
}

// ---------------------------------------------------------------------------
// The per-category tables (Java's static initialiser :188-265).
//
// REPRESENTATION: every Java Class entry is the JVM binary name; see the
// header note. Built on first use, never at static-init time.
// ---------------------------------------------------------------------------

Catalog::Info& Catalog::info(Type cat) {
	static std::array<Info, COUNT> table = [] {
		std::array<Info, COUNT> t;

		auto addName = [&t](Type c, const char* name) {
			Info& state = t[static_cast<int32_t>(c)];
			const std::string key(name);
			if (state.seen.containsKey(key)) return;
			state.seen.put(key, false);
			state.useCount.put(key, 0);
		};
		auto addNames = [&addName](Type c,
		                           std::initializer_list<const char*> names) {
			for (const char* name : names) addName(c, name);
		};
		auto addList = [&addName](Type c,
		                          const std::vector<const char*>& names) {
			for (const char* name : names) addName(c, name);
		};
		auto addGenerator = [&addName](Type c,
		                               items::Generator::Category gc) {
			for (const char* name : items::Generator::info(gc).classes) {
				addName(c, name);
			}
		};

		(void)addNames;
		(void)addList;
		(void)addGenerator;
				addGenerator(Type::MELEE_WEAPONS, items::Generator::Category::WEP_T1);
		addGenerator(Type::MELEE_WEAPONS, items::Generator::Category::WEP_T2);
		addGenerator(Type::MELEE_WEAPONS, items::Generator::Category::WEP_T3);
		addGenerator(Type::MELEE_WEAPONS, items::Generator::Category::WEP_T4);
		addGenerator(Type::MELEE_WEAPONS, items::Generator::Category::WEP_T5);
		addGenerator(Type::ARMOR, items::Generator::Category::ARMOR);
		addGenerator(Type::THROWN_WEAPONS, items::Generator::Category::MIS_T1);
		addGenerator(Type::THROWN_WEAPONS, items::Generator::Category::MIS_T2);
		addGenerator(Type::THROWN_WEAPONS, items::Generator::Category::MIS_T3);
		addGenerator(Type::THROWN_WEAPONS, items::Generator::Category::MIS_T4);
		addGenerator(Type::THROWN_WEAPONS, items::Generator::Category::MIS_T5);
		addNames(Type::ENCHANTMENTS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Blazing", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Chilling", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Kinetic",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Shocking", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Venomous",
		});
		addNames(Type::ENCHANTMENTS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Blocking", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Blooming", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Eldritch",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Elastic", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Lucky", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Projecting",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Unstable", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vorpal",
		});
		addNames(Type::ENCHANTMENTS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Corrupting", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Crystal", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Grim",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.enchantments.Vampiric",
		});
		addNames(Type::ENCHANTMENTS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Annoying", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Displacing", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Dazzling",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Explosive", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Friendly", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Polarized",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Pressurized", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Sacrificial", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wayward",
			"com.shatteredpixel.shatteredpixeldungeon.items.weapon.curses.Wondrous",
		});
		addList(Type::GLYPHS, items::armor::Armor::Glyph::common());
		addList(Type::GLYPHS, items::armor::Armor::Glyph::uncommon());
		addList(Type::GLYPHS, items::armor::Armor::Glyph::rare());
		addList(Type::GLYPHS, items::armor::Armor::Glyph::curses());
		addGenerator(Type::WANDS, items::Generator::Category::WAND);
		addGenerator(Type::RINGS, items::Generator::Category::RING);
		addGenerator(Type::ARTIFACTS, items::Generator::Category::ARTIFACT);
		addGenerator(Type::TRINKETS, items::Generator::Category::TRINKET);
		addNames(Type::MISC_EQUIPMENT, {
			"com.shatteredpixel.shatteredpixeldungeon.items.BrokenSeal", "com.shatteredpixel.shatteredpixeldungeon.items.weapon.SpiritBow", "com.shatteredpixel.shatteredpixeldungeon.items.Waterskin",
			"com.shatteredpixel.shatteredpixeldungeon.items.bags.VelvetPouch", "com.shatteredpixel.shatteredpixeldungeon.items.bags.PotionBandolier", "com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder",
			"com.shatteredpixel.shatteredpixeldungeon.items.bags.MagicalHolster", "com.shatteredpixel.shatteredpixeldungeon.items.Amulet",
		});
		addGenerator(Type::POTIONS, items::Generator::Category::POTION);
		addGenerator(Type::SCROLLS, items::Generator::Category::SCROLL);
		addGenerator(Type::SEEDS, items::Generator::Category::SEED);
		addGenerator(Type::STONES, items::Generator::Category::STONE);
		addNames(Type::FOOD, {
			"com.shatteredpixel.shatteredpixeldungeon.items.food.Food", "com.shatteredpixel.shatteredpixeldungeon.items.food.Pasty", "com.shatteredpixel.shatteredpixeldungeon.items.food.MysteryMeat",
			"com.shatteredpixel.shatteredpixeldungeon.items.food.ChargrilledMeat", "com.shatteredpixel.shatteredpixeldungeon.items.food.StewedMeat", "com.shatteredpixel.shatteredpixeldungeon.items.food.FrozenCarpaccio",
			"com.shatteredpixel.shatteredpixeldungeon.items.food.SmallRation", "com.shatteredpixel.shatteredpixeldungeon.items.food.Berry", "com.shatteredpixel.shatteredpixeldungeon.items.food.SupplyRation",
			"com.shatteredpixel.shatteredpixeldungeon.items.food.Blandfruit", "com.shatteredpixel.shatteredpixeldungeon.items.food.PhantomMeat", "com.shatteredpixel.shatteredpixeldungeon.items.food.MeatPie",
		});
		for (const auto& e : items::potions::exotic::ExoticPotion::exoToReg()) addName(Type::EXOTIC_POTIONS, e.key.c_str());
		for (const auto& e : items::scrolls::exotic::ExoticScroll::exoToReg()) addName(Type::EXOTIC_SCROLLS, e.key.c_str());
		addNames(Type::BOMBS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Bomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.FrostBomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.Firebomb",
			"com.shatteredpixel.shatteredpixeldungeon.items.bombs.SmokeBomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.RegrowthBomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.WoollyBomb",
			"com.shatteredpixel.shatteredpixeldungeon.items.bombs.Noisemaker", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.FlashBangBomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.HolyBomb",
			"com.shatteredpixel.shatteredpixeldungeon.items.bombs.ArcaneBomb", "com.shatteredpixel.shatteredpixeldungeon.items.bombs.ShrapnelBomb",
		});
		for (const auto& e : items::weapon::missiles::darts::TippedDart::types) addName(Type::TIPPED_DARTS, e.second.c_str());
		addNames(Type::BREWS_ELIXIRS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.UnstableBrew", "com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.InfernalBrew", "com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.BlizzardBrew",
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.ShockingBrew", "com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.CausticBrew", "com.shatteredpixel.shatteredpixeldungeon.items.potions.brews.AquaBrew",
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfHoneyedHealing", "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfAquaticRejuvenation", "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfArcaneArmor",
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfDragonsBlood", "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfIcyTouch", "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfToxicEssence",
			"com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfMight", "com.shatteredpixel.shatteredpixeldungeon.items.potions.elixirs.ElixirOfFeatherFall",
		});
		addNames(Type::SPELLS, {
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.UnstableSpell", "com.shatteredpixel.shatteredpixeldungeon.items.spells.WildEnergy", "com.shatteredpixel.shatteredpixeldungeon.items.spells.TelekineticGrab",
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.PhaseShift", "com.shatteredpixel.shatteredpixeldungeon.items.spells.Alchemize", "com.shatteredpixel.shatteredpixeldungeon.items.spells.CurseInfusion",
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.MagicalInfusion", "com.shatteredpixel.shatteredpixeldungeon.items.spells.Recycle", "com.shatteredpixel.shatteredpixeldungeon.items.spells.ReclaimTrap",
			"com.shatteredpixel.shatteredpixeldungeon.items.spells.SummonElemental", "com.shatteredpixel.shatteredpixeldungeon.items.spells.BeaconOfReturning",
		});
		addNames(Type::MISC_CONSUMABLES, {
			"com.shatteredpixel.shatteredpixeldungeon.items.Gold", "com.shatteredpixel.shatteredpixeldungeon.items.EnergyCrystal", "com.shatteredpixel.shatteredpixeldungeon.items.Dewdrop",
			"com.shatteredpixel.shatteredpixeldungeon.items.keys.IronKey", "com.shatteredpixel.shatteredpixeldungeon.items.keys.GoldenKey", "com.shatteredpixel.shatteredpixeldungeon.items.keys.CrystalKey",
			"com.shatteredpixel.shatteredpixeldungeon.items.keys.WornKey", "com.shatteredpixel.shatteredpixeldungeon.items.trinkets.TrinketCatalyst", "com.shatteredpixel.shatteredpixeldungeon.items.Stylus",
			"com.shatteredpixel.shatteredpixeldungeon.items.Torch", "com.shatteredpixel.shatteredpixeldungeon.items.Honeypot", "com.shatteredpixel.shatteredpixeldungeon.items.Ankh",
			"com.shatteredpixel.shatteredpixeldungeon.items.quest.CorpseDust", "com.shatteredpixel.shatteredpixeldungeon.items.quest.Embers", "com.shatteredpixel.shatteredpixeldungeon.items.quest.CeremonialCandle",
			"com.shatteredpixel.shatteredpixeldungeon.items.quest.DarkGold", "com.shatteredpixel.shatteredpixeldungeon.items.quest.EscapeCrystal", "com.shatteredpixel.shatteredpixeldungeon.items.quest.VaultBeacon",
			"com.shatteredpixel.shatteredpixeldungeon.items.quest.DwarfToken", "com.shatteredpixel.shatteredpixeldungeon.items.quest.ImpStatue", "com.shatteredpixel.shatteredpixeldungeon.items.quest.GooBlob",
			"com.shatteredpixel.shatteredpixeldungeon.items.TengusMask", "com.shatteredpixel.shatteredpixeldungeon.items.quest.MetalShard", "com.shatteredpixel.shatteredpixeldungeon.items.KingsCrown",
			"com.shatteredpixel.shatteredpixeldungeon.items.LiquidMetal", "com.shatteredpixel.shatteredpixeldungeon.items.ArcaneResin", "com.shatteredpixel.shatteredpixeldungeon.items.remains.SealShard",
			"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenStaff", "com.shatteredpixel.shatteredpixeldungeon.items.remains.CloakScrap", "com.shatteredpixel.shatteredpixeldungeon.items.remains.BowFragment",
			"com.shatteredpixel.shatteredpixeldungeon.items.remains.BrokenHilt", "com.shatteredpixel.shatteredpixeldungeon.items.remains.TornPage",
		});
		return t;
	}();
	return table[static_cast<int32_t>(cat)];
}

// Java's two static catalog lists (:267-295).
spd::ArrayList<Catalog::Type> Catalog::equipmentCatalogs = {
	Type::MELEE_WEAPONS, Type::ARMOR,     Type::ENCHANTMENTS,
	Type::GLYPHS,        Type::THROWN_WEAPONS, Type::WANDS,
	Type::RINGS,         Type::ARTIFACTS, Type::TRINKETS,
	Type::MISC_EQUIPMENT,
};

spd::ArrayList<Catalog::Type> Catalog::consumableCatalogs = {
	Type::POTIONS,      Type::SCROLLS,      Type::SEEDS,
	Type::STONES,       Type::FOOD,         Type::EXOTIC_POTIONS,
	Type::EXOTIC_SCROLLS, Type::BOMBS,      Type::TIPPED_DARTS,
	Type::BREWS_ELIXIRS, Type::SPELLS,      Type::MISC_CONSUMABLES,
};

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------

spd::ArrayList<const spd::Class*> Catalog::items(Type cat) {
	spd::ArrayList<const spd::Class*> out;
	for (const spd::String& name : info(cat).seen.keySet()) {
		const spd::Class* cls = spd::findClass(name.c_str());
		if (cls != nullptr) out.add(cls);
	}
	return out;
}

spd::String Catalog::title(Type cat) {
	return messages::Messages::get(&kMessageClass,
	                               spd::String(typeName(cat)) + ".title");
}

int Catalog::totalItems(Type cat) {
	return info(cat).seen.size();
}

int Catalog::totalSeen(Type cat) {
	int seenTotal = 0;
	for (const bool itemSeen : info(cat).seen.values()) {
		if (itemSeen) seenTotal++;
	}
	return seenTotal;
}

bool Catalog::isSeen(const spd::Class* cls) {
	if (cls == nullptr) return false;
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		if (state.seen.containsKey(name)) {
			return state.seen.get(name);
		}
	}
	return false;
}

void Catalog::setSeen(const spd::Class* cls) {
	if (cls == nullptr) {
		spd::throwJavaException("NullPointerException", "Catalog::setSeen");
	}
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		if (state.seen.containsKey(name) && !state.seen.get(name)) {
			state.seen.put(name, true);
			Journal::saveNeeded = true;
		}
	}
	Badges::validateCatalogBadges();
}

int Catalog::useCount(const spd::Class* cls) {
	if (cls == nullptr) return 0;
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		if (state.useCount.containsKey(name)) {
			return state.useCount.get(name);
		}
	}
	return 0;
}

void Catalog::countUse(const spd::Class* cls) {
	countUses(cls, 1);
}

void Catalog::countUses(const spd::Class* cls, int uses) {
	if (cls == nullptr) {
		spd::throwJavaException("NullPointerException", "Catalog::countUses");
	}
	const std::string name(cls->name);
	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		if (state.useCount.containsKey(name) &&
		    state.useCount.get(name) != INT_MAX_VALUE) {
			const int next = state.useCount.get(name) + uses;
			state.useCount.put(name, next);
			// Java's overflow catch (:333-335).
			if (next < -1000000000) {
				state.useCount.put(name, INT_MAX_VALUE);
			}
			Journal::saveNeeded = true;
		}
	}
}

// ---------------------------------------------------------------------------
// Save/load (:341-404)
// ---------------------------------------------------------------------------

void Catalog::store(spd::Bundle& bundle) {
	spd::ArrayList<std::string> classes;
	spd::ArrayList<bool> seen;
	spd::ArrayList<int> uses;

	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		for (const auto& entry : state.seen) {
			const int count = state.useCount.get(entry.key);
			if (entry.value || count > 0) {
				classes.add(entry.key);
				seen.add(entry.value);
				uses.add(count);
			}
		}
	}

	// Java writes Class[] with Bundle.put, i.e. array[i].getName() -- bare
	// names. Class views with a null factory are enough for putClassArray.
	std::vector<spd::Class> views(static_cast<size_t>(classes.size()));
	std::vector<const spd::Class*> ptrs(static_cast<size_t>(classes.size()));
	for (int i = 0; i < classes.size(); i++) {
		views[static_cast<size_t>(i)].name = classes.get(i).c_str();
		views[static_cast<size_t>(i)].factory = nullptr;
		ptrs[static_cast<size_t>(i)] = &views[static_cast<size_t>(i)];
	}
	bundle.putClassArray(CATALOG_CLASSES, ptrs.data(), ptrs.size());

	std::vector<bool> seenVec;
	seenVec.reserve(static_cast<size_t>(seen.size()));
	for (bool b : seen) seenVec.push_back(b);
	std::unique_ptr<bool[]> seenArr(new bool[seenVec.size()]);
	for (size_t i = 0; i < seenVec.size(); i++) seenArr[i] = seenVec[i];
	bundle.putBooleanArray(CATALOG_SEEN, seenArr.get(), seenVec.size());

	std::vector<int> useVec;
	useVec.reserve(static_cast<size_t>(uses.size()));
	for (int v : uses) useVec.push_back(v);
	bundle.putIntArray(CATALOG_USES, useVec);
}

void Catalog::restore(spd::Bundle& bundle) {
	// Java only guards on CATALOG_CLASSES (:379); the other two reads would
	// throw on a malformed save, which the Bundle accessors make loud.
	if (!bundle.contains(CATALOG_CLASSES)) {
		return;
	}
	const std::vector<spd::Class*> classes =
		bundle.getClassArray(CATALOG_CLASSES);
	const std::vector<bool> seen = bundle.getBooleanArray(CATALOG_SEEN);
	const std::vector<int> uses = bundle.getIntArray(CATALOG_USES);

	for (size_t i = 0; i < classes.size(); i++) {
		// Java would throw an ArrayIndexOutOfBoundsException here.
		if (i >= seen.size() || i >= uses.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"Catalog::restore: seen/uses shorter than classes");
		}
		if (classes[i] == nullptr) continue;
		const std::string name(classes[i]->name);
		for (Type cat : values()) {
			Info& state = Catalog::info(cat);
			if (state.seen.containsKey(name)) {
				state.seen.put(name, seen[i]);
				state.useCount.put(name, uses[i]);
			}
		}
	}
}

void Catalog::unload() {
	for (Type cat : values()) {
		Info& state = Catalog::info(cat);
		const spd::ArrayList<std::string> names = state.seen.keySet();
		for (const std::string& name : names) {
			state.seen.put(name, false);
			state.useCount.put(name, 0);
		}
	}
}

}  // namespace journal
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
