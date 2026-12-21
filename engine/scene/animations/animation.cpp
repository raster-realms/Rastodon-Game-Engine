#include "./animation.h"

#include "../../data/memstore/memstore.h"
#include "../../data/memstore/enums.h"

namespace scene {

animation::animation() {}

animation::~animation() {}

void
animation::reload_from(const ::scene::animation& src)
{
  id = src.id;
  targetId = src.targetId;
  frames = src.frames;
  current_frame = src.current_frame;
  is_stale = false;
}

void
animation::report_usage()
{
  if (usage_store == NULL || usage_index == cNPOS ||
      usage_bin_index == cNPOS) {
    return;
  }
  usage_store->note_resource_bind(data::res_type::RESTYPE_ANIMATIONS,
                                  usage_index,
                                  usage_bin_index);
}

bool
animation::is_used() const
{
  if (usage_store == NULL || usage_index == cNPOS ||
      usage_bin_index == cNPOS) {
    return false;
  }
  return usage_store->query_resource_used(data::res_type::RESTYPE_ANIMATIONS,
                                          usage_index,
                                          usage_bin_index);
}

void
animation::compute_transform(const uint32 starti,
                             const uint32 endi,
                             const float t,
                             math::mat4& outTransform)
{
  if (frames.size() == 0) {
    outTransform.identity();
    return;
  }
  report_usage();
  ASSERT(starti < frames.size() && endi < frames.size());
  if (starti == endi) {
    outTransform = frames[starti].transform;
    return;
  }
  float t_ = math::clamp<float>(t, 0.0f, 1.0f);

  outTransform = frames[starti].transform;
  outTransform.lerp(frames[endi].transform, t_);
}

_size
animation::find_frame(float timestmp)
{
  int key = 0;
  int low = 0;
  int high = frames.size();
  int mid = 0;

  for (_size fi = 0; fi < frames.size(); fi++) {
    if (frames[fi].timestamp < timestmp)
      continue;
    return fi - 1;
  }

  return cNPOS;
}

void
animation::compute_transform(const float time, math::mat4& outTransform)
{
  report_usage();
  _size siz_ = frames.size();
  if (siz_ > 0) {
    if (time >= frames[siz_ - 1].timestamp) {
      outTransform = frames[siz_ - 1].transform;
      return;
    } else if (time <= frames[0].timestamp) {
      outTransform = frames[0].transform;
      return;
    }
  }

  _size timei = animation::find_frame(time);
  if (timei != cNPOS) {
    float from_ = frames[timei].timestamp;
    float dist_ = (frames[timei + 1].timestamp - frames[timei].timestamp);
    float coeff = (time - from_) / dist_;
    compute_transform(timei, timei + 1, coeff, outTransform);
  }
}

} // namespace scene
