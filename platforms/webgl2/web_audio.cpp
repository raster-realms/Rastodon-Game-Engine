// SDL's audio device in the browser: the calls of SDL_audio.h that the GDK and
// the games use, on Web Audio. The browser asks for the sound between frames, on
// the one thread there is, so locking a device does nothing.

#include <SDL2/SDL.h>

#include <emscripten/emscripten.h>

#include <stdlib.h>
#include <string.h>

namespace {

const int DEVICE_MAX = 4;

struct device
{
  bool open;
  SDL_AudioSpec spec;
  Uint8* buffer;  // what the callback fills
  float* samples; // the same for the browser: all of left, then all of right
};

device s_devices[DEVICE_MAX] = {};
bool s_inited = false;
const char* s_error = "";

} // namespace

// A page may make sound only after a key or a click: until then the device waits.
EM_JS(int, web_audio_open, (int id, int freq, int frames), {
  try {
    const context = new AudioContext({ sampleRate: freq });
    const node = context.createScriptProcessor(frames, 0, 2);
    const audio = { context, node, paused: true };
    node.onaudioprocess = (e) => {
      const left = e.outputBuffer.getChannelData(0);
      const right = e.outputBuffer.getChannelData(1);
      if (audio.paused) {
        left.fill(0);
        right.fill(0);
        return;
      }
      const at = _web_audio_fill(id) >> 2;
      left.set(HEAPF32.subarray(at, at + frames));
      right.set(HEAPF32.subarray(at + frames, at + 2 * frames));
    };
    node.connect(context.destination);
    audio.wake = () => { if (context.state === "suspended") context.resume(); };
    for (const name of ["keydown", "mousedown", "touchend"]) {
      window.addEventListener(name, audio.wake);
    }
    (Module.webAudio ??= {})[id] = audio;
    return 1;
  } catch (e) {
    console.warn("No sound: " + e);
    return 0;
  }
});

EM_JS(void, web_audio_pause, (int id, int paused), {
  const audio = Module.webAudio?.[id];
  if (audio) audio.paused = !!paused;
});

EM_JS(void, web_audio_close, (int id), {
  const audio = Module.webAudio?.[id];
  if (!audio) return;
  for (const name of ["keydown", "mousedown", "touchend"]) {
    window.removeEventListener(name, audio.wake);
  }
  audio.node.onaudioprocess = null;
  audio.node.disconnect();
  audio.context.close();
  delete Module.webAudio[id];
});

extern "C"
{

EMSCRIPTEN_KEEPALIVE float*
web_audio_fill(int id)
{
  device& d = s_devices[id - 1];
  const int frames = d.spec.samples;
  d.spec.callback(d.spec.userdata, d.buffer, (int)d.spec.size);
  if (d.spec.format == AUDIO_F32SYS) {
    const float* from = (const float*)d.buffer;
    for (int i = 0; i < frames; ++i) {
      d.samples[i] = from[i * 2];
      d.samples[frames + i] = from[i * 2 + 1];
    }
  } else {
    const Sint16* from = (const Sint16*)d.buffer;
    for (int i = 0; i < frames; ++i) {
      d.samples[i] = (float)from[i * 2] / 32768.0f;
      d.samples[frames + i] = (float)from[i * 2 + 1] / 32768.0f;
    }
  }
  return d.samples;
}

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
SDL_OpenAudioDevice(const char* name,
                    int iscapture,
                    const SDL_AudioSpec* desired,
                    SDL_AudioSpec* obtained,
                    int allowed_changes)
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
  d.spec = *desired;
  // (the page is on the same thread: longer pieces than on the desktop, so that
  // a slow frame is not heard)
  d.spec.samples = desired->samples > 2048 ? 4096 : 2048;
  d.spec.size = d.spec.samples * 2 * (desired->format == AUDIO_F32SYS ? 4 : 2);
  d.spec.silence = 0;
  if (!web_audio_open(at + 1, d.spec.freq, d.spec.samples)) {
    s_error = "the browser has no Web Audio";
    return 0;
  }
  d.buffer = (Uint8*)calloc(d.spec.size, 1);
  d.samples = (float*)calloc(d.spec.samples * 2, sizeof(float));
  d.open = true;
  if (obtained != NULL) {
    *obtained = d.spec;
  }
  return (SDL_AudioDeviceID)(at + 1);
}

DECLSPEC void SDLCALL
SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on)
{
  web_audio_pause((int)dev, pause_on);
}

DECLSPEC void SDLCALL
SDL_LockAudioDevice(SDL_AudioDeviceID dev)
{
  (void)dev;
}

DECLSPEC void SDLCALL
SDL_UnlockAudioDevice(SDL_AudioDeviceID dev)
{
  (void)dev;
}

DECLSPEC void SDLCALL
SDL_CloseAudioDevice(SDL_AudioDeviceID dev)
{
  if (dev < 1 || dev > (SDL_AudioDeviceID)DEVICE_MAX || !s_devices[dev - 1].open) {
    return;
  }
  web_audio_close((int)dev);
  device& d = s_devices[dev - 1];
  free(d.buffer);
  free(d.samples);
  d = device();
}

} // extern "C"
