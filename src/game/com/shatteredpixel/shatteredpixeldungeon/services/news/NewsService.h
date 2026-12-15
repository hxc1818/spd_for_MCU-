// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.news.NewsService
// (SPN v4.0.3)
//
// Faithful port of
//   services/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsService.java
//
// WHAT THIS IS: the abstract platform seam for fetching news. It performs no
// I/O itself: a platform backend (or a test fake) implements checkForArticles
// and reports the outcome through NewsResultCallback. Keeping the network out
// of this layer is what makes News's cache logic testable.
#pragma once

#include <vector>

#include "game/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsArticle.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace news {

class NewsService {
public:
	// Java: public static abstract class NewsResultCallback.
	class NewsResultCallback {
	public:
		virtual ~NewsResultCallback() = default;

		virtual void onArticlesFound(std::vector<NewsArticle> articles) = 0;
		virtual void onConnectionFailed() = 0;
	};

	virtual ~NewsService() = default;

	// Java: checkForArticles(boolean useMetered, boolean forceHTTPS,
	//                        NewsResultCallback callback)
	virtual void checkForArticles(bool useMetered, bool forceHTTPS,
	                              NewsResultCallback* callback) = 0;
};

}  // namespace news
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
