#ifndef ENGINE_SOUND_OGG_H_
#define ENGINE_SOUND_OGG_H_

#define STB_VORBIS_HEADER_ONLY
#include "../3rdparty/stb/stb_vorbis.c"

#include "../res.h"
#include "../platf.h"

#include "./decoder.h"

namespace sound {

  class ogg:
    public decoder
  {
  public:
    stb_vorbis* m_vorbis;
    stb_vorbis_alloc alloc;

    uint8* data;

    ogg(res::stream* stream, int channels);
    virtual ~ogg();

    virtual int decode(frame* frames, int count);
    virtual void replay();
  };

}

#endif