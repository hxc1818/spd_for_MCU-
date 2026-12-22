// SPD-MCU -- port of com.shatteredpixel.shatteredpixeldungeon.items.artifacts.
// UnstableSpellbook (SPN v4.0.3), implementation. UnstableSpellbook.h owns the
// port's scope, its refusals and its reductions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/artifacts/UnstableSpellbook.h"

#include <cstring>
#include <limits>
#include <vector>

#include "compat/java_math.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Assets.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/Dungeon.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Actor.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/Char.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Blindness.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Buff.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/buffs/Regeneration.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Hero.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/HeroSubClass.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/Talent.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/hero/spells/GuidingLight.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/actors/mobs/Mob.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/effects/particles/ElmoParticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/Generator.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/Scroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/items/scrolls/exotic/ExoticScroll.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/journal/Catalog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/levels/Level.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/messages/Messages.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/scenes/GameScene.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/CharSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSpriteSheet.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/utils/GLog.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndBag.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/windows/WndOptions.h"
#include "game/com/watabou/noosa/audio/Sample.h"
#include "game/com/watabou/utils/Random.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace items {
namespace artifacts {

using items::scrolls::Scroll;

namespace {

const char* const kName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook";
const char* const kExploitHandlerName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$ExploitHandler";
const char* const kBookRechargeName =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$bookRecharge";

// Classes the ported bodies name. ExoticScroll and the scroll family ARE
// ported; MagicImmune is queried by dotted name like every other artifact.
const char* const kMagicImmune =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.MagicImmune";
const char* const kBlindness =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";
const char* const kScroll =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.Scroll";
const char* const kScrollHolder =
	"com.shatteredpixel.shatteredpixeldungeon.items.bags.ScrollHolder";
const char* const kExploitHandler =
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$ExploitHandler";

// Concrete scrolls compared by name in doReadEffect()/checkForArtifactProc().
const char* const kScrollOfIdentify =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfIdentify";
const char* const kScrollOfRemoveCurse =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRemoveCurse";
const char* const kScrollOfMagicMapping =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfMagicMapping";
const char* const kScrollOfTransmutation =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfTransmutation";
const char* const kScrollOfLullaby =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfLullaby";
const char* const kScrollOfRetribution =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls."
	"ScrollOfRetribution";
const char* const kScrollOfTerror =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfTerror";
const char* const kScrollOfRage =
	"com.shatteredpixel.shatteredpixeldungeon.items.scrolls.ScrollOfRage";
const char* const kSearingLightCooldown =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.Talent$"
	"SearingLightCooldown";
const char* const kIlluminated =
	"com.shatteredpixel.shatteredpixeldungeon.actors.hero.spells."
	"GuidingLight$Illuminated";
const char* const kBlindnessName =
	"com.shatteredpixel.shatteredpixeldungeon.actors.buffs.Blindness";

// Java (:323): private static final String SCROLLS = "scrolls";
const char* const SCROLLS = "scrolls";

// Java (:248): bundle.put("scroll", scroll); (:254) bundle.get("scroll").
const char* const SCROLL = "scroll";

// Java's Class literals always resolve; the port's equivalent is a registry
// entry, so a missing one is a link-wiring bug and refuses loudly (the
// SpecialRoom rule).
const spd::Class* requireScrollClass(const char* javaName) {
	const spd::Class* const cls = spd::findClass(javaName);
	if (cls == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook: scroll class %s is not in the save registry",
			javaName);
	}
	return cls;
}

// Java: Messages.get(Class, "name"). C++ has no Class metadata, so the chain
// is built with the stored binary name as its head and Scroll's chain as its
// tail. Every concrete scroll defines its own "name" translation, so the tail
// is never consulted for this lookup.
spd::String scrollName(const spd::Class& cls) {
	const messages::MessageClass chain{
		cls.name, items::scrolls::Scroll::staticMessageClass()};
	return messages::Messages::get(&chain, "name");
}

// Artifact.artifactProc(Char, int, int) (Artifact.java:158-180). The ported
// Artifact base does not carry it, so this is an exact file-local copy:
// GuidingLight$Illuminated and Talent$SearingLightCooldown are ported, so
// every branch runs for real.
void artifactProc(actors::Char& target, int32_t artifLevel,
                  int32_t chargesUsed) {
	(void)artifLevel;
	(void)chargesUsed;

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"artifactProc: Dungeon.hero is null (Java NPE'd at "
			"Dungeon.hero.subClass, Artifact.java:159)");
	}

	if (Dungeon::hero->subClass == actors::hero::HeroSubClass::PRIEST &&
	    target.buff(kIlluminated) != nullptr) {
		target.buff(kIlluminated)->detach();
		target.damage(
			5 + Dungeon::hero->lvl,
			actors::Char::DamageSource(
				actors::hero::spells::GuidingLight::INSTANCE.messageClass()
					->name));
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SEARING_LIGHT) &&
	    Dungeon::hero->buff(kSearingLightCooldown) == nullptr) {
		actors::buffs::Buff::affect<
			actors::hero::spells::GuidingLight::Illuminated>(
			target.shared_from_this(), kIlluminated);
		actors::buffs::Buff::affect<
			actors::hero::talent::SearingLightCooldown>(
			Dungeon::hero->shared_from_this(), kSearingLightCooldown, 20.0f);
	}

	if (target.alignment != actors::Char::Alignment::ALLY &&
	    Dungeon::hero->heroClass != actors::hero::HeroClass::CLERIC &&
	    Dungeon::hero->hasTalent(actors::hero::Talent::SUNRAY)) {
		// 15/25% chance
		if (com::watabou::utils::Random::Int(20) <
		    1 + 2 * Dungeon::hero->pointsInTalent(
		            actors::hero::Talent::SUNRAY)) {
			actors::buffs::Buff::prolong<actors::buffs::Blindness>(
				target.shared_from_this(), kBlindnessName, 4.0f);
		}
	}
}

