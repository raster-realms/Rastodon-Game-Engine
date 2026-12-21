#ifndef ENGINE_SOUND_MP3_H_
#define ENGINE_SOUND_MP3_H_

#include  "../3rdparty/dr_mp3/dr_mp3.h"
//#include "../3rdparty/minimp32/minimp3.h"

#include "../res.h"
#include "./decoder.h"

namespace sound {

  //mp3 decoder
  class mp3:
    public decoder
  {
  public:
    //mp3dec_t mp3_;
    drmp3 mp3_;
    char* buffer;

    mp3(res::stream* stream, int channels);
    virtual ~mp3();

    virtual int decode(frame* frames, int count);
    virtual void replay();
  };

}

#endif