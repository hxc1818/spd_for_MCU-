// SPD-MCU -- port of ...actors.mobs.Mimic. See Mimic.h.
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mimic.h"

#include <cstddef>
#include <cstring>
#include <vector>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Challenges.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/CrystalMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/EbonyMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/GoldenMimic.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/CellEmitter.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/Speck.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Gold.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Heap.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Item.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/trinkets/MimicTooth.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace actors {
namespace mobs {

using spd::game::com::watabou::utils::Random;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic";

// Java: private static final String LEVEL = "level";
//       private static final String ITEMS = "items";
//       private static final String STEALTHY = "stealthy"; (:71-73)
const char* const LEVEL = "level";
const char* const ITEMS = "items";
const char* const STEALTHY = "stealthy";

// -fno-rtti: exact dotted class names stand in for Java's instanceof.
const char* const kItemName =
	"com.shatteredpixel.shatteredpixeldungeon.items.Item";
// Every Item lives under this package; the pre-cast sanity check of
// restoreFromBundle (same policy as Thief::restoreFromBundle).
const char* const kItemsPrefix =
	"com.shatteredpixel.shatteredpixeldungeon.items.";

// Java: Swiftthistle.TimeBubble.class and TimekeepersHourglass.timeFreeze.class
// (Mimic.java:164-165). JVM binary names; both classes are unported, so only a
// test double can carry these names today.
const char* const kTimeBubble =
	"com.shatteredpixel.shatteredpixeldungeon.plants.Swiftthistle$TimeBubble";
const char* const kTimeFreeze =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"TimekeepersHourglass$timeFreeze";

[[noreturn]] void unportedMethod(const char* method, const char* dependency) {
	spd::throwJavaException(
		"UnsupportedOperationException",
		"%s is not implemented yet: it needs %s, which is not ported", method,
		dependency);
}

// Dungeon.level for a direct dereference: Java NPEs, the port refuses loudly.
levels::Level& levelOrThrow(const char* where) {
	if (!Dungeon::level) {
		spd::throwJavaException("NullPointerException",
		                        "%s: Dungeon.level is null", where);
	}
	return *Dungeon::level;
}

// Java's heroFOV[pos] index: Java AIOOBEs outside the array, the port refuses.
bool heroFovAt(levels::Level& level, int pos, const char* where) {
	if (pos < 0 || static_cast<std::size_t>(pos) >= level.heroFOV.size()) {
		spd::throwJavaException(
			"ArrayIndexOutOfBoundsException",
			"%s: heroFOV[%d] is outside the %d-cell level", where, pos,
			static_cast<int>(level.heroFOV.size()));
	}
	return level.heroFOV[static_cast<std::size_t>(pos)] != 0;
}

// Java: Actor.chars().contains(this) -- identity over the scheduler's Char set
// (same helper as Mob.cpp's charsContains, file-local there).
bool charsContainChar(Char* ch) {
	if (ch == nullptr) return false;
	for (const spd::Ref<Actor>& a : Actor::chars()) {
		if (a->asChar() == ch) return true;
	}
	return false;
}

// Java: MimicTooth.stealthyMimics() (Mimic.java:325, :355).
bool stealthyMimics(const char* where) {
	(void)where;
	return items::trinkets::MimicTooth::stealthyMimics();
}

// Java's Messages.get(this, ...) walks getClass()'s superclass chain. No RTTI:
// spell the chain out once, exactly like Monk.cpp's monkMessageClass().
const messages::MessageClass* mimicMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kActorClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Actor",
		&kObjectClass};
	static const messages::MessageClass kCharClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.Char",
		&kActorClass};
	static const messages::MessageClass kMobClass{
		"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mob",
		&kCharClass};
	static const messages::MessageClass kMimicClass{kName, &kMobClass};
	return &kMimicClass;
}

// Java chain: Heap -> java.lang.Object (Heap.cpp's Heap::messageClass).
const messages::MessageClass* heapMessageClass() {
	static const messages::MessageClass kObjectClass{"java.lang.Object",
	                                                 nullptr};
	static const messages::MessageClass kHeapClass{
		"com.shatteredpixel.shatteredpixeldungeon.items.Heap",
		&kObjectClass};
	return &kHeapClass;
}