// Java's anonymous WndBag.ItemSelector (:372-415). Kept as a named local
// class because C++ has no anonymous subclasses.
class BookItemSelector : public windows::WndBag::ItemSelector {
public:
	explicit BookItemSelector(spd::Ref<UnstableSpellbook> book)
	    : book_(std::move(book)) {}

	std::string textPrompt() override { return book_->textPrompt().c_str(); }

	const spd::Class* preferredBag() override {
		return spd::findClass(kScrollHolder);
	}

	bool itemSelectable(spd::Ref<items::Item> item) override {
		return item != nullptr && book_->itemSelectable(*item);
	}

	void onSelect(spd::Ref<items::Item> item) override {
		book_->onSelectScroll(item.get());
	}

private:
	spd::Ref<UnstableSpellbook> book_;
};

// Java's anonymous WndOptions in doReadEffect() (:166-195). Kept as a named
// local class because C++ has no anonymous subclasses.
class ReadOptions : public windows::WndOptions {
public:
	ReadOptions(spd::Ref<UnstableSpellbook> book,
	            spd::Ref<UnstableSpellbook::ExploitHandler> handler,
	            const spd::String& scrollName, const spd::String& exoticName)
	    : WndOptions(
	          spd::makeRef<sprites::ItemSprite>(
	              sprites::ItemSpriteSheet::ARTIFACT_SPELLBOOK),
	          messages::Messages::get(book->messageClass(), "prompt").str(),
	          messages::Messages::get(book->messageClass(), "read_empowered")
	              .str(),
	          {scrollName.str(), exoticName.str()}),
	      book_(std::move(book)), handler_(std::move(handler)) {}

