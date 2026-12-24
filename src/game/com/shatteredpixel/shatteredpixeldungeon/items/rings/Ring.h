// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.rings.Ring
// (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/rings/
//   Ring.java (459 lines)
// for the family base the generated rings build on:
//
//   * identity and the gem field (:74-77, :101-125): stackable/default state,
//     the random-gem assignment;
//   * anonymize() (:106-113), name()/desc()/info() (:171-209);
//   * upgrade() (:227-236), identify()/isIdentified() (:238-248),
//     setIDReady()/readyToIdentify() (:250-256), random() (:258-278),
//     value() (:292-309);
//   * the save format (:315-327) with Java's `levels_to_ID` key;
//   * onHeroGainExp() (:329-346), buffedLvl() (:348-355);
//   * the static bonus arithmetic getBonus/getBuffedBonus (:357-386) and the
//     description helpers soloBonus/soloBuffedBonus/combinedBonus/
//     combinedBuffedBonus (:388-428);
//   * the nested RingBuff (:430-458).
//
// WHAT IS A LOUD STUB:
//   * activate()'s buff() effect and the RingBuff's real behaviour -- the
//     ring glyph/effect layer is not ported. buff() is a SEAM returning null
//     (Java's own default), so a generated ring inherits it and documents the
//     omission.
//   * buffedLvl()'s EnhancedRings bonus (:351-353) -- EnhancedRings is
//     unported; a present buff refuses, an absent one is Java's exact result.
//   * getBonus/getBuffedBonus's SpiritForm fallback (:363-369, :379-385) --
//     SpiritForm is unported; the attached-buff sum is real.
//   - doUnequip()/activate()'s buff detach is real; KindofMisc::doUnequip is
//     itself a partial stub.
//
// IDENTIFICATION: Java keeps a global ItemStatusHandler (known classes,
// random gem and sprite id) behind initGems()/clearGems()/save()/
// saveSelectively()/restore() (:80-99). The port wires the real
// ItemStatusHandler (items/ItemStatusHandler.h) through those statics. Before
// the handler is initialised -- the tests and any caller that has not run
// Dungeon.init() -- isKnown()/setKnown() keep the pre-handler behaviour on a
// file-local set of known JVM binary names. The gem image asset id is
// unported either way (image_ keeps its base default).
//
// FIELD NAME MAP (Item.h's rule):
//   Java field            C++ field          Java method that forced it
//   Buff buff             buff_              RingBuff buff()
//   Class buffClass       buffClassName      (a Class is a binary name here)
//
// BUNDLE: Ring adds one key, `levels_to_ID` (float). The handler's
// <SimpleName>_label / <SimpleName>_known block lives in the Dungeon/Rankings
// handler bundle, not in the ring's own.
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_map.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/ItemStatusHandler.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/KindofMisc.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace rings {

class Ring : public KindofMisc {
public:
	const char* javaClassName() const override;

	Ring();
	~Ring() override = default;

	// Java (:430-458). Declared first so the Ref below is the nested type.
	class RingBuff;

	// Java (:106-113).
	void anonymize();

	// Java (:507-509): resolves randomized sprite id from the global handler
	// when image_ is unset (C++ base-ctor reset() cannot see the subclass
	// javaClassName() yet).
	int32_t image() const override;

	// Java (:115-125). The handler branch is the identification seam.
	void reset() override;

	// Java (:127-134).
	void activate(actors::Char* ch) override;

	// Java (:136-152).
	bool doUnequip(actors::hero::Hero* hero, bool collect,
	               bool single) override;

	// Java (:154-169).
	bool isKnown() const;
	void setKnown();

	// Java (:80-99): the global handler's lifecycle and save block.
	static void initGems();
	static void clearGems();
	static void save(spd::Bundle& bundle);
	static void saveSelectively(spd::Bundle& bundle,
	                            const spd::ArrayList<spd::Ref<Item>>& items);
	static void restore(spd::Bundle& bundle);

	// Java (:280-289): the handler queries.
	static spd::HashSet<ItemStatusKey> getKnown();
	static spd::HashSet<ItemStatusKey> getUnknown();
	static bool allKnown();

	// Java (:171-179).
	spd::String name() override;
	spd::String desc() override;

	// Java (:181-209).
	spd::String info() override;

	// Java (:211-225): the description hooks. Empty = Java's null.
	virtual spd::String statsInfo();
	virtual spd::String upgradeStat1(int32_t level);
	virtual spd::String upgradeStat2(int32_t level);
	virtual spd::String upgradeStat3(int32_t level);

	// Java (:227-236).
	Item& upgrade() override;

	// Java (:238-248).
	bool isIdentified() override;
	Item& identify(bool byHero) override;
	// C++ hides the base overload of the same name; Java keeps both.
	using KindofMisc::identify;

	// Java (:250-256).
	void setIDReady();
	bool readyToIdentify();

	// Java (:258-278).
	Item& random() override;

	// Java (:292-309).
	int value() override;

	// Java (:311-313): protected RingBuff buff(). The ring-glyph SEAM: the
	// base returns null exactly like Java's default, and a generated ring
	// inherits it (documented in its header).
	virtual spd::Ref<RingBuff> buff();

	// Java (:317-327).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// Java (:329-346).
	void onHeroGainExp(float levelPercent,
	                   actors::hero::Hero* hero) override;

	// Java (:348-355).
	int buffedLvl() override;

	// Java (:357-371) / (:373-386). `ringBuffClassName` is the JVM binary name
	// of the RingBuff subclass (Java's Class parameter).
	static int getBonus(actors::Char& target, const char* ringBuffClassName);
	static int getBuffedBonus(actors::Char& target,
	                          const char* ringBuffClassName);

	// Java (:388-395) / (:397-404).
	int soloBonus();
	int soloBuffedBonus();

	// Java (:406-416) / (:418-428).
	int combinedBonus(actors::hero::Hero& hero);
	int combinedBuffedBonus(actors::hero::Hero& hero);

	// -fno-rtti seams (see Item.h).
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

protected:
	// Java (:52): protected Buff buff;
	spd::Ref<RingBuff> buff_;
	// Java (:53): protected Class<? extends RingBuff> buffClass; -- a Class is
	// its JVM binary name in this port.
	const char* buffClassName = nullptr;

	// Java (:74): private String gem;
	spd::String gem;
	// Java (:77): private float levelsToID = 1;
	float levelsToID = 1.0f;

	// Java (:109): protected boolean anonymous = false;
	bool anonymous = false;
};

// Java (:430-458). Out of line so Ring is complete when RingBuff's bodies
// name it. The Java inner class has an implicit reference to its Ring; C++
// has none, so it is an explicit pointer (`ring_`), set by Ring::activate.
class Ring::RingBuff : public actors::buffs::Buff {
public:
	Ring* ring_ = nullptr;

	bool attachTo(actors::Char& target) override;
	bool act() override;

	// Java (:450-456).
	int level();
	int buffedLvl();

	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;
};

}  // namespace rings
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