// -fno-rtti version of Java's blind (Item) cast in restoreFromBundle, with the
// same pre-cast package check Thief::restoreFromBundle documents.
spd::Ref<items::Item> asItem(spd::Bundlable* raw) {
	if (raw == nullptr) return nullptr;
	if (std::strncmp(raw->javaClassName(), kItemsPrefix,
	                 std::strlen(kItemsPrefix)) != 0) {
		spd::throwJavaException(
			"ClassCastException",
			"Mimic::restoreFromBundle(): %s cannot be cast to Item",
			raw->javaClassName());
	}
	items::Item* const asItemPtr = static_cast<items::Item*>(raw);
	if (!asItemPtr->isInstanceOf(kItemName)) {
		spd::throwJavaException(
			"ClassCastException",
			"Mimic::restoreFromBundle(): %s cannot be cast to Item",
			raw->javaClassName());
	}
	return spd::Ref<items::Item>(asItemPtr);
}

// Registered by hand, so the generated registry drops its stub. The literal
// must be spelled here (not through kName): tools/gen_class_registry.py
// recognises registrations by their string literal.
const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.actors.mobs.Mimic", Mimic);

}  // namespace

// Java's instance initializer (:55-65). Mob's constructor already installed
// ENEMY/SLEEPING; the initializer overrides both.
Mimic::Mimic() {
	spriteClass =
		"com.shatteredpixel.shatteredpixeldungeon.sprites.MimicSprite";

	properties_.add(Char::Property::DEMONIC);

	EXP = 0;

	// mimics are neutral when hidden
	alignment = Alignment::NEUTRAL;
	state = PASSIVE;
}

const char* Mimic::javaClassName() const {
	return kName;
}

// Java: @Override public void storeInBundle(Bundle bundle) (:75-81)
void Mimic::storeInBundle(spd::Bundle& bundle) const {
	Mob::storeInBundle(bundle);
	if (items_.has_value()) {
		// Java: bundle.put(ITEMS, items) -- Bundle's Collection form.
		std::vector<spd::Bundlable*> saved;
		saved.reserve(static_cast<std::size_t>(items_->size()));
		for (const spd::Ref<items::Item>& item : *items_) {
			saved.push_back(item.get());
		}
		bundle.putCollection(ITEMS, saved);
	}
	bundle.putInt(LEVEL, level);
	bundle.putBool(STEALTHY, stealthy_);
}

// Java: @Override public void restoreFromBundle(Bundle bundle) (:83-96)
void Mimic::restoreFromBundle(spd::Bundle& bundle) {
	if (bundle.contains(ITEMS)) {
		const std::vector<spd::Bundlable*> saved = bundle.getCollection(ITEMS);
		spd::ArrayList<spd::Ref<items::Item>> restored;
		for (spd::Bundlable* const raw : saved) {
			const spd::Ref<items::Item> item = asItem(raw);
			if (item != nullptr) restored.add(item);
		}
		items_ = restored;
	}
	level = bundle.getInt(LEVEL);
	adjustStats(level);
	stealthy_ = bundle.getBoolean(STEALTHY);
	Mob::restoreFromBundle(bundle);
	if (state != PASSIVE && alignment == Alignment::NEUTRAL) {
		alignment = Alignment::ENEMY;
	}
}

// Java: @Override public boolean add(Buff buff) (:98-109)
bool Mimic::add(const spd::Ref<buffs::Buff>& buff) {
	if (Mob::add(buff)) {
		if (buff == nullptr) {
			// Java NPEs at buff.type; refuse instead of dereferencing.
			spd::throwJavaException(
				"NullPointerException",
				"Mimic::add(): buff is null (Mimic.java:101)");
		}
		if (buff->type == buffs::Buff::buffType::NEGATIVE &&
		    alignment == Alignment::NEUTRAL) {
			alignment = Alignment::ENEMY;
			stopHiding();
			// Java: if (sprite != null) sprite.idle(); (Mimic.java:104)
			if (static_cast<Char&>(*this).sprite != nullptr) {
				static_cast<Char&>(*this).sprite->idle();
			}
		}
		return true;
	}
	return false;
}

// Java: @Override public String name() (:111-118)
spd::String Mimic::name() {
	if (alignment == Alignment::NEUTRAL) {
		return messages::Messages::get(heapMessageClass(), "chest");
	}
	return messages::Messages::get(mimicMessageClass(), "name");
}

// Java: @Override public String description() (:120-131)
spd::String Mimic::description() {
	if (alignment == Alignment::NEUTRAL) {
		const spd::String chestDesc =
			messages::Messages::get(heapMessageClass(), "chest_desc");
		if (stealthy()) {
			return chestDesc;
		}
		return chestDesc + "\n\n" +
		       messages::Messages::get(mimicMessageClass(), "hidden_hint");
	}
	return messages::Messages::get(mimicMessageClass(), "desc");
}