	// Java (:191-194): onBackPressed() { //do nothing }.
	void onBackPressed() override {}

protected:
	void onSelect(int index) override {
		WndOptions::onSelect(index);
		book_->onSelectReadOption(*handler_, index);
	}

private:
	spd::Ref<UnstableSpellbook> book_;
	spd::Ref<UnstableSpellbook::ExploitHandler> handler_;
};

}  // namespace

// Java (:67-88).
UnstableSpellbook::UnstableSpellbook() {
	// image = ItemSpriteSheet.ARTIFACT_SPELLBOOK -- an asset id, omitted.

	levelCap = 10;

	charge_ = spd::Math::toInt(static_cast<float>(level()) * 0.6f) + 2;
	partialCharge = 0.0f;
	chargeCap = spd::Math::toInt(static_cast<float>(level()) * 0.6f) + 2;

	defaultAction_ = spd::String(AC_READ);

	setupScrolls();
}

// Java (:90-104).
void UnstableSpellbook::setupScrolls() {
	scrolls_.clear();

	const Generator::CategoryInfo& category =
		Generator::info(Generator::Category::SCROLL);
	const std::vector<const char*>& scrollClasses = category.classes;
	std::vector<float> probs = category.defaultProbsTotal;  // deep copy

	int32_t i = com::watabou::utils::Random::chances(probs);

	while (i != -1) {
		if (i < 0 ||
		    static_cast<size_t>(i) >= scrollClasses.size()) {
			spd::throwJavaException(
				"ArrayIndexOutOfBoundsException",
				"UnstableSpellbook::setupScrolls: index %d outside the "
				"SCROLL class table (%d)",
				i, static_cast<int>(scrollClasses.size()));
		}
		scrolls_.add(
			requireScrollClass(scrollClasses[static_cast<size_t>(i)]));
		probs[static_cast<size_t>(i)] = 0.0f;

		i = com::watabou::utils::Random::chances(probs);
	}
	scrolls_.remove(requireScrollClass(kScrollOfTransmutation));
}

// ---------------------------------------------------------------------------
// Actions (:106-138).
// ---------------------------------------------------------------------------

// Java (:106-116).
spd::ArrayList<spd::String> UnstableSpellbook::actions(
	actors::hero::Hero* hero) {
	spd::ArrayList<spd::String> actions = EquipableItem::actions(hero);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::actions: hero is null (Java NPE'd at "
			"isEquipped(hero), UnstableSpellbook.java:109)");
	}

	if (isEquipped(hero) && charge_ > 0 && !cursed &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_READ));
	}
	if (isEquipped(hero) && level() < levelCap && !cursed &&
	    hero->buff(kMagicImmune) == nullptr) {
		actions.add(spd::String(AC_ADD));
	}
	return actions;
}

// Java (:118-138). super.execute is EquipableItem's.
void UnstableSpellbook::execute(actors::hero::Hero* hero,
                                const spd::String& action) {
	EquipableItem::execute(hero, action);

	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::execute: hero is null (Java NPE'd at "
			"hero.buff, UnstableSpellbook.java:123)");
	}
	if (hero->buff(kMagicImmune) != nullptr) return;

	if (action.equals(AC_READ)) {
		if (hero->buff(kBlindness) != nullptr) {
			// Java (:127): GLog.w(Messages.get(this, "blinded")).
			utils::GLog::w(messages::Messages::get(messageClass(), "blinded"));
		} else if (!isEquipped(hero)) {
			// Java (:128): GLog.i(Messages.get(Artifact.class, "need_to_equip")).
			utils::GLog::i(messages::Messages::get(
				Artifact::staticMessageClass(), "need_to_equip"));
		} else if (charge_ <= 0) {
			// Java (:129): GLog.i(Messages.get(this, "no_charge")).
			utils::GLog::i(
				messages::Messages::get(messageClass(), "no_charge"));
		} else if (cursed) {
			// Java (:130): GLog.i(Messages.get(this, "cursed")).
			utils::GLog::i(messages::Messages::get(messageClass(), "cursed"));
		} else {
			doReadEffect(hero);
		}
	} else if (action.equals(AC_ADD)) {
		// Java (:136): GameScene.selectItem(itemSelector).
		scenes::GameScene::selectItem(spd::makeRef<BookItemSelector>(
			std::static_pointer_cast<UnstableSpellbook>(selfRef())));
	}
}

