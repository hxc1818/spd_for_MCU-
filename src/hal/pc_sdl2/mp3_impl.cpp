/* pc_sdl2 backend - compiles the vendored MP3 decoder into spd_pc.
 *
 * dr_mp3 is a single-file library (third_party/dr_mp3/dr_mp3.h):
 * audio_mix.h includes it for the declarations, and exactly one translation
 * unit per binary compiles the implementation. This is spd_pc's. The file is
 * reached as #include "dr_mp3.h" through the spd_dr_mp3 include directory
 * (cmake/spd_core.cmake), never a parent-relative path; the pc_sdl2 source
 * glob (cmake/spd_pc.cmake) picks up this C++ file in the HAL directory, so no
 * source-list edit is needed. tests/hal/test_wave42_mp3.cpp includes the
 * implementation itself because that test links spd_core + spd_hal_stub, not
 * this backend.
 *
 * It also installs the small Mp3Stream backend hook table declared in
 * audio_mix.h: the generic stream (cache, mono downmix, resample, loop) stays
 * in the header, while the dr_mp3 calls live here. The vendored file is
 * third-party C and is not modified.
 */
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include "hal/pc_sdl2/audio_mix.h"

#include <cstdint>
#include <cstdlib>

namespace {

using spd::hal::pc_audio::Mp3StreamOps;
using spd::hal::pc_audio::mp3_stream_ops;

struct Mp3StreamState {
	drmp3 decoder;
	uint32_t channels;
	uint32_t rate;
	uint32_t frames;
};

// 512 stereo frames is the chunk the header asks for; the stack buffer below
// is sized for it.
const int kMaxReadFrames = 512;

int mp3_stream_open(const char* path, void** out) {
	if (path == nullptr || out == nullptr) return HAL_ERR_INVAL;
	*out = nullptr;
	Mp3StreamState* state = (Mp3StreamState*)calloc(1, sizeof(Mp3StreamState));
	if (state == nullptr) return HAL_ERR_NOMEM;
	if (!drmp3_init_file(&state->decoder, path, nullptr)) {
		free(state);
		return HAL_ERR_UNSUPPORTED;
	}
	state->channels = state->decoder.channels;
	state->rate = state->decoder.sampleRate;
	if (state->channels < 1 || state->channels > 2 || state->rate == 0) {
		drmp3_uninit(&state->decoder);
		free(state);
		return HAL_ERR_UNSUPPORTED;
	}
	const drmp3_uint64 total = drmp3_get_pcm_frame_count(&state->decoder);
	if (total == 0 || total > 0xffffffffu) {
		drmp3_uninit(&state->decoder);
		free(state);
		return HAL_ERR_UNSUPPORTED;
	}
	state->frames = (uint32_t)total;
	// Counting frames walks the stream; put the decoder back at the start.
	if (!drmp3_seek_to_pcm_frame(&state->decoder, 0)) {
		drmp3_uninit(&state->decoder);
		free(state);
		return HAL_ERR_UNSUPPORTED;
	}
	*out = state;
	return HAL_OK;
}

void mp3_stream_close(void* opaque) {
	Mp3StreamState* state = (Mp3StreamState*)opaque;
	if (state == nullptr) return;
	drmp3_uninit(&state->decoder);
	free(state);
}

int mp3_stream_read(void* opaque, float* out, int frames) {
	Mp3StreamState* state = (Mp3StreamState*)opaque;
	if (state == nullptr || out == nullptr || frames <= 0) return 0;
	if (frames > kMaxReadFrames) frames = kMaxReadFrames;
	float raw[kMaxReadFrames * 2];  // channels is 1 or 2 (checked at open)
	const drmp3_uint64 got = drmp3_read_pcm_frames_f32(
	    &state->decoder, (drmp3_uint64)frames, raw);
	for (drmp3_uint64 i = 0; i < got; ++i) {
		float sum = 0.0f;
		for (uint32_t c = 0; c < state->channels; ++c) {
			sum += raw[(size_t)i * state->channels + c];
		}
		out[i] = sum / (float)state->channels;
	}
	return (int)got;
}

int mp3_stream_seek(void* opaque, uint32_t frame) {
	Mp3StreamState* state = (Mp3StreamState*)opaque;
	if (state == nullptr || frame >= state->frames) return HAL_ERR_INVAL;
	return drmp3_seek_to_pcm_frame(&state->decoder, frame)
	           ? HAL_OK
	           : HAL_ERR_UNSUPPORTED;
}

uint32_t mp3_stream_rate(const void* opaque) {
	const Mp3StreamState* state = (const Mp3StreamState*)opaque;
	return state ? state->rate : 0;
}

uint32_t mp3_stream_frames(const void* opaque) {
	const Mp3StreamState* state = (const Mp3StreamState*)opaque;
	return state ? state->frames : 0;
}

// Install the backend before main(). Function-local statics in
// mp3_stream_ops() make this safe against initialisation order.
struct Mp3StreamInstaller {
	Mp3StreamInstaller() {
		Mp3StreamOps& ops = mp3_stream_ops();
		ops.open = &mp3_stream_open;
		ops.close = &mp3_stream_close;
		ops.read = &mp3_stream_read;
		ops.seek = &mp3_stream_seek;
		ops.rate = &mp3_stream_rate;
		ops.frames = &mp3_stream_frames;
	}
};

Mp3StreamInstaller g_mp3StreamInstaller;

}  // namespace
