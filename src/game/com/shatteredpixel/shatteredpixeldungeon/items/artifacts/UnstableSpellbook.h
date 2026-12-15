// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// UnstableSpellbook (SPN v4.0.3), HEADLESS CORE.
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/items/
//   artifacts/UnstableSpellbook.java (416 lines)
// on the minimal Artifact base (Artifact.h).
//
// PORTED:
//   * the instance initializer (:67-77): levelCap 10, charge = chargeCap =
//     (int)(level*0.6)+2, READ default action, then setupScrolls() (:90-104):
//     every SCROLL category class with a positive default probability is
//     drawn once through Random.chances (the deck order is Java's), and
//     ScrollOfTransmutation is removed;
//   * actions() (:106-116) and execute(READ/ADD) (:118-138): the blindness/
//     equip/charge/curse gates, with the item selector guarded (see below);
//   * doReadEffect() (:140-203): the charge spend, the scroll roll loop
//     (half frequency for Identify/RemoveCurse/MagicMapping, no
//     Transmutation), anonymize/talentChance/curItem/curUser, the
//     ExploitHandler attach and the read dispatch. The WndOptions itself is
//     UI; its callback is onSelectReadOption();
//   * checkForArtifactProc() (:205-220) for the AOE scrolls and Rage;
//   * ExploitHandler (:223-256): VFX priority, the act() that forces the
//     pending scroll to be read, the "scroll" Bundle key;
//   * passiveBuff() (:258-261), charge() (:263-276), upgrade() (:278-288),
//     resetForTrinity() (:290-297), desc() (:299-321);
//   * the Bundle pair (:323-340) with Java's exact "scrolls" key;
//   * bookRecharge::act() (:342-370): the 1/(120 - (cap-charge)*5) curve,
//     the recharge multiplier, the rollover and the TICK;
//   * the WndBag.ItemSelector decisions (:372-415) as textPrompt()/
//     preferredBag()/itemSelectable()/onSelectScroll().
//
// REFUSALS AND REPRESENTABLE REDUCTIONS (each guarded, never silently
// dropped):
//   * isEquipped(hero) is KindofMisc's, which refuses when the ARTIFACT slot is
//     non-null; tests place the book in the misc slot.
//   * WndBag/WndOptions/GameScene.selectItem/show are UI: execute(ADD) and
//     doReadEffect()'s menu branch refuse when a GameScene exists; headless
//     they leave the ExploitHandler attached for onSelectReadOption().
//   * Game.runOnRenderThread: headless the callback runs synchronously
//     (ExploitHandler::act), the MasterThievesArmband callback rule.
//   * Scroll.execute() still refuses whenever ANY bookRecharge is attached
//     (Scroll.cpp's stub predates this class); doReadEffect's direct
//     scroll.doRead() calls do not go through it.
//   * hero.sprite.operate()/emitter(), Sample audio and GLog lines are UI/
//     audio work, each skipped with a comment; Catalog.countUse() is
//     statistics.
//   * ExoticScroll IS ported (the generated exotic scrolls too), so the
//     exotic conversion is real where its registry entry is linked;
//     ScrollHolder, Bag and Generator ARE ported.
//   - Regeneration IS ported, so bookRecharge::act calls the real regenOn().
//   * `scrolls` is a Java field of type ArrayList<Class>. The port stores the
//     registry Class pointers, and Messages.get(Class, "name") is reproduced
//     by a MessageClass chain whose head is the stored binary name and whose
//     tail is Scroll's (every concrete scroll defines its own "name" key, so
//     the tail is never consulted for that lookup).
//
// FIELD NAME MAP:
//   Java field          C++ field          reason
//   ArrayList<Class> scrolls   scrolls_   a member named `scrolls` would hide
//                                          the items::scrolls namespace used
//                                          by this class's Scroll parameters
//   Buff activeBuff     activeBuff_        inherited from Artifact (Artifact.h)
//   int charge          charge_            inherited from Artifact (Artifact.h)
#pragma once

#include <cstdint>