// Java (:140-203).
void UnstableSpellbook::doReadEffect(actors::hero::Hero* hero) {
	if (hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::doReadEffect: hero is null (Java NPE'd at "
			"hero, UnstableSpellbook.java:141)");
	}

	charge_--;

	spd::Ref<Scroll> scroll;
	do {
		const spd::Ref<Item> rolled =
			Generator::randomUsingDefaults(Generator::Category::SCROLL);
		// Java's (Scroll) cast: the aliasing Ref keeps the rolled item's
		// ownership while naming the Scroll subobject.
		scroll = spd::Ref<Scroll>(rolled, static_cast<Scroll*>(rolled.get()));
	} while (scroll == nullptr
	         // reduce the frequency of these scrolls by half
	         || ((scroll->isInstanceOf(kScrollOfIdentify) ||
	              scroll->isInstanceOf(kScrollOfRemoveCurse) ||
	              scroll->isInstanceOf(kScrollOfMagicMapping)) &&
	             com::watabou::utils::Random::Int(2) == 0)
	         // cannot roll transmutation
	         || scroll->isInstanceOf(kScrollOfTransmutation));

	scroll->anonymize();
	// spellbook does not trigger on-scroll talents
	scroll->talentChance = 0.0f;
	curItem = scroll;
	curUser = hero;

	const spd::Class* const scrollClass =
		spd::findClass(scroll->javaClassName());

	// if there are charges left and the scroll has been given to the book
	if (charge_ > 0 &&
	    (scrollClass == nullptr || !scrolls_.contains(scrollClass))) {
		const spd::Ref<ExploitHandler> handler =
			actors::buffs::Buff::affect<ExploitHandler>(
				hero->shared_from_this(), kExploitHandler);
		handler->scroll_ = scroll;

		// Java (:166-195): GameScene.show(new WndOptions(...) { onSelect ... }).
		const char* const exoticName =
			items::scrolls::exotic::ExoticScroll::exoticFor(
				scroll->javaClassName());
		if (exoticName == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"UnstableSpellbook::doReadEffect: no exotic mapping for %s "
				"(Java: Messages.get(ExoticScroll.regToExo.get(...), \"name\") "
				"with a null class, UnstableSpellbook.java:170)",
				scroll->javaClassName());
		}
		const messages::MessageClass exoticChain{
			exoticName,
			items::scrolls::exotic::ExoticScroll::staticMessageClass()};
		scenes::GameScene::show(spd::makeRef<ReadOptions>(
			std::static_pointer_cast<UnstableSpellbook>(selfRef()), handler,
			scroll->trueName(), messages::Messages::get(&exoticChain, "name")));
	} else {
		checkForArtifactProc(curUser, *scroll);
		scroll->doRead();
		actors::hero::talent::onArtifactUsed();
	}

	Item::updateQuickslot();
}

