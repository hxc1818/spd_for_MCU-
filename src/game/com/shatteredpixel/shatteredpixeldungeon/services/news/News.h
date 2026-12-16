// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.news.News
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/news/News.java
//
// WHAT THIS IS: the news front end. It owns the platform seam (`service`), the
// one-hour re-check cache and the last fetched article list. The list is
// nullable in Java (null means "never fetched / fetch failed", empty means
// "fetched, nothing there"), so it is a std::optional here.
//
// PORT NOTES
//   * The Gdx.app Android-version check that can disable HTTPS is gone: this
//     seam has no platform-version query, so checkForNews always asks for
//     HTTPS.
//   * parseArticleIcon(NewsArticle) is ported now that Icons/ItemSprite/Image
//     exist: "ICON: <name>" is resolved through a name table (no RTTI for
//     Icons.valueOf), "ITEM: <int>" builds an ItemSprite, and the filename-based
//     format falls back to the news icon because the port has no asset
//     file-name lookup.
//   * parseArticleDate formats in UTC rather than Java's default time zone, so
//     the string is deterministic across hosts.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "compat/compat.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsArticle.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsService.h"

namespace spd {

namespace game {
namespace com {
namespace watabou {
namespace noosa {
class Image;
}  // namespace noosa
}  // namespace watabou
}  // namespace com
}  // namespace game

namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace news {

class News {
public:
	// Java: public static NewsService service;
	inline static NewsService* service = nullptr;

	static bool supportsNews();

	// Java: private static final long CHECK_DELAY = 1000*60*60; //1 hour
	// Exposed publicly so tests can reason about the cache window.
	static constexpr int64_t CHECK_DELAY = 1000LL * 60 * 60;

	// Time source for the CHECK_DELAY cache. The default reads the HAL's
	// monotonic millisecond clock (hal_time_ms); tests install a fake so the
	// one-hour window can be exercised without sleeping. Passing nullptr
	// restores the default.
	using Clock = int64_t (*)();
	static void setClockForTesting(Clock clock);

	static void checkForNews();

	static bool articlesAvailable();
	static std::vector<NewsArticle> articles();
	static int32_t unreadArticles(int64_t lastRead);
	static void clearArticles();

	static std::string parseArticleDate(const NewsArticle& article);

	// Java: public static Image parseArticleIcon( NewsArticle article )
	// (:99-121).
	static spd::Ref<watabou::noosa::Image> parseArticleIcon(
	    const NewsArticle& article);

private:
	// Java's anonymous NewsResultCallback in checkForNews().
	class NewsCallback : public NewsService::NewsResultCallback {
	public:
		void onArticlesFound(std::vector<NewsArticle> articles) override;
		void onConnectionFailed() override;
	};

	// One shared instance is enough: every field it touches is static.
	static NewsCallback& callback();

	static Clock clock_;

	// Java: private static Date lastCheck = null;
	static std::optional<int64_t> lastCheck;

	// Java: private static ArrayList<NewsArticle> articles; (nullable)
	static std::optional<std::vector<NewsArticle>> articles_;
};

}  // namespace news
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
