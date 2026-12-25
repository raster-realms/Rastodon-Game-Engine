// SDL's audio device on Android: the calls of SDL_audio.h that the GDK and the
// games use, on AAudio. The system asks for the sound on a thread of its own:
// locking a device keeps it from asking meanwhile, as with SDL.

#include "./android_audio.h"

#include <SDL2/SDL.h>

#include <aaudio/AAudio.h>

#include <atomic>
#include <mutex>
#include <string.h>
#include <thread>
#include <vector>

namespace {

const int DEVICE_MAX = 4;

struct device
{
  bool open = false;
  std::atomic<bool> paused{ true };
  SDL_AudioSpec spec;
  AAudioStream* stream = NULL;
  std::recursive_mutex lock;
  std::vector<Uint8> piece; // what the callback fills, spec.size at a time
  size_t used = 0;          // of it, given to the system already
};

device s_devices[DEVICE_MAX];
std::atomic<bool> s_hold{ false };
bool s_inited = false;
const char* s_error = "";

bool start(device& d);

aaudio_data_callback_result_t
fill(AAudioStream* stream, void* user, void* to, int32_t frames)
{
  device& d = *(device*)user;
  Uint8* out = (Uint8*)to;
  size_t left = (size_t)frames * (d.spec.size / d.spec.samples);
  if (d.paused || s_hold) {
    memset(out, 0, left);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
  }
  while (left > 0) {
    if (d.used >= d.piece.size()) {
      std::lock_guard<std::recursive_mutex> guard(d.lock);
      d.spec.callback(d.spec.userdata, d.piece.data(), (int)d.piece.size());
      d.used = 0;
    }
    const size_t n = left < d.piece.size() - d.used ? left : d.piece.size() - d.used;
    memcpy(out, d.piece.data() + d.used, n);
    d.used += n;
    out += n;
    left -= n;
  }
  return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

// headphones in or out: the stream is over, another begins (not from this call)
void
failed(AAudioStream* stream, void* user, aaudio_result_t error)
{
  if (error != AAUDIO_ERROR_DISCONNECTED) {
    return;
  }
  device* d = (device*)user;
  std::thread([d, stream]() {
    std::lock_guard<std::recursive_mutex> guard(d->lock);
    if (d->open && d->stream == stream) {
      AAudioStream_close(stream);
      d->stream = NULL;
      start(*d);
    }
  }).detach();
}

bool
start(device& d)
{
  AAudioStreamBuilder* b = NULL;
  if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) {
    return false;
  }
  AAudioStreamBuilder_setSampleRate(b, d.spec.freq);
  AAudioStreamBuilder_setChannelCount(b, 2);
  AAudioStreamBuilder_setFormat(b, d.spec.format == AUDIO_F32SYS ? AAUDIO_FORMAT_PCM_FLOAT : AAUDIO_FORMAT_PCM_I16);
  AAudioStreamBuilder_setBufferCapacityInFrames(b, d.spec.samples * 2);
  AAudioStreamBuilder_setDataCallback(b, fill, &d);
  AAudioStreamBuilder_setErrorCallback(b, failed, &d);
  const aaudio_result_t got = AAudioStreamBuilder_openStream(b, &d.stream);
  AAudioStreamBuilder_delete(b);
  if (got != AAUDIO_OK) {
    d.stream = NULL;
    return false;
  }
  AAudioStream_requestStart(d.stream);
  return true;
}

device*
device_of(SDL_AudioDeviceID dev)
{
  return dev >= 1 && dev <= (SDL_AudioDeviceID)DEVICE_MAX && s_devices[dev - 1].open ? &s_devices[dev - 1] : NULL;
}

} // namespace

void
android_audio_hold(bool hold)
{
  s_hold = hold;
}

extern "C"
{

DECLSPEC void* SDLCALL
SDL_memset(void* dst, int c, size_t len) // (SDL_zero)
{
  return memset(dst, c, len);
}

DECLSPEC void SDLCALL
SDL_SetMainReady(void)
{
}

DECLSPEC int SDLCALL
SDL_InitSubSystem(Uint32 flags)
{
  s_inited = s_inited || (flags & SDL_INIT_AUDIO) != 0;
  return 0;
}

DECLSPEC void SDLCALL
SDL_QuitSubSystem(Uint32 flags)
{
  s_inited = s_inited && (flags & SDL_INIT_AUDIO) == 0;
}

DECLSPEC Uint32 SDLCALL
SDL_WasInit(Uint32 flags)
{
  return s_inited ? (flags & SDL_INIT_AUDIO) : 0;
}

DECLSPEC const char* SDLCALL
SDL_GetError(void)
{
  return s_error;
}

DECLSPEC SDL_AudioDeviceID SDLCALL
SDL_OpenAudioDevice(const char* name, int iscapture, const SDL_AudioSpec* desired, SDL_AudioSpec* obtained, int allowed_changes)
{
  (void)name;
  (void)allowed_changes;
  if (iscapture != 0 || desired == NULL || desired->callback == NULL || desired->channels != 2 ||
      (desired->format != AUDIO_F32SYS && desired->format != AUDIO_S16SYS)) {
    s_error = "only two channels of float or 16 bit sound, with a callback";
    return 0;
  }
  int at = 0;
  while (at < DEVICE_MAX && s_devices[at].open) {
    ++at;
  }
  if (at == DEVICE_MAX) {
    s_error = "too many audio devices";
    return 0;
  }
  device& d = s_devices[at];
  std::lock_guard<std::recursive_mutex> guard(d.lock);
  d.spec = *desired;
  d.spec.samples = desired->samples > 0 ? desired->samples : 1024;
  d.spec.size = d.spec.samples * 2 * (desired->format == AUDIO_F32SYS ? 4 : 2);
  d.spec.silence = 0;
  d.piece.assign(d.spec.size, 0);
  d.used = d.piece.size();
  d.paused = true;
  if (!start(d)) {
    s_error = "no sound device";
    return 0;
  }
  d.open = true;
  if (obtained != NULL) {
    *obtained = d.spec;
  }
  return (SDL_AudioDeviceID)(at + 1);
}

DECLSPEC void SDLCALL
SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on)
{
  if (device* d = device_of(dev)) {
    d->paused = pause_on != 0;
  }
}

DECLSPEC void SDLCALL
SDL_LockAudioDevice(SDL_AudioDeviceID dev)
{
  if (device* d = device_of(dev)) {
    d->lock.lock();
  }
}

DECLSPEC void SDLCALL
SDL_UnlockAudioDevice(SDL_AudioDeviceID dev)
{
  if (device* d = device_of(dev)) {
    d->lock.unlock();
  }
}

DECLSPEC void SDLCALL
SDL_CloseAudioDevice(SDL_AudioDeviceID dev)
{
  device* d = device_of(dev);
  if (d == NULL) {
    return;
  }
  AAudioStream* stream = NULL;
  {
    std::lock_guard<std::recursive_mutex> guard(d->lock);
    d->open = false;
    stream = d->stream;
    d->stream = NULL;
  }
  if (stream != NULL) { // (not under the lock: it waits for the callback)
    AAudioStream_requestStop(stream);
    AAudioStream_close(stream);
  }
}

} // extern "C"