// Java (:172-189), the WndOptions callback.
void UnstableSpellbook::onSelectReadOption(ExploitHandler& handler,
                                           int32_t index) {
	const spd::Ref<Scroll> fScroll = handler.scroll_;
	if (fScroll == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::onSelectReadOption: handler.scroll is null "
			"(Java NPE'd at fScroll.getClass, UnstableSpellbook.java:175)");
	}

	handler.detach();
	if (index == 1) {
		const char* const exoticName =
			items::scrolls::exotic::ExoticScroll::exoticFor(
				fScroll->javaClassName());
		if (exoticName == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"UnstableSpellbook::onSelectReadOption: no exotic mapping "
				"for %s (Java: ExoticScroll.regToExo.get returned null and "
				"Reflection.newInstance NPE'd, UnstableSpellbook.java:175)",
				fScroll->javaClassName());
		}
		spd::Bundlable* const raw = spd::newInstance(exoticName);
		if (raw == nullptr) {
			spd::throwJavaException(
				"UnsupportedOperationException",
				"UnstableSpellbook::onSelectReadOption: exotic scroll %s is "
				"not in the registry",
				exoticName);
		}
		const spd::Ref<Scroll> scroll(static_cast<Scroll*>(raw));
		curItem = scroll;
		charge_--;
		scroll->anonymize();
		scroll->talentChance = 0.0f;
		checkForArtifactProc(curUser, *scroll);
		scroll->doRead();
		actors::hero::talent::onArtifactUsed();
	} else {
		checkForArtifactProc(curUser, *fScroll);
		fScroll->doRead();
		actors::hero::talent::onArtifactUsed();
	}
	Item::updateQuickslot();
}

// Java (:205-220), private in Java.
void UnstableSpellbook::checkForArtifactProc(actors::hero::Hero* user,
                                             Scroll& scroll) {
	(void)user;
	if (Dungeon::level == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::checkForArtifactProc: Dungeon.level is null "
			"(Java NPE'd at Dungeon.level.mobs, UnstableSpellbook.java:209)");
	}

	// if the base scroll (exotics all match) is an AOE effect, then also
	// trigger illuminate
	if (scroll.isInstanceOf(kScrollOfLullaby) ||
	    scroll.isInstanceOf(kScrollOfRetribution) ||
	    scroll.isInstanceOf(kScrollOfTerror)) {
		for (const spd::Ref<actors::mobs::Mob>& mob :
		     Dungeon::level->mobs) {
			if (Dungeon::level->heroFOV[static_cast<size_t>(mob->pos)]) {
				artifactProc(*mob, visiblyUpgraded(), 1);
			}
		}
		// except rage, which affects everything even if it isn't visible
	} else if (scroll.isInstanceOf(kScrollOfRage)) {
		for (const spd::Ref<actors::mobs::Mob>& mob :
		     Dungeon::level->mobs) {
			artifactProc(*mob, visiblyUpgraded(), 1);
		}
	}
}

// ---------------------------------------------------------------------------
// Charge, level, description (:258-321).
// ---------------------------------------------------------------------------

// Java (:258-261). The Java inner class captures the outer instance; the port
// sets it explicitly.
spd::Ref<Artifact::ArtifactBuff> UnstableSpellbook::passiveBuff() {
	const spd::Ref<bookRecharge> buff = spd::makeRef<bookRecharge>();
	buff->book_ = this;
	return buff;
}

// Java (:263-276).
void UnstableSpellbook::charge(actors::hero::Hero* target, float amount) {
	if (charge_ < chargeCap && !cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"UnstableSpellbook::charge: target is null (Java NPE'd at "
				"target.buff, UnstableSpellbook.java:265)");
		}
		if (target->buff(kMagicImmune) == nullptr) {
			partialCharge += 0.1f * amount;
			while (partialCharge >= 1.0f) {
				partialCharge -= 1.0f;
				charge_++;
			}
			if (charge_ >= chargeCap) {
				partialCharge = 0.0f;
			}
			Item::updateQuickslot();
		}
	}
}

// Java (:278-288).
Item& UnstableSpellbook::upgrade() {
	chargeCap = spd::Math::toInt(static_cast<float>(level() + 1) * 0.6f) + 2;

	// for artifact transmutation.
	while (!scrolls_.isEmpty() &&
	       scrolls_.size() > (levelCap - 1 - level())) {
		scrolls_.remove(0);
	}

	return Item::upgrade();
}

