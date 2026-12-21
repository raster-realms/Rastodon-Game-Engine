#ifndef ENGINE_SOUND_FILTER_H_
#define ENGINE_SOUND_FILTER_H_

#include "../math.h"
#include "./structs.h"

namespace sound {

  #define DSP_SCALE_BIT 8
  #define DSP_SCALE (1 << DSP_SCALE_BIT)

  #define MAX_FDN 16
  #define MAX_DELAY 954

  static const int16 FDN[MAX_FDN] = { 281, 331, 373, 419, 461, 503, 547, 593, 641, 683, 727, 769, 811, 853, 907, 953 };

  class delay
  {
  public:
    int index;
    int16 out[MAX_DELAY];

    void process(int16 &x, int16 delay);
  };

  class absorbtion
  {
  public:
    int16 out;
    void process(int16 &x, int32 *coeff);
  };

  class reverbaration
  {
  public:
    delay df[MAX_FDN];
    absorbtion af[MAX_FDN];

    int32 output[MAX_FDN];
    int16 buffer[MAX_FDN];
    int16 panCoeff[MAX_FDN][2];
    int32 absCoeff[MAX_FDN][2];   // absorption gain & damping

    reverbaration();

    void clear();

    void setRoomSize(const math::vec3 &size);

    void process(frame_hi* frames, int count);

  #undef MAX_FDN
  #undef MAX_DELAY
  };

}
#endif