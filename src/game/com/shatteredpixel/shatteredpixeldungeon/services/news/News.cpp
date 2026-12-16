// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.news.News
// (SPN v4.0.3). See News.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/News.h"

#include <cstdio>
#include <ctime>
#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace news {

namespace {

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
