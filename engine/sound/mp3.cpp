#include "./mp3.h"

#define DR_MP3_IMPLEMENTATION
#include  "../3rdparty/dr_mp3/dr_mp3.h"
//#define MINIMP3_IMPLEMENTATION
//#include "../3rdparty/minimp32/minimp3.h"

namespace sound {

  mp3::mp3(res::stream* stream, int channels):
    decoder(stream, channels, 0)
  {
    buffer = new char[stream->size()];
    stream->read_raw(buffer, stream->size());
    if (drmp3_init_memory(&mp3_, buffer, stream->size(), NULL)) {
      this->channels = (int)mp3_.channels;
      freq = (int)mp3_.sampleRate;
    } else {
      this->channels = 0; // decodes nothing
      freq = 44100;
    }
  }

  mp3::~mp3()
  {
    if (channels > 0) {
      drmp3_uninit(&mp3_);
    }
    delete[] buffer;
  }

  int mp3::decode(frame* frames, int count)
  {
    if (channels == 2) {
      return (int)drmp3_read_pcm_frames_s16(&mp3_, count, (short*)frames);
    }
    if (channels != 1) {
      return 0;
    }
    // a mono file: one short a frame, spread to left and right from the end back
    int read = (int)drmp3_read_pcm_frames_s16(&mp3_, count, (short*)frames);
    const short* mono = (const short*)frames;
    for (int i = read - 1; i >= 0; --i) {
      const short s = mono[i];
      frames[i].L = s;
      frames[i].R = s;
    }
    return read;
  }

  void mp3::replay()
  {
    drmp3_reset(&mp3_);
  }

}