#include "../3rdparty/stb/stb_vorbis.c"

#include "./ogg.h"

namespace sound {

  #define MAX_OGG_BUFFER_LEN_BYTES 256

  ogg::ogg(res::stream* stream, int channels):
    decoder(stream, channels, 0)
    , m_vorbis(NULL) 
  {
    data= new uint8[stream->size()];
    stream->read_raw(data, stream->size());

    alloc.alloc_buffer_length_in_bytes= MAX_OGG_BUFFER_LEN_BYTES * 1024;
    alloc.alloc_buffer= new char[alloc.alloc_buffer_length_in_bytes];
    m_vorbis= stb_vorbis_open_memory(data, stream->size(), NULL, &alloc);
    ASSERT(m_vorbis);
    stb_vorbis_info info= stb_vorbis_get_info(m_vorbis);

    this->channels= info.channels;
    this->freq= info.sample_rate;
  }

  ogg::~ogg() {
    stb_vorbis_close(m_vorbis);
    delete[] alloc.alloc_buffer;
    delete[] data;
  }

  int ogg::decode(frame* frames, int count) 
  {
    // two shorts a frame, left and right (a mono file is played on both)
    return stb_vorbis_get_samples_short_interleaved(m_vorbis, 2, (short*)frames, count * 2);
  }

  void ogg::replay()
  {
    stb_vorbis_seek_start(m_vorbis);
  }

}