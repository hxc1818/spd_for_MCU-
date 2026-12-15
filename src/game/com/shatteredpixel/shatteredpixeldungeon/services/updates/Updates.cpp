// SPD C++17 port -- com.shatteredpixel.shatteredpixeldungeon.services.updates.Updates
// (SPN v4.0.3). See Updates.h for the representation decisions.
#include "game/com/shatteredpixel/shatteredpixeldungeon/services/updates/Updates.h"

#include <utility>

#include "game/com/shatteredpixel/shatteredpixeldungeon/SPDSettings.h"
#include "hal/hal.h"

namespace spd {
namespace game {
namespace com {
namespace shatteredpixel {
namespace shatteredpixeldungeon {
namespace services {
namespace updates {

namespace {

// Default time source: the HAL's monotonic millisecond clock. Java uses
// new Date().getTime() (wall-clock epoch ms); only differences matter for the
// CHECK_DELAY cache, so monotonic time is equivalent and immune to clock
// changes.
int64_t halClock() {
	return static_cast<int64_t>(hal_time_ms());
}

}  // namespace

Updates::Clock Updates::clock_ = &halClock;

std::optional<int64_t> Updates::lastCheck = std::nullopt;
std::optional<AvailableUpdateData> Updates::updateData_ = std::nullopt;

void Updates::setClockForTesting(Clock clock) {
	clock_ = clock ? clock : &halClock;
}

// Java: supportsUpdates() (:33-35).
bool Updates::supportsUpdates() {
	return service != nullptr;
}

// Java: supportsUpdatePrompts() (:40-42).
bool Updates::supportsUpdatePrompts() {
	return supportsUpdates() && service->supportsUpdatePrompts();
}

// Java: supportsBetaChannel() (:44-46).
bool Updates::supportsBetaChannel() {
	return supportsUpdates() && service->supportsBetaChannel();
}

Updates::UpdateCallback& Updates::updateCallback() {
	static UpdateCallback instance;
	return instance;
}

// Java: checkForUpdate() (:48-74).
void Updates::checkForUpdate() {
	if (!supportsUpdatePrompts()) return;

	const int64_t now = clock_();
	if (lastCheck.has_value() && (now - *lastCheck) < CHECK_DELAY) return;

	// Persist automatically enabled beta checking (a user who downloaded a
	// beta keeps the channel on).
	if (SPDSettings::betas()) {
		SPDSettings::betas(true);
	}

	service->checkForUpdate(!SPDSettings::WiFi(), SPDSettings::betas(),
	                        &updateCallback());
}

// Java: onUpdateAvailable(AvailableUpdateData) (:58-62).
void Updates::UpdateCallback::onUpdateAvailable(AvailableUpdateData update) {
	Updates::lastCheck = Updates::clock_();
	Updates::updateData_ = std::move(update);
}

// Java: onNoUpdateFound() (:64-67).
void Updates::UpdateCallback::onNoUpdateFound() {
	Updates::lastCheck = Updates::clock_();
}

// Java: onConnectionFailed() (:69-72).
void Updates::UpdateCallback::onConnectionFailed() {
	Updates::lastCheck = std::nullopt;
}

// Java: launchUpdate(AvailableUpdateData) (:76-78).
// Java would NPE if service were null; callers check supportsUpdates() first
// and the port no-ops instead.
void Updates::launchUpdate(const AvailableUpdateData& data) {
	if (service != nullptr) {
		service->initializeUpdate(data);
	}
}

// Java: updateAvailable() (:82-84).
bool Updates::updateAvailable() {
	return updateData_.has_value();
}

// Java: updateData() (:86-88). Returns null when no update is known.
const AvailableUpdateData* Updates::updateData() {
	if (!updateData_.has_value()) return nullptr;
	return &*updateData_;
}

// Java: clearUpdate() (:90-93).
void Updates::clearUpdate() {
	updateData_ = std::nullopt;
	lastCheck = std::nullopt;
}

// Java: supportsReviews() (:95-97).
bool Updates::supportsReviews() {
	return supportsUpdates() && service->supportsReviews();
}

// Java: launchReview(Callback) (:99-110).
void Updates::launchReview(const spd::Ref<Callback>& callback) {
	if (service != nullptr) {
		service->initializeReview(new ReviewCallback(callback));
	} else if (callback) {
		callback->call();
	}
}

// Non-owning convenience overloads: the caller keeps the object alive until the
// review completes.
void Updates::launchReview(Callback& callback) {
	launchReview(&callback);
}

void Updates::launchReview(Callback* callback) {
	if (callback == nullptr) return;
	launchReview(spd::Ref<Callback>(callback, [](Callback*) {}));
}

Updates::ReviewCallback::ReviewCallback(spd::Ref<Callback> callback)
	: callback_(std::move(callback)) {}

void Updates::ReviewCallback::onComplete() {
	if (callback_) callback_->call();
	// The service is done with this callback; Java simply drops the anonymous
	// object, so the port deletes it here.
	delete this;
}

// Java: openReviewURI() (:112-116).
void Updates::openReviewURI() {
	if (supportsUpdates()) {
		service->openReviewURI();
	}
}

}  // namespace updates
}  // namespace services
}  // namespace shatteredpixeldungeon
}  // namespace shatteredpixel
}  // namespace com
}  // namespace game
}  // namespace spd
