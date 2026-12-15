// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.updates.UpdateService
// (SPN v4.0.3)
//
// Faithful port of
//   services/src/main/java/com/shatteredpixel/shatteredpixeldungeon/services/updates/UpdateService.java
//
// WHAT THIS IS: the abstract platform seam for update prompts and store
// reviews. It performs no I/O itself: a platform backend (or a test fake)
// implements the methods below and reports through the nested callbacks.
//
// PORT NOTE: Java's callbacks are anonymous objects owned by the service until
// it is done with them. In C++ the caller allocates them; an implementation
// must call the callback exactly once and must not touch it afterwards.
#pragma once

#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/AvailableUpdateData.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace updates {

class UpdateService {
public:
	// Java: public static abstract class UpdateResultCallback.
	class UpdateResultCallback {
	public:
		virtual ~UpdateResultCallback() = default;

		virtual void onUpdateAvailable(AvailableUpdateData update) = 0;
		virtual void onNoUpdateFound() = 0;
		virtual void onConnectionFailed() = 0;
	};

	virtual ~UpdateService() = default;

	// Whether the service supports offering update notifications via an
	// in-game prompt.
	virtual bool supportsUpdatePrompts() = 0;

	// Whether the service supports an opt-in channel for betas.
	virtual bool supportsBetaChannel() = 0;

	// Java: checkForUpdate(boolean useMetered, boolean includeBetas,
	//                       UpdateResultCallback callback)
	virtual void checkForUpdate(bool useMetered, bool includeBetas,
	                            UpdateResultCallback* callback) = 0;

	// Java: initializeUpdate(AvailableUpdateData update)
	virtual void initializeUpdate(const AvailableUpdateData& update) = 0;

	// Java: public static abstract class ReviewResultCallback.
	class ReviewResultCallback {
	public:
		virtual ~ReviewResultCallback() = default;

		virtual void onComplete() = 0;
	};

	// Whether the service supports prompting for a store review.
	virtual bool supportsReviews() = 0;

	// Java: initializeReview(ReviewResultCallback callback)
	virtual void initializeReview(ReviewResultCallback* callback) = 0;

	virtual void openReviewURI() = 0;
};

}  // namespace updates
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
