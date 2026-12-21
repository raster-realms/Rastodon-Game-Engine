#ifndef ENGINE_SOUND_SOUND_H_
#define ENGINE_SOUND_SOUND_H_

#include "../dll.h"
#include "../math.h"
#include "../res.h"

#include "./structs.h"
#include "./sample.h"
#include "./filter.h"

namespace sound {

  #define SND_CHANNELS_MAX 32
  // the rate the mixer runs at, frames a second
  #define SND_FREQ 44100
  // the fastest a channel plays (pitch times the rate of its file over SND_FREQ)
  #define SND_PITCH_MAX 4.0f
  extern ENGINE_DATA ::sound::sound_settings settings;

  class sound
  {
  public:
    sample* channels[SND_CHANNELS_MAX];
    listener m_listeners[2];
    int listenersCount;
    bool flipped;
    int channelsCount;

    frame_hi* result;
    frame* buffer;
    int resultSize;
    int bufferSize;
    reverbaration reverb;

    typedef void (ChannelRenderCallback)(sample* channel);
    ChannelRenderCallback* callback;

    sound_settings soundSettings;

    void init();
    void deinit();
    void renderChannels(frame_hi* result, int count, bool music);
    void convFRAMEs(frame_hi* from, frame* to, int count);
    void fill(frame* FRAMEs, int count);

    sample* getChannel(int id, const math::vec3* pos);
    sample* play(
      res::stream* stream
      , const math::vec3* pos = NULL
      , float volume = 1.0f
      , float pitch = 1.0f
      , int flags = 0
      , int id = - 1
    );
    sample* play(decoder* decoder);
    void stop(int id = -1);
    void stopAll();

    static sound* instance();
    static ENGINE_DATA sound* __instance;

    listener& getListener(const math::vec3& pos);
  };
}
#endif