// Java (:290-297). Artifact.resetForTrinity (Artifact.java:151-156) is not
// declared by this build's Artifact.h, so its exact body runs here.
void UnstableSpellbook::resetForTrinity(int32_t visibleLevel) {
	level(spd::Math::round(
		static_cast<float>(visibleLevel * levelCap) / 10.0f));
	exp = std::numeric_limits<int32_t>::min();  // ensures no levelling
	charge_ = chargeCap;
	cooldown = 0;

	setupScrolls();
	while (!scrolls_.isEmpty() &&
	       scrolls_.size() > (levelCap - 1 - level())) {
		scrolls_.remove(0);
	}
}

// Java (:299-321).
spd::String UnstableSpellbook::desc() {
	spd::String result = Item::desc();

	if (Dungeon::hero == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"UnstableSpellbook::desc: Dungeon.hero is null (Java NPE'd at "
			"isEquipped(Dungeon.hero), UnstableSpellbook.java:303)");
	}

	if (isEquipped(Dungeon::hero.get())) {
		if (cursed) {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(),
			                                 "desc_cursed");
		}

		if (level() < levelCap && scrolls_.size() > 0) {
			result = result + "\n\n" +
			         messages::Messages::get(messageClass(), "desc_index");
			result = result + "\n" + "_" +
			         scrollName(*scrolls_.get(0)) + "_";
			if (scrolls_.size() > 1) {
				result = result + "\n" + "_" +
				         scrollName(*scrolls_.get(1)) + "_";
			}
		}
	}

	if (level() > 0) {
		result = result + "\n\n" +
		         messages::Messages::get(messageClass(), "desc_empowered");
	}

	return result;
}

// ---------------------------------------------------------------------------
// Save (:323-340).
// ---------------------------------------------------------------------------

// Java (:325-329).
void UnstableSpellbook::storeInBundle(spd::Bundle& bundle) const {
	Artifact::storeInBundle(bundle);
	const std::vector<const spd::Class*> values = scrolls_.toArray();
	bundle.putClassArray(SCROLLS, values.empty() ? nullptr : values.data(),
	                     values.size());
}

// Java (:331-340). Item's restore runs the virtual upgrade() first, so the
// scroll list is trimmed for the saved level before it is replaced below.
void UnstableSpellbook::restoreFromBundle(spd::Bundle& bundle) {
	Artifact::restoreFromBundle(bundle);
	scrolls_.clear();
	if (bundle.contains(SCROLLS)) {
		const std::vector<spd::Class*> restored =
			bundle.getClassArray(SCROLLS);
		for (spd::Class* const scroll : restored) {
			if (scroll != nullptr) scrolls_.add(scroll);
		}
	}
}

// ---------------------------------------------------------------------------
// The item selector (:372-415).
// ---------------------------------------------------------------------------

// Java (:374-377).
spd::String UnstableSpellbook::textPrompt() {
	return messages::Messages::get(staticMessageClass(), "prompt");
}

// Java (:379-382).
const char* UnstableSpellbook::preferredBag() {
	return kScrollHolder;
}

// Java (:384-387).
bool UnstableSpellbook::itemSelectable(Item& item) {
	const spd::Class* const itemClass =
		spd::findClass(item.javaClassName());
	return item.isInstanceOf(kScroll) && item.isIdentified() &&
	       itemClass != nullptr && scrolls_.contains(itemClass);
}

