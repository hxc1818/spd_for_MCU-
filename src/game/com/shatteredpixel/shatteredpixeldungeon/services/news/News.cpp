// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.news.News
// (SPN v4.0.3). See News.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/sprites/ItemSprite.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/ui/Icons.h"
#include "game/com/watabou/noosa/Image.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace news {

namespace {

using ui::Icons;

// Java resolves "ICON: <name>" with Icons.valueOf(name), a reflective lookup
// of the enum constant. C++ has no RTTI/reflection, so the names are listed
// here in Icons.h declaration order. An unknown name falls back to NEWS, which
// is what Java's catch does for the IllegalArgumentException valueOf throws.
struct IconName {
	const char* name;
	ui::Icons icon;
};

const IconName kIconNames[] = {
	{"ENTER", Icons::ENTER},
	{"GOLD", Icons::GOLD},
	{"RANKINGS", Icons::RANKINGS},
	{"BADGES", Icons::BADGES},
	{"NEWS", Icons::NEWS},
	{"CHANGES", Icons::CHANGES},
	{"PREFS", Icons::PREFS},
	{"SHPX", Icons::SHPX},
	{"JOURNAL", Icons::JOURNAL},
	{"EXIT", Icons::EXIT},
	{"DISPLAY", Icons::DISPLAY},
	{"DISPLAY_LAND", Icons::DISPLAY_LAND},
	{"DISPLAY_PORT", Icons::DISPLAY_PORT},
	{"DATA", Icons::DATA},
	{"AUDIO", Icons::AUDIO},
	{"LANGS", Icons::LANGS},
	{"CONTROLLER", Icons::CONTROLLER},
	{"KEYBOARD", Icons::KEYBOARD},
	{"STATS", Icons::STATS},
	{"CHALLENGE_GREY", Icons::CHALLENGE_GREY},
	{"SCROLL_GREY", Icons::SCROLL_GREY},
	{"SEED", Icons::SEED},
	{"LEFTARROW", Icons::LEFTARROW},
	{"RIGHTARROW", Icons::RIGHTARROW},
	{"CALENDAR", Icons::CALENDAR},
	{"CHEVRON", Icons::CHEVRON},
	{"SHUFFLE", Icons::SHUFFLE},
	{"TARGET", Icons::TARGET},
	{"INFO", Icons::INFO},
	{"WARNING", Icons::WARNING},
	{"UNCHECKED", Icons::UNCHECKED},
	{"CHECKED", Icons::CHECKED},
	{"CLOSE", Icons::CLOSE},
	{"PLUS", Icons::PLUS},
	{"REPEAT", Icons::REPEAT},
	{"ARROW", Icons::ARROW},
	{"CHALLENGE_COLOR", Icons::CHALLENGE_COLOR},
	{"SCROLL_COLOR", Icons::SCROLL_COLOR},
	{"COPY", Icons::COPY},
	{"PASTE", Icons::PASTE},
	{"BACKPACK_LRG", Icons::BACKPACK_LRG},
	{"TALENT", Icons::TALENT},
	{"MAGNIFY", Icons::MAGNIFY},
	{"SNAKE", Icons::SNAKE},
	{"BUFFS", Icons::BUFFS},
	{"CATALOG", Icons::CATALOG},
	{"ALCHEMY", Icons::ALCHEMY},
	{"GRASS", Icons::GRASS},
	{"STAIRS", Icons::STAIRS},
	{"STAIRS_CHASM", Icons::STAIRS_CHASM},
	{"STAIRS_WATER", Icons::STAIRS_WATER},
	{"STAIRS_GRASS", Icons::STAIRS_GRASS},
	{"STAIRS_DARK", Icons::STAIRS_DARK},
	{"STAIRS_LARGE", Icons::STAIRS_LARGE},
	{"STAIRS_TRAPS", Icons::STAIRS_TRAPS},
	{"STAIRS_SECRETS", Icons::STAIRS_SECRETS},
	{"WELL_HEALTH", Icons::WELL_HEALTH},
	{"WELL_AWARENESS", Icons::WELL_AWARENESS},
	{"SACRIFICE_ALTAR", Icons::SACRIFICE_ALTAR},
	{"DISTANT_WELL", Icons::DISTANT_WELL},
	{"SKULL", Icons::SKULL},
	{"BUSY", Icons::BUSY},
	{"COMPASS", Icons::COMPASS},
	{"SLEEP", Icons::SLEEP},
	{"ALERT", Icons::ALERT},
	{"LOST", Icons::LOST},
	{"INVESTIGATE", Icons::INVESTIGATE},
	{"DEPTH", Icons::DEPTH},
	{"DEPTH_CHASM", Icons::DEPTH_CHASM},
	{"DEPTH_WATER", Icons::DEPTH_WATER},
	{"DEPTH_GRASS", Icons::DEPTH_GRASS},
	{"DEPTH_DARK", Icons::DEPTH_DARK},
	{"DEPTH_LARGE", Icons::DEPTH_LARGE},
	{"DEPTH_TRAPS", Icons::DEPTH_TRAPS},
	{"DEPTH_SECRETS", Icons::DEPTH_SECRETS},
	{"CHAL_COUNT", Icons::CHAL_COUNT},
	{"COIN_SML", Icons::COIN_SML},
	{"ENERGY_SML", Icons::ENERGY_SML},
	{"BACKPACK", Icons::BACKPACK},
	{"SEED_POUCH", Icons::SEED_POUCH},
	{"SCROLL_HOLDER", Icons::SCROLL_HOLDER},
	{"WAND_HOLSTER", Icons::WAND_HOLSTER},
	{"POTION_BANDOLIER", Icons::POTION_BANDOLIER},
	{"LIBGDX", Icons::LIBGDX},
	{"ALEKS", Icons::ALEKS},
	{"WATA", Icons::WATA},
	{"PUMPKINVOLT", Icons::PUMPKINVOLT},
	{"CELESTI", Icons::CELESTI},
	{"LUMINE", Icons::LUMINE},
	{"CUBE_CODE", Icons::CUBE_CODE},
	{"PURIGRO", Icons::PURIGRO},
	{"ARCNOR", Icons::ARCNOR},
	{"ALASTAIR", Icons::ALASTAIR},
};

ui::Icons iconFromName(const std::string& name) {
	for (const IconName& entry : kIconNames) {
		if (name == entry.name) return entry.icon;
	}
	return ui::Icons::NEWS;
}

// Default time source: the HAL's monotonic millisecond clock. Java uses
// new Date().getTime() (wall-clock epoch ms); only differences matter for the
// CHECK_DELAY cache, so monotonic time is equivalent and immune to clock
// changes.
int64_t halClock() {
	return static_cast<int64_t>(hal_time_ms());
}

}  // namespace