// Java: @Override protected boolean act() (:133-145)
bool Mimic::act() {
	if (alignment == Alignment::NEUTRAL && state != PASSIVE) {
		alignment = Alignment::ENEMY;
		// Java: if (sprite != null) sprite.idle(); (Mimic.java:137)
		if (static_cast<Char&>(*this).sprite != nullptr) {
			static_cast<Char&>(*this).sprite->idle();
		}
		levels::Level& mapLevel = levelOrThrow("Mimic::act()");
		if (heroFovAt(mapLevel, pos, "Mimic::act()")) {
			// Java (:139-141): GLog.w(Messages.get(this, "reveal"));
			//   CellEmitter.get(pos).burst(Speck.factory(Speck.STAR), 10);
			//   Sample.INSTANCE.play(Assets.Sounds.MIMIC);
			utils::GLog::w(
				messages::Messages::get(mimicMessageClass(), "reveal"));
			effects::CellEmitter::get(pos)->burst(
				effects::Speck::factory(effects::Speck::STAR), 10);
			watabou::noosa::Sample::instance().play(Assets::Sounds::MIMIC);
		}
	}
	return Mob::act();
}

// Java: @Override public CharSprite sprite() (:147-152)
actors::sprites::CharSprite* Mimic::sprite() {
	// Java calls super.sprite() and then hideMimic() while NEUTRAL. The sprite
	// package is unported, so Mob::sprite()'s loud refusal covers both.
	return Mob::sprite();
}

// Java: @Override public boolean interact(Char c) (:154-173)
bool Mimic::interact(Char* c) {
	if (alignment != Alignment::NEUTRAL || c != Dungeon::hero.get()) {
		// Java: return super.interact(c); (Mimic.java:157) -- Mob does not
		// override, so this is Char's.
		return Char::interact(c);
	}

	stopHiding();

	if (!Dungeon::hero) {
		// Guarded by the identity test above (c == Dungeon.hero), so only a
		// null c with a null hero can get here; Java NPEs at Dungeon.hero.
		spd::throwJavaException(
			"NullPointerException",
			"Mimic::interact(): Dungeon.hero is null (Mimic.java:161)");
	}
	hero::Hero& h = *Dungeon::hero;

	// Java: Dungeon.hero.busy(); (:161)
	h.busy();

	// Java: Dungeon.hero.sprite.operate(pos); (:162)
	if (static_cast<Char&>(h).sprite != nullptr) {
		static_cast<Char&>(h).sprite->operate(pos);
	}

	// Java (:163-165):
	//   if (Dungeon.hero.invisible <= 0
	//           && Dungeon.hero.buff(Swiftthistle.TimeBubble.class) == null
	//           && Dungeon.hero.buff(TimekeepersHourglass.timeFreeze.class) == null){
	if (h.invisible <= 0 && h.buff(kTimeBubble) == nullptr &&
	    h.buff(kTimeFreeze) == nullptr) {
		return doAttack(&h);
	}

	// Java (:167-171)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->idle();
	}
	alignment = Alignment::ENEMY;
	h.spendAndNext(1.0f);
	return true;
}

// Java: @Override public void onAttackComplete() (:175-183)
void Mimic::onAttackComplete() {
	Mob::onAttackComplete();
	if (alignment == Alignment::NEUTRAL) {
		alignment = Alignment::ENEMY;
		if (!Dungeon::hero) {
			// Java NPEs at Dungeon.hero.spendAndNext; refuse instead.
			spd::throwJavaException(
				"NullPointerException",
				"Mimic::onAttackComplete(): Dungeon.hero is null "
				"(Mimic.java:180)");
		}
		Dungeon::hero->spendAndNext(1.0f);
		enemySeen = true;
	}
}

// Java: @Override public int defenseProc(Char enemy, int damage) (:185-192)
int32_t Mimic::defenseProc(Char* enemy, int32_t damage) {
	if (state == PASSIVE) {
		alignment = Alignment::ENEMY;
		stopHiding();
	}
	return Mob::defenseProc(enemy, damage);
}

// Java: @Override public void damage(int dmg, Object src) (:194-201)
void Mimic::damage(int32_t dmg, const Char::DamageSource& src) {
	if (state == PASSIVE) {
		alignment = Alignment::ENEMY;
		stopHiding();
	}
	Mob::damage(dmg, src);
}

// Java: @Override public void die(Object cause) (:203-210)
void Mimic::die() {
	if (state == PASSIVE) {
		alignment = Alignment::ENEMY;
		stopHiding();
	}
	Mob::die();
}