// Java (:389-414), the selector's onSelect(Item) body.
void UnstableSpellbook::onSelectScroll(Item* item) {
	if (item != nullptr && item->isInstanceOf(kScroll) &&
	    item->isIdentified()) {
		if (Dungeon::hero == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"UnstableSpellbook::onSelectScroll: Dungeon.hero is null "
				"(Java NPE'd at Dungeon.hero, UnstableSpellbook.java:392)");
		}
		actors::hero::Hero& hero = *Dungeon::hero;
		const spd::Class* const itemClass =
			spd::findClass(item->javaClassName());
		for (int32_t i = 0; (i <= 1 && i < scrolls_.size()); i++) {
			if (itemClass != nullptr && scrolls_.get(i) == itemClass) {
				if (hero.sprite != nullptr) {
					// Java (:395): hero.sprite.operate( hero.pos ).
					hero.sprite->operate(hero.pos);
				}
				hero.busy();
				hero.spend(2.0f);
				// Java (:398): Sample.INSTANCE.play(Assets.Sounds.BURNING).
				watabou::noosa::Sample::instance().play(
					Assets::Sounds::BURNING);
				if (hero.sprite != nullptr) {
					// Java (:399): hero.sprite.emitter().burst(
					// ElmoParticle.FACTORY, 12 ).
					if (watabou::noosa::particles::Emitter* const emitter =
					        hero.sprite->emitter()) {
						emitter->burst(
							effects::particles::ElmoParticle::FACTORY, 12);
					}
				}

				scrolls_.remove(i);
				item->detach(&hero.belongings.backpack);

				upgrade();
				// Java (:405): Catalog.countUse(UnstableSpellbook.class).
				const spd::Class* const bookClass =
					spd::findClass(javaClassName());
				if (bookClass != nullptr) {
					journal::Catalog::countUse(bookClass);
				}
				// Java (:406): GLog.i(Messages.get(UnstableSpellbook.class,
				//                              "infuse_scroll")).
				utils::GLog::i(messages::Messages::get(
					staticMessageClass(), "infuse_scroll"));
				return;
			}
		}
		// Java (:410): GLog.w(Messages.get(UnstableSpellbook.class,
		//                               "unable_scroll")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "unable_scroll"));
	} else if (item != nullptr && item->isInstanceOf(kScroll) &&
	           !item->isIdentified()) {
		// Java (:411-412): GLog.w(Messages.get(UnstableSpellbook.class,
		//                                "unknown_scroll")).
		utils::GLog::w(
			messages::Messages::get(staticMessageClass(), "unknown_scroll"));
	}
}

// ---------------------------------------------------------------------------
// ExploitHandler (:223-256).
// ---------------------------------------------------------------------------

// Java's instance initializer (:224).
UnstableSpellbook::ExploitHandler::ExploitHandler() {
	actPriority_ = Actor::VFX_PRIO;
}

// Java (:228-243). Game.runOnRenderThread(callback) is UI threading; headless
// the callback body runs synchronously (the MasterThievesArmband rule).
bool UnstableSpellbook::ExploitHandler::act() {
	const spd::Ref<ExploitHandler> keepAlive =
		std::static_pointer_cast<ExploitHandler>(shared_from_this());

	UnstableSpellbook::curUser = Dungeon::hero.get();
	UnstableSpellbook::curItem = scroll_;

	if (scroll_ == nullptr) {
		spd::throwJavaException(
			"NullPointerException",
			"ExploitHandler::act: scroll is null (Java NPE'd at "
			"scroll.anonymize, UnstableSpellbook.java:232)");
	}
	scroll_->anonymize();
	scroll_->talentChance = 0.0f;
	scroll_->doRead();
	Item::updateQuickslot();

	detach();
	return true;
}

// Java (:245-249).
void UnstableSpellbook::ExploitHandler::storeInBundle(
	spd::Bundle& bundle) const {
	actors::buffs::Buff::storeInBundle(bundle);
	bundle.putBundlable(SCROLL, scroll_.get());
}

// Java (:251-255).
void UnstableSpellbook::ExploitHandler::restoreFromBundle(
	spd::Bundle& bundle) {
	actors::buffs::Buff::restoreFromBundle(bundle);
	// Java: scroll = (Scroll)bundle.get("scroll"); -- a missing key is null.
	if (bundle.contains(SCROLL)) {
		spd::Bundlable* const raw = bundle.get(SCROLL);
		scroll_ = spd::Ref<Scroll>(static_cast<Scroll*>(raw));
	} else {
		scroll_ = nullptr;
	}
}

