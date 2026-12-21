#include "./sample.h"
#include "./decoder.h"
#include "./ogg.h"
#include "./mp3.h"

#include "./sound.h"

namespace sound {

  sample::sample(::sound::decoder* dec, float volume, float pitch, int flags, int id):
    uniquePtr(NULL)
    , m_decoder(dec)
    , volume(volume)
    , volumeTarget(volume)
    , volumeDelta(0.0f)
    , pitch(pitch)
    , flags(flags)
    , id(id)
    , stopAfterFade(false)
    , snd(sound::instance())
  {
    isPlaying = dec != NULL;
    isPaused  = false;
  }

  sample::sample(res::stream* stream, const math::vec3* pos, float volume, float pitch, int flags, int id):
    uniquePtr(pos)
    , m_decoder(NULL)
    , volume(volume)
    , volumeTarget(volume)
    , volumeDelta(0.0f)
    , pitch(pitch)
    , flags(flags)
    , id(id)
    , stopAfterFade(false)
    , snd(sound::instance())
  {
    this->pos = pos ? *pos : math::vec3(0.0f);
    
    uint32 fourcc;
    stream->read(fourcc);

    static const uint32 TEST_CC_OGG= FOURCC("OggS");
    // the file's first bytes: "ID3" before a tag of any version, or the sync
    // bits of a frame (11 set) for a file without one
    const uint8* b = (const uint8*)&fourcc;
    const bool isMp3 = (b[0] == 'I' && b[1] == 'D' && b[2] == '3') || (b[0] == 0xFF && (b[1] & 0xE0) == 0xE0);
    stream->seek(-4); // the decoders read the whole file

    if(fourcc == TEST_CC_OGG)//ogg
    {
      m_decoder = new ogg(stream, 2);
    }
    else if(isMp3)//mp3
    {
      m_decoder = new mp3(stream, 2);
    }

    // both decoders keep a copy of the file: the stream is no longer needed
    delete stream;
    if (m_decoder) m_decoder->stream = NULL;

    isPlaying = m_decoder != NULL;
    isPaused  = false;
  }

  sample::~sample() { delete m_decoder; }

  void sample::setVolume(float value, float time)
  {
    if (value < 0.0f)
    {
      stopAfterFade = true;
      value = 0.0f;
    } 
    else
    {
      stopAfterFade = false;
    }

    volumeTarget = value;
    volumeDelta  = volumeTarget - volume;
    if (time > 0.0f)
    {
      volumeDelta /= float(SND_FREQ) * time;
    }
  }

  math::vec2 sample::getPan()
  {
    ASSERT(snd != NULL);
    if (!(flags & PAN)) return math::vec2(1.0f);
    math::mat4  m = snd->getListener(pos).matrix;
    math::vec3  v = pos - m.offset().xyz();

    float dist = math::fmax(0.0f, 1.0f - (v.length() / sound_settings::SND_FADEOFF_DIST));
    float pan  = m.right().xyz().dot(v.normal());

    float l = math::fmin(1.0f, 1.0f - pan);
    float r = math::fmin(1.0f, 1.0f + pan);

    return math::vec2(l, r) * dist;
  }

  bool sample::render(frame* frames, int count)
  {
    ASSERT(snd != NULL);
    if (!isPlaying) return false;

    if (isPaused) {
      platf::memset(frames, 0, sizeof(frame) * count);
      return true;
    }

    // decode: a loop starts over as often as the frames need, with no gap
    int i = 0;
    int emptyReads = 0;
    while (i < count) {
      int res = m_decoder->decode(&frames[i], count - i);
      if (res > 0) {
        i += res;
        emptyReads = 0;
        continue;
      }
      if (!(flags & LOOP)) {
        if (i == 0) {
          isPlaying = false;
          return false;
        }
        break; // the end: the rest stays silent
      }
      if (++emptyReads > 1) break; // a loop with nothing in it
      m_decoder->replay();
    }

    // apply volume: louder as the volume goes up, by a curve (0..1, x is clamped)
    #define VOL_CONV(x) (1.0f - math::sqrtf(1.0f - math::clamp((x), 0.0f, 1.0f) * math::clamp((x), 0.0f, 1.0f)))

    float m= ((flags & MUSIC)
      ? snd->soundSettings.musicVolume
      : snd->soundSettings.soundVolume)/float(sound_settings::SND_MAX_VOLUME);

    float v = volume * m;
    math::vec2 pan = getPan();
    math::vec2 vol = pan* VOL_CONV(v);

    for (int j = 0; j < count; j++)
    {
      if(volumeDelta != 0.0f)//increase/decrease channel volume
      {
        volume += volumeDelta;
        if(
          (volumeDelta < 0.0f && volume < volumeTarget)
          || (volumeDelta > 0.0f && volume > volumeTarget)
        )
        {
          volume = volumeTarget;
          volumeDelta = 0.0f;
          if (stopAfterFade) isPlaying = false;
        }
        v   = volume * m;
        vol = pan* VOL_CONV(v);
      }

      frames[j].L = int(frames[j].L * vol.x);
      frames[j].R = int(frames[j].R * vol.y);
    }
    #undef VOL_CONV

    return true;
  }

  void sample::stop() { isPlaying = false; }
  void sample::replay() { m_decoder->replay(); }
  void sample::pause() { isPaused = true; }
  void sample::resume() { isPaused = false; }

}