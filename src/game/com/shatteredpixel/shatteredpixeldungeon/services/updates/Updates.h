// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.updates.Updates
// (SPN v4.0.3)
//
// Faithful port of
//   core/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/updates/Updates.java
//
// WHAT THIS IS: the updates/reviews front end. It owns the platform seam
// (`service`), the one-hour re-check cache and the pending AvailableUpdateData.
// The data is nullable in Java (null means "no update known"), so it is a
// std::optional here and updateData() returns null exactly like Java.
#pragma once

#include <cstdint>
#include <optional>

#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/AvailableUpdateData.h"
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/UpdateService.h"
#include "game/com/watabou/utils/Callback.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace updates {

using spd::game::com::watabou::utils::Callback;

class Updates {
public:
	// Java: public static UpdateService service;
	inline static UpdateService* service = nullptr;

	static bool supportsUpdates();

	// Java: private static final long CHECK_DELAY = 1000*60*60; //1 hour
	// Exposed publicly so tests can reason about the cache window.
	static constexpr int64_t CHECK_DELAY = 1000LL * 60 * 60;

	// Time source for the CHECK_DELAY cache. The default reads the HAL's
	// monotonic millisecond clock (hal_time_ms); tests install a fake so the
	// one-hour window can be exercised without sleeping. Passing nullptr
	// restores the default.
	using Clock = int64_t (*)();
	static void setClockForTesting(Clock clock);

	static bool supportsUpdatePrompts();
	static bool supportsBetaChannel();

	static void checkForUpdate();
	static void launchUpdate(const AvailableUpdateData& data);

	static bool updateAvailable();
	static const AvailableUpdateData* updateData();
	static void clearUpdate();

	static bool supportsReviews();

	// Java: launchReview(Callback callback). The reference and pointer forms
	// are non-owning conveniences; the Ref form is the documented ownership
	// convention of Callback.h.
	static void launchReview(Callback& callback);
	static void launchReview(Callback* callback);
	static void launchReview(const spd::Ref<Callback>& callback);

	static void openReviewURI();

private:
	// Java's anonymous UpdateResultCallback in checkForUpdate().
	class UpdateCallback : public UpdateService::UpdateResultCallback {
	public:
		void onUpdateAvailable(AvailableUpdateData update) override;
		void onNoUpdateFound() override;
		void onConnectionFailed() override;
	};

	// Java's anonymous ReviewResultCallback in launchReview(). It owns the
	// user callback and deletes itself after onComplete(), mirroring the
	// service's ownership of the anonymous object in Java.
	class ReviewCallback : public UpdateService::ReviewResultCallback {
	public:
		explicit ReviewCallback(spd::Ref<Callback> callback);
		void onComplete() override;

	private:
		spd::Ref<Callback> callback_;
	};

	// One shared instance is enough: every field it touches is static.
	static UpdateCallback& updateCallback();

	static Clock clock_;

	// Java: private static Date lastCheck = null;
	static std::optional<int64_t> lastCheck;

	// Java: private static AvailableUpdateData updateData = null;
	static std::optional<AvailableUpdateData> updateData_;
};

}  // namespace updates
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