#include "compat/Bundle.h"
#include "compat/compat.h"
#include "compat/java_list.h"
#include "compat/java_string.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/Artifact.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {

namespace scrolls {
class Scroll;
}  // namespace scrolls

namespace artifacts {

// Java: public class UnstableSpellbook extends Artifact (:65).
class UnstableSpellbook : public Artifact {
public:
	// Java (:79-80).
	static constexpr const char* AC_READ = "READ";
	static constexpr const char* AC_ADD = "ADD";

	UnstableSpellbook();
	~UnstableSpellbook() override = default;

	// Java (:223-256) / (:342-370). Declared first so the members below name
	// the nested types; defined after the class.
	class ExploitHandler;
	class bookRecharge;

	// Java (:106-116).
	spd::ArrayList<spd::String> actions(actors::hero::Hero* hero) override;

	// Java (:118-138).
	void execute(actors::hero::Hero* hero, const spd::String& action) override;

	// Java (:140-203). Public in Java.
	void doReadEffect(actors::hero::Hero* hero);

	// The WndOptions callback (:172-189), without the unported window.
	// `handler` is the ExploitHandler attached by doReadEffect(); index 0
	// reads the regular scroll, index 1 the exotic counterpart.
	void onSelectReadOption(ExploitHandler& handler, int32_t index);

	// Java (:290-297). Artifact.resetForTrinity is not declared by
	// Artifact.h; its exact body is inlined in the .cpp.
	void resetForTrinity(int32_t visibleLevel);

	// Java (:258-261).
	spd::Ref<ArtifactBuff> passiveBuff() override;

	// Java (:263-276).
	void charge(actors::hero::Hero* target, float amount) override;

	// Java (:278-288).
	Item& upgrade() override;

	// Java (:299-321).
	spd::String desc() override;

	// Java (:323-340).
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	// The WndBag.ItemSelector decisions (:372-415), without the unported
	// window. onSelectScroll() is Java's onSelect(Item) body.
	spd::String textPrompt();
	const char* preferredBag();
	bool itemSelectable(Item& item);
	void onSelectScroll(Item* item);

	// -fno-rtti seams (see Item.h).
	const char* javaClassName() const override;
	static const messages::MessageClass* staticMessageClass();
	const messages::MessageClass* messageClass() const override;
	bool isInstanceOf(const char* javaClassName) const override;

private:
	// Java (:90-104), called from the constructor and resetForTrinity().
	void setupScrolls();

	// Java (:205-220), private in Java.
	void checkForArtifactProc(actors::hero::Hero* user,
	                          scrolls::Scroll& scroll);

	// Java (:82): private final ArrayList<Class> scrolls = new ArrayList<>();
	// Renamed, see FIELD NAME MAP.
	spd::ArrayList<const spd::Class*> scrolls_;
};

// Java (:223-256), out of line: a STATIC nested Buff, so it needs no outer
// pointer.
class UnstableSpellbook::ExploitHandler : public actors::buffs::Buff {
public:
	// Java's instance initializer (:224): { actPriority = VFX_PRIO; }
	ExploitHandler();

	// Java (:226): public Scroll scroll; -- a Ref because Scroll is an Item.
	spd::Ref<scrolls::Scroll> scroll_;

	// Java (:228-243). Game.runOnRenderThread's callback runs synchronously
	// here.
	bool act() override;

	// Java (:245-249): the "scroll" key.
	void storeInBundle(spd::Bundle& bundle) const override;
	void restoreFromBundle(spd::Bundle& bundle) override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

// Java (:342-370), out of line. The Java inner class has an implicit outer
// reference; the port keeps it explicitly (`book_`), set by
// UnstableSpellbook::passiveBuff().
class UnstableSpellbook::bookRecharge : public Artifact::ArtifactBuff {
public:
	UnstableSpellbook* book_ = nullptr;

	// Java (:344-368).
	bool act() override;

	const char* javaClassName() const override;
	bool isInstanceOf(const char* javaClassName) const override;
	const messages::MessageClass* messageClass() const override;
};

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
