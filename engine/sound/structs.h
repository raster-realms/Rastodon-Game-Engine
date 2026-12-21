#ifndef ENGINE_SOUND_STRUCTS_H_
#define ENGINE_SOUND_STRUCTS_H_

#include "../dll.h"
#include "../ext.h"
#include "../math.h"

namespace sound
{
  class listener
  {
  public:
    math::mat4 matrix;
  };

  class sound_settings
  {
  public:
    sound_settings();
    static ENGINE_DATA float SND_MAX_VOLUME;
    static ENGINE_DATA float SND_FADEOFF_DIST;

    uint8 reverb;

    //sound
    bool soundActive;
    bool musicActive;

    float soundVolume;
    float musicVolume;
  };

  class frame
  {
  public:
    int16 L;
    int16 R;
  };

  class frame_hi
  {
  public:
    int32 L;
    int32 R;
  };

  class stats
  {
  public:
    int mixer;
    int reverb;
    int render[2];
    int ogg;
  };

  enum flags 
  {
    LOOP= 1,
    PAN= 2,
    UNIQUE= 4,
    REPLAY= 8,
    MUSIC= 16,
    FLIPPED= 32,
    UNFLIPPED= 64
  };

}

#endif