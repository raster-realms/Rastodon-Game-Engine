#include "./sound.h"
#include "./mp3.h"

namespace sound {

::sound::sound_settings settings = ::sound::sound_settings();

sound*
sound::instance()
{
  if (__instance == NULL) {
    __instance = new sound();
  }
  return __instance;
}
sound* sound::__instance = NULL;

void
sound::init()
{
  flipped = false;
  channelsCount = 0;
  callback = NULL;
  buffer = NULL;
  result = NULL;
  resultSize = 0;
  bufferSize = 0;
  listenersCount = 1;
}

void
sound::deinit()
{
  for (int i = 0; i < channelsCount; i++) {
    delete channels[i];
  }
  channelsCount = 0;

  delete[] buffer;
  delete[] result;
  buffer = NULL;
  result = NULL;
  bufferSize = 0;
  resultSize = 0;
}

void
sound::renderChannels(frame_hi* result, int count, bool music)
{
  // room for the fastest pitch
  int bufSize = int(count * SND_PITCH_MAX) + 8;
  if (bufferSize < bufSize) {
    delete[] buffer;
    buffer = new frame[bufSize];
    bufferSize = bufSize;
  }

  for (int i = 0; i < channelsCount; i++) {
    if (music != ((channels[i]->flags & MUSIC) != 0)) {
      continue;
    }

    if (channels[i]->flags & (FLIPPED | UNFLIPPED)) {
      if (!(channels[i]->flags & (flipped ? FLIPPED : UNFLIPPED))) {
        continue;
      }

      math::vec3 d =
        channels[i]->pos - getListener(channels[i]->pos).matrix.getPos();
      if (math::fabsf(d.x) > sound_settings::SND_FADEOFF_DIST ||
          math::fabsf(d.y) > sound_settings::SND_FADEOFF_DIST ||
          math::fabsf(d.z) > sound_settings::SND_FADEOFF_DIST) {
        continue;
      }
    }

    if ((channels[i]->flags & LOOP) && channels[i]->volume < cEPS_E4 &&
        channels[i]->volumeTarget < cEPS_E4) {
      continue;
    }

    // a file at another rate plays faster or slower to sound right
    const decoder* dec = channels[i]->m_decoder;
    float pitch = channels[i]->pitch;
    if (dec != NULL && dec->freq > 0 && dec->freq != SND_FREQ) {
      pitch *= float(dec->freq) / float(SND_FREQ);
    }
    pitch = math::clamp(pitch, 0.0f, SND_PITCH_MAX);

    platf::memset(buffer, 0, sizeof(frame) * bufSize);
    int size__ = (int(count * pitch) + 3) / 4 * 4 + 4;
    channels[i]->render(buffer, size__);

    if (pitch == 1.0f) { // no pitch
      for (int j = 0; j < count; j++) {
        result[j].L += buffer[j].L;
        result[j].R += buffer[j].R;
      }
    } else {
      // has pitch (interpolate values for smooth wave)
      float t = 0.0f;
      for (int j = 0; j < count; j++, t += pitch) {
        int idxA = int(t);
        int idxB = (j == (count - 1)) ? idxA : (idxA + 1);
        int st = int((t - idxA) * DSP_SCALE);
        frame& a = buffer[idxA];
        frame& b = buffer[idxB];

        result[j].L += a.L + ((b.L - a.L) * st >> DSP_SCALE_BIT);
        result[j].R += a.R + ((b.R - a.R) * st >> DSP_SCALE_BIT);
      }
    }
  }
}

void
sound::convFRAMEs(frame_hi* from, frame* to, int count)
{
  for (int i = 0; i < count; i++) {
    to[i].L = math::clamp(from[i].L, -32767, 32767);
    to[i].R = math::clamp(from[i].R, -32767, 32767);
  }
}

void
sound::fill(frame* FRAMEs, int count)
{
  if (!channelsCount) {
    if (result &&
        (soundSettings.musicVolume != 0 || soundSettings.soundVolume != 0)) {
      platf::memset(result, 0, sizeof(frame_hi) * count);
      if (soundSettings.reverb)
        reverb.process(result, count);
      convFRAMEs(result, FRAMEs, count);
    } else {
      platf::memset(FRAMEs, 0, sizeof(FRAMEs[0]) * count);
    }

    return;
  }

  if (resultSize < count) {
    delete[] result;
    result = new frame_hi[count];
    resultSize = count;
  }

  platf::memset(result, 0, sizeof(frame_hi) * count);

  if (soundSettings.soundVolume != 0) {
    renderChannels(result, count, false);
    if (soundSettings.reverb)
      reverb.process(result, count);
  }

  if (soundSettings.musicVolume != 0) {
    renderChannels(result, count, true);
  }

  convFRAMEs(result, FRAMEs, count);

  for (int i = 0; i < channelsCount; i++) {
    if (!channels[i]->isPlaying) {
      if (callback)
        callback(channels[i]);
      delete channels[i];
      channels[i] = channels[--channelsCount];
      i--;
    }
  }
}

sample*
sound::getChannel(int id, const math::vec3* pos)
{
  for (int i = 0; i < channelsCount; i++) {
    if (channels[i]->id == id && channels[i]->uniquePtr == pos)
      return channels[i];
  }

  return NULL;
}

sample*
sound::play(res::stream* stream,
            const math::vec3* pos,
            float volume,
            float pitch,
            int flags,
            int id)
{
  ASSERT(pitch >= 0.0f);
  if (!stream)
    return NULL;
  // (a loop or music may start silent, to fade in)
  if (volume > 0.001f || (flags & (LOOP | MUSIC)) != 0) {
    if (pos && !(flags & (FLIPPED | UNFLIPPED | MUSIC)) && (flags & PAN)) {
      math::vec3 LISTENERPos = getListener(*pos).matrix.getPos();
      math::vec3 d = *pos - LISTENERPos;

      // fabsf
      if (math::fabs(d.x) > sound_settings::SND_FADEOFF_DIST ||
          math::fabs(d.y) > sound_settings::SND_FADEOFF_DIST ||
          math::fabs(d.z) > sound_settings::SND_FADEOFF_DIST) {
        delete stream;
        return NULL;
      }
    }

    if (flags & (UNIQUE | REPLAY)) {
      sample* ch = getChannel(id, pos);

      if (ch) {
        if (pos)
          ch->pos = *pos;
        ch->pitch = pitch;

        if (flags & REPLAY)
          ch->replay();

        delete stream;
        return ch;
      }
    }

    if (channelsCount < SND_CHANNELS_MAX) {
      sample* ch = new sample(stream, pos, volume, pitch, flags, id);
      if (!ch->isPlaying) { // a file it can not decode (the sample let go of the stream)
        delete ch;
        return NULL;
      }
      return channels[channelsCount++] = ch;
    }

    mLOG(platf::log_type::WARNING, "No free channels sound channels!");
  }
  delete stream;
  return NULL;
}

sample*
sound::play(decoder* decoder)
{
  if (channelsCount < SND_CHANNELS_MAX) {
    return channels[channelsCount++] =
             new sample(decoder, 1.0f, 1.0f, MUSIC, -1);
  }
  return NULL;
}

void
sound::stop(int id)
{
  for (int i = 0; i < channelsCount; i++) {
    if (id == -1 || channels[i]->id == id)
      channels[i]->stop();
  }
}

void
sound::stopAll()
{
  reverb.clear(); // TODO: Maybe use clear_size

  for (int i = 0; i < channelsCount; i++) {
    delete channels[i];
  }
  channelsCount = 0;
}

listener&
sound::getListener(const math::vec3& pos)
{
  if (listenersCount == 1 || (m_listeners[0].matrix.getPos() - pos).length2() <
                               (m_listeners[1].matrix.getPos() - pos).length2()) {
    return m_listeners[0];
  }
  return m_listeners[1];
}

}