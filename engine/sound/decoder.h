#ifndef ENGINE_SOUND_DECODER_H_
#define ENGINE_SOUND_DECODER_H_

#include "../platf.h"
#include "../res.h"
#include "./structs.h"

namespace sound {

  //decoder
  class decoder
  {
  public:
    res::stream* stream;
    int channels, freq, offset;
    frame prevFrame;

    decoder(res::stream* stream, int channels, int freq):
      stream(stream)
      , channels(channels)
      , freq(freq)
      , offset(stream != NULL ? stream->pos() : 0)
    {
      platf::memset(&prevFrame, 0, sizeof(prevFrame));
    }

    virtual ~decoder() { /*delete stream;*/ }
    virtual int decode(frame* frames, int count) { return 0; }
    virtual void replay() { stream->seek(offset - stream->pos()); }

    int resample(::sound::frame* frames, ::sound::frame& frame)
    {
      if (freq == 44100) {
        frames[0] = frame;
        return 1;
      }

      int dL = int(frame.L) - int(prevFrame.L);
      int dR = int(frame.R) - int(prevFrame.R);
      switch (freq) {
        case 11025 :
          if (channels == 2) {
            frames[0].L = prevFrame.L + dL / 4;// 0.25 L
            frames[0].R = prevFrame.R + dR / 4;// 0.25 R
            frames[1].L = prevFrame.L + dL / 2;// 0.50 L
            frames[1].R = prevFrame.R + dR / 2;// 0.50 R
            frames[2].L = prevFrame.L + dL * 3 / 4;// 0.75 L
            frames[2].R = prevFrame.R + dR * 3 / 4;// 0.75 R
          } else {
            frames[0].L = frames[0].R = prevFrame.L + dL / 4;// 0.25 LR
            frames[1].L = frames[1].R = prevFrame.L + dL / 2;// 0.50 LR
            frames[2].L = frames[2].R = prevFrame.L + dL * 3 / 4; // 0.75 LR
          }
          frames[3] = prevFrame = frame;// 1.00 LR
        return 4;
        case 22050 :
          if (channels == 2) {
            frames[0].L = prevFrame.L + dL / 2;// 0.50 L
            frames[0].R = prevFrame.R + dR / 2;// 0.50 R
          } else
            frames[0].L = frames[0].R = prevFrame.L + dL / 2;// 0.50 LR
          frames[1] = prevFrame = frame;// 1.00 LR
        return 2;
        default    : // impossible
          ASSERT(false);
          int k = 44100 / freq;
          for (int i = 0; i < k; i++) frames[i] = frame; // no lerp
        return k;
      }
    }
  };

}

#endif