// ---------------------------------------------------------------------------
// bookRecharge (:342-370).
// ---------------------------------------------------------------------------

// Java (:344-368).
bool UnstableSpellbook::bookRecharge::act() {
	if (book_ == nullptr) {
		spd::throwJavaException(
			"IllegalStateException",
			"bookRecharge::act on a buff with no UnstableSpellbook owner");
	}

	if (book_->charge_ < book_->chargeCap && !book_->cursed) {
		if (target == nullptr) {
			spd::throwJavaException(
				"NullPointerException",
				"bookRecharge::act: target is null (Java NPE'd at "
				"target.buff, UnstableSpellbook.java:348)");
		}
		if (target->buff(kMagicImmune) == nullptr &&
		    actors::buffs::Regeneration::regenOn()) {
			// 120 turns to charge at full, 80 turns to charge at 0/8
			float chargeGain =
				1.0f / (120.0f -
				        static_cast<float>(book_->chargeCap -
				                           book_->charge_) *
				            5.0f);
			chargeGain *= Artifact::rechargeSpeedMultiplier(*target);
			book_->partialCharge += chargeGain;

			while (book_->partialCharge >= 1.0f) {
				book_->partialCharge -= 1.0f;
				book_->charge_++;

				if (book_->charge_ == book_->chargeCap) {
					book_->partialCharge = 0.0f;
				}
			}
		}
	}

	Item::updateQuickslot();

	spend(TICK);

	return true;
}

// ---------------------------------------------------------------------------
// -fno-rtti / Messages seams.
// ---------------------------------------------------------------------------

const char* UnstableSpellbook::ExploitHandler::javaClassName() const {
	return kExploitHandlerName;
}

bool UnstableSpellbook::ExploitHandler::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kExploitHandlerName) == 0 ||
	       actors::buffs::Buff::isInstanceOf(javaClassName);
}

const messages::MessageClass* UnstableSpellbook::ExploitHandler::messageClass()
	const {
	static const messages::MessageClass kChain{
		kExploitHandlerName, actors::buffs::Buff::messageClass()};
	return &kChain;
}

const char* UnstableSpellbook::bookRecharge::javaClassName() const {
	return kBookRechargeName;
}

bool UnstableSpellbook::bookRecharge::isInstanceOf(
	const char* javaClassName) const {
	return std::strcmp(javaClassName, kBookRechargeName) == 0 ||
	       Artifact::ArtifactBuff::isInstanceOf(javaClassName);
}

const messages::MessageClass* UnstableSpellbook::bookRecharge::messageClass()
	const {
	static const messages::MessageClass kChain{
		kBookRechargeName, Artifact::ArtifactBuff::messageClass()};
	return &kChain;
}

const char* UnstableSpellbook::javaClassName() const {
	return kName;
}

const messages::MessageClass* UnstableSpellbook::staticMessageClass() {
	static const messages::MessageClass kChain{
		kName, Artifact::staticMessageClass()};
	return &kChain;
}

const messages::MessageClass* UnstableSpellbook::messageClass() const {
	return staticMessageClass();
}

bool UnstableSpellbook::isInstanceOf(const char* javaClassName) const {
	return std::strcmp(javaClassName, kName) == 0 ||
	       Artifact::isInstanceOf(javaClassName);
}

// The registry drops its unportedClass() stub for each name when a
// registration exists (tools/gen_class_registry.py).
namespace {

const bool kRegistered = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook",
	UnstableSpellbook);
const bool kRegisteredExploit = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$ExploitHandler",
	UnstableSpellbook::ExploitHandler);
const bool kRegisteredRecharge = SPD_REGISTER_CLASS(
	"com.shatteredpixel.shatteredpixeldungeon.items.artifacts."
	"UnstableSpellbook$bookRecharge",
	UnstableSpellbook::bookRecharge);

}  // namespace

}  // namespace artifacts
}  // namespace items
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