News::Clock News::clock_ = &halClock;

std::optional<int64_t> News::lastCheck = std::nullopt;
std::optional<std::vector<NewsArticle>> News::articles_ = std::nullopt;

void News::setClockForTesting(Clock clock) {
	clock_ = clock ? clock : &halClock;
}

// Java: supportsNews() (:41-43).
bool News::supportsNews() {
	return service != nullptr;
}

News::NewsCallback& News::callback() {
	static NewsCallback instance;
	return instance;
}

// Java: checkForNews() (:48-70).
void News::checkForNews() {
	if (!supportsNews()) return;

	const int64_t now = clock_();
	if (lastCheck.has_value() && (now - *lastCheck) < CHECK_DELAY) return;

	// Java disables HTTPS on Android versions below 5.0 (no TLSv1.2). There is
	// no platform-version query at this seam, so HTTPS is always requested.
	const bool useHTTPS = true;

	service->checkForArticles(!SPDSettings::WiFi(), useHTTPS, &callback());
}

// Java: onArticlesFound(ArrayList<NewsArticle>) (:58-61).
void News::NewsCallback::onArticlesFound(std::vector<NewsArticle> articles) {
	News::lastCheck = News::clock_();
	News::articles_ = std::move(articles);
}

// Java: onConnectionFailed() (:63-67).
void News::NewsCallback::onConnectionFailed() {
	News::lastCheck = std::nullopt;
	News::articles_ = std::nullopt;
}

// Java: articlesAvailable() (:74-76).
bool News::articlesAvailable() {
	return articles_.has_value() && !articles_->empty();
}

// Java: articles() (:78-80). Returns a copy, as `new ArrayList<>(articles)`.
std::vector<NewsArticle> News::articles() {
	if (!articles_.has_value()) {
		// Java throws NullPointerException here. Callers gate on
		// articlesAvailable(); the no-exceptions port returns an empty list
		// rather than aborting.
		return std::vector<NewsArticle>();
	}
	return *articles_;
}

// Java: unreadArticles(Date lastRead) (:82-90). Date.after() is a strict
// greater-than on the millisecond value.
int32_t News::unreadArticles(int64_t lastRead) {
	int32_t unread = 0;
	if (articles_.has_value()) {
		for (const NewsArticle& article : *articles_) {
			if (article.date > lastRead) unread++;
		}
	}
	return unread;
}

// Java: clearArticles() (:92-95).
void News::clearArticles() {
	articles_ = std::nullopt;
	lastCheck = std::nullopt;
}

// Java: public static Image parseArticleIcon( NewsArticle article ) (:99-121).
//
// The third Java format ("<asset filename>, <left>, <top>, <width>, <height>")
// loads a texture by file name; the port's assets are procedural textures with
// no file-name lookup, so that branch returns the news icon exactly like
// Java's catch-all.
spd::Ref<watabou::noosa::Image> News::parseArticleIcon(
    const NewsArticle& article) {
	const std::string& icon = article.icon;

	if (icon.rfind("ICON: ", 0) == 0) {
		// Java: Icons.valueOf(article.icon.replace("ICON: ", "")).
		return ui::get(iconFromName(icon.substr(6)));
	} else if (icon.rfind("ITEM: ", 0) == 0) {
		// Java: new ItemSprite(Integer.parseInt(...)).
		const std::string number = icon.substr(6);
		char* end = nullptr;
		const long value = std::strtol(number.c_str(), &end, 10);
		if (end == number.c_str() || *end != '\0') {
			return ui::get(ui::Icons::NEWS);
		}
		return spd::makeRef<sprites::ItemSprite>(static_cast<int>(value));
	}

	return ui::get(ui::Icons::NEWS);
}

// Java: parseArticleDate(NewsArticle) (:125-131).
//
// Java builds a GregorianCalendar in the DEFAULT time zone. The port formats
// in UTC instead so the same article date prints identically on every host
// (a port-only deviation, documented here).
std::string News::parseArticleDate(const NewsArticle& article) {
	const std::time_t seconds = static_cast<std::time_t>(article.date / 1000);
	const std::tm* utc = std::gmtime(&seconds);
	if (utc == nullptr) return std::string();

	char buf[32];
	std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
	              utc->tm_year + 1900, utc->tm_mon + 1, utc->tm_mday);
	return std::string(buf);
}

}  // namespace news
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
