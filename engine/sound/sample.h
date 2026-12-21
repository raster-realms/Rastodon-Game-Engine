#ifndef ENGINE_SOUND_SAMPLE_H_
#define ENGINE_SOUND_SAMPLE_H_

#include "../math.h"
#include "../res.h"
#include "./decoder.h"


namespace sound {

  class sound;

  //sample
  class sample
  {
  public:
    const math::vec3* uniquePtr;
    decoder* m_decoder;
    math::vec3 pos;
    float volume;
    float volumeTarget;
    float volumeDelta;
    float pitch;
    int flags;
    int id;
    bool isPlaying;
    bool isPaused;
    bool stopAfterFade;
    sound* snd;

    sample(decoder* dec, float volume, float pitch, int flags, int id);
    sample(res::stream* stream, const math::vec3* pos, float volume, float pitch, int flags, int id);
    ~sample();

    void setVolume(float value, float time);
    bool render(frame* FRAMEs, int count);

    math::vec2 getPan();
    void stop();
    void replay();
    void pause();
    void resume();
  };

}

#endif