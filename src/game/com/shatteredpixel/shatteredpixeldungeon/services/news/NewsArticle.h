// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.news.NewsArticle
// (SPN v4.0.3)
//
// Faithful port of
//   services/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/news/NewsArticle.java
//
// WHAT THIS IS: the value type a NewsService hands back for one news entry.
// Java stores a java.util.Date; the port stores epoch milliseconds
// (Date.getTime()), which is the only thing the code ever reads from it.
#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace news {

struct NewsArticle {
	std::string title;

	// See News.java for the supported icon string formats. Decoding it is
	// blocked on Wave 36 merge (Icons/ui).
	std::string icon;

	// Epoch milliseconds, i.e. Java Date.getTime().
	int64_t date = 0;

	std::string summary;

	std::string URL;

	NewsArticle() = default;

	NewsArticle(std::string title_, std::string icon_, int64_t date_,
	            std::string summary_ = std::string(),
	            std::string URL_ = std::string())
		: title(std::move(title_)),
		  icon(std::move(icon_)),
		  date(date_),
		  summary(std::move(summary_)),
		  URL(std::move(URL_)) {}
};

}  // namespace news
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
