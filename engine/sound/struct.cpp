#include "./structs.h"

namespace sound
{
  float sound_settings::SND_MAX_VOLUME= 5.0f;
  float sound_settings::SND_FADEOFF_DIST= 1.0f;

  sound_settings::sound_settings():
    reverb(5.0f)
    , musicVolume(5.0f)
    , soundVolume(5.0f)
    , soundActive(true)
    , musicActive(true)
  {}

}