// Java: public void stopHiding() (:212-222)
void Mimic::stopHiding() {
	state = HUNTING;

	// Java: if (sprite != null) sprite.idle(); (Mimic.java:214)
	if (static_cast<Char&>(*this).sprite != nullptr) {
		static_cast<Char&>(*this).sprite->idle();
	}

	if (charsContainChar(this)) {
		levels::Level& mapLevel = levelOrThrow("Mimic::stopHiding()");
		if (heroFovAt(mapLevel, pos, "Mimic::stopHiding()")) {
			Char* const hero = Dungeon::heroChar();
			enemy = hero;
			if (hero == nullptr) {
				// Java: target = Dungeon.hero.pos, an NPE.
				spd::throwJavaException(
					"NullPointerException",
					"Mimic::stopHiding(): Dungeon.hero is null "
					"(Mimic.java:217)");
			}
			target = hero->pos;
			// Java (:218-220): GLog.w(Messages.get(this, "reveal"));
			//   CellEmitter.get(pos).burst(Speck.factory(Speck.STAR), 10);
			//   Sample.INSTANCE.play(Assets.Sounds.MIMIC);
			utils::GLog::w(
				messages::Messages::get(mimicMessageClass(), "reveal"));
			effects::CellEmitter::get(pos)->burst(
				effects::Speck::factory(effects::Speck::STAR), 10);
			watabou::noosa::Sample::instance().play(Assets::Sounds::MIMIC);
		}
	}
}

// Java: public boolean stealthy() (:224-227)
bool Mimic::stealthy() {
	return stealthy_;
}

// Java: @Override public int damageRoll() (:229-236)
int32_t Mimic::damageRoll() {
	if (alignment == Alignment::NEUTRAL) {
		return Random::NormalIntRange(2 + 2 * level, 2 + 2 * level);
	}
	return Random::NormalIntRange(1 + level, 2 + 2 * level);
}

// Java: @Override public int drRoll() (:238-241)
// super.drRoll() is evaluated FIRST in Java; C++ does not order `+` operands
// and both draw from Random, so sequence them explicitly.
int32_t Mimic::drRoll() {
	const int32_t base = Char::drRoll();
	return base + Random::NormalIntRange(0, 1 + level / 2);
}

// Java: @Override public void beckon(int cell) (:243-248)
// C++ SHADOW of non-virtual Mob::beckon -- see Mimic.h.
void Mimic::beckon(int cell) {
	if (alignment != Alignment::NEUTRAL) {
		Mob::beckon(cell);
	}
}

// Java: @Override public int attackSkill(Char target) (:250-257)
int32_t Mimic::attackSkill(Char* target) {
	if (target != nullptr && alignment == Alignment::NEUTRAL &&
	    target->invisible <= 0) {
		return INFINITE_ACCURACY;
	}
	return 6 + level;
}

// Java: public void setLevel(int level) (:259-262)
void Mimic::setLevel(int32_t lvl) {
	level = lvl;
	adjustStats(lvl);
}

// Java: public void adjustStats(int level) (:264-269)
void Mimic::adjustStats(int32_t lvl) {
	HP = HT = (1 + lvl) * 6;
	defenseSkill_ = 2 + lvl / 2;

	enemySeen = true;
}

// Java: @Override public void rollToDropLoot() (:271-281)
//
// PORTED: the items loop structure and the `items = null` reset.
// GUARDED: Dungeon.level.drop(item, pos) is a loud stub in this build (and the
// returned Heap's sprite.drop() is rendering). The drop happens BEFORE the
// reset, exactly like Java, so a refusal never loses the stored items.
void Mimic::rollToDropLoot() {
	if (items_.has_value()) {
		levels::Level& mapLevel = levelOrThrow("Mimic::rollToDropLoot()");
		for (const spd::Ref<items::Item>& item : *items_) {
			const spd::Ref<items::Heap> heap = mapLevel.drop(item, pos);
			if (heap == nullptr) {
				// Java would NPE at heap.sprite; refuse instead.
				spd::throwJavaException(
					"NullPointerException",
					"Mimic::rollToDropLoot(): Level::drop returned null "
					"(Mimic.java:276)");
			}
			if (heap->sprite != nullptr) {
				// Java: Dungeon.level.drop(item, pos).sprite.drop();
				heap->sprite->drop();
			}
		}
		items_.reset();
	}
	Mob::rollToDropLoot();
}

// Java: @Override public float spawningWeight() (:283-286) -- 0.
float Mimic::spawningWeight() {
	return 0.0f;
}

// Java: @Override public boolean reset() (:288-292)
bool Mimic::reset() {
	if (state != PASSIVE) state = WANDERING;
	return true;
}

// Java: public static Mimic spawnAt(int pos, Item... items) (:294-296)
spd::Ref<Mimic> Mimic::spawnAt(
	int pos, std::initializer_list<spd::Ref<items::Item>> spawnItems) {
	return spawnAt(pos, kName, spawnItems);
}

// Java: public static Mimic spawnAt(int pos, Class mimicType,
//         Item... items) (:298-300)
spd::Ref<Mimic> Mimic::spawnAt(
	int pos, const char* mimicType,
	std::initializer_list<spd::Ref<items::Item>> spawnItems) {
	return spawnAt(pos, mimicType, true, spawnItems);
}

// Java: public static Mimic spawnAt(int pos, boolean useDecks,
//         Item... items) (:302-304)
spd::Ref<Mimic> Mimic::spawnAt(
	int pos, bool useDecks,
	std::initializer_list<spd::Ref<items::Item>> spawnItems) {
	return spawnAt(pos, kName, useDecks, spawnItems);
}

// Java: public static Mimic spawnAt(int pos, Class mimicType,
//         boolean useDecks, Item... items) (:306-330)
spd::Ref<Mimic> Mimic::spawnAt(
	int pos, const char* mimicType, bool useDecks,
	std::initializer_list<spd::Ref<items::Item>> spawnItems) {
	spd::Ref<Mimic> m;
	if (mimicType == nullptr ||
	    std::strcmp(mimicType, kName) == 0) {
		m = spd::makeRef<Mimic>();
	} else if (std::strcmp(
	               mimicType,
	               "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	               "GoldenMimic") == 0) {
		m = spd::makeRef<GoldenMimic>();
	} else if (std::strcmp(
	               mimicType,
	               "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	               "CrystalMimic") == 0) {
		m = spd::makeRef<CrystalMimic>();
	} else if (std::strcmp(
	               mimicType,
	               "com.shatteredpixel.shatteredpixeldungeon.actors.mobs."
	               "EbonyMimic") == 0) {
		m = spd::makeRef<EbonyMimic>();
	} else {
		// Java (:311-316): Reflection.newInstance for any other Mimic
		// subclass; its name has no C++ class here.
		unportedMethod(
			"Mimic::spawnAt()",
			"Reflection.newInstance for a Mimic subclass other than Mimic, "
			"GoldenMimic, CrystalMimic or EbonyMimic (Mimic.java:311-316)");
	}

	// Java: m.items = new ArrayList<>(Arrays.asList(items));
	m->items_.emplace();
	for (const spd::Ref<items::Item>& item : spawnItems) {
		m->items_->add(item);
	}

	// Java: m.setLevel(Dungeon.scalingDepth()); m.pos = pos; (:319-320)
	m->setLevel(Dungeon::scalingDepth());
	m->pos = pos;

	// generate an extra reward for killing the mimic
	m->generatePrize(useDecks);

	if (stealthyMimics("Mimic::spawnAt()")) {
		m->stealthy_ = true;
	}

	return m;
}

// Java: protected void generatePrize(boolean useDecks) (:332-359)
void Mimic::generatePrize(bool useDecks) {
	if (!items_.has_value()) {
		// Java NPEs at items.add; refuse instead.
		spd::throwJavaException(
			"NullPointerException",
			"Mimic::generatePrize(): items is null (Mimic.java:353)");
	}

	spd::Ref<items::Item> reward;
	do {
		switch (Random::Int(5)) {
		case 0: {
			// Java: reward = new Gold().random();
			const spd::Ref<items::Gold> gold = spd::makeRef<items::Gold>();
			gold->random();
			reward = gold;
			break;
		}
		case 1:
			reward = items::Generator::randomMissile(!useDecks);
			break;
		case 2:
			reward = items::Generator::randomArmor();
			break;
		case 3:
			reward = items::Generator::randomWeapon(!useDecks);
			break;
		case 4:
			reward = useDecks
			             ? items::Generator::random(
			                   items::Generator::Category::RING)
			             : items::Generator::randomUsingDefaults(
			                   items::Generator::Category::RING);
			break;
		}
		// Challenges::isItemBlocked(Item) only tests `instanceof Dewdrop`
		// in this Java version (Challenges.java:71-79); none of the reward
		// families is a Dewdrop, so the ported boolean form is exact.
	} while (reward == nullptr || Challenges::isItemBlocked(false));
	items_->add(reward);

	if (stealthyMimics("Mimic::generatePrize()")) {
		// add an extra random item if player has a mimic tooth
		items_->add(items::Generator::randomUsingDefaults());
	}
}

}  // namespace mobs
}  // namespace actors
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
