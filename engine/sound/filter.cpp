#include "./filter.h"

#include "../platf.h"

namespace sound {

#define MAX_FDN 16
#define MAX_DELAY 954

#define DSP_SCALE_BIT 8
#define DSP_SCALE (1 << DSP_SCALE_BIT)

void
delay::process(int16& x, int16 delay)
{
  index = (index + 1) % delay;
  int16 y = out[index];
  out[index] = x;
  x = y;
}

void
absorbtion::process(int16& x, int32* coeff)
{
  x = out = (out * coeff[1] +
             ((x * coeff[0] * (DSP_SCALE - coeff[1])) >> DSP_SCALE_BIT)) >>
            DSP_SCALE_BIT;
}

reverbaration::reverbaration()
{
  return; // TODO: Unpleasant! Fix!
  for (int i = 0; i < MAX_FDN; i++) {
    panCoeff[i][0] = (i % 2) ? -1 : 1;
  }

  for (int i = 0; i < MAX_FDN; i += 2) {
    if ((i / 2) % 2) {
      panCoeff[i][1] = panCoeff[i + 1][1] = -1;
    } else {
      panCoeff[i][1] = panCoeff[i + 1][1] = 1;
    }
  }

  clear();
}

void
reverbaration::clear()
{
  // TODO: do as simple assignments
  platf::memset(output, 0, sizeof(output));
  platf::memset(df, 0, sizeof(df));
  platf::memset(af, 0, sizeof(af));

  setRoomSize(math::vec3(1.0f));
}

void
reverbaration::setRoomSize(const math::vec3& size)
{
  float S = (size.x * size.z + size.x * size.y + size.z * size.y) * 2;
  float V = size.x * size.y * size.z;
  float f = 0.1f; // absorption factor
  float rt60 = 0.161f * (V / (S * f));
  float k = -10.0f / (44100.0f * rt60);

  for (int i = 0; i < MAX_FDN; i++) {
    float v = math::powf(10.0f, FDN[i] * k);
    absCoeff[i][0] = int32(v * DSP_SCALE);
    absCoeff[i][1] =
      int32((1.0f - (2.0f / (1.0f + math::powf(v, 1.0f - 1.0f / 0.15f)))) *
            DSP_SCALE);
  }
}

void
reverbaration::process(frame_hi* frames, int count)
{
  return; // This eats up the browser frame
  for (int i = 0; i < count; i++) {
    frame_hi& frame = frames[i];
    int32 in = (frame.L + frame.R) / 2;
    int32 out = 0;
    int32 L = 0;
    int32 R = 0;

    // apply delay & absorption filters
    for (int j = 0; j < MAX_FDN; j++) {
      int16 k = math::clamp(in + output[j], -0x7FFF, 0x7FFF);
      df[j].process(k, FDN[j]);
      af[j].process(k, absCoeff[j]);
      buffer[j] = k;
      out += k;

      out = out * 2 / MAX_FDN;

      // apply pan
      int16 buf = buffer[MAX_FDN - 1];
      for (int j = 0; j < MAX_FDN; j++) {
        output[j] = math::fmax(0, out - buf);
        buf = buffer[j];
        L += buf ^ panCoeff[j][0];
        R += buf ^ panCoeff[j][1];
      }

      frame.L += L / MAX_FDN;
      frame.R += R / MAX_FDN;
    }
  }
};

#undef MAX_FDN
#undef MAX_DELAY

}