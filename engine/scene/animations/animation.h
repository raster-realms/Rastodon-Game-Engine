#ifndef ENGINE_SCENE_ANIMATION_H_
#define ENGINE_SCENE_ANIMATION_H_

#include "../../ext.h"
#include "../../math.h"
#include "../../platf.h"

#define cANIM_FRAMES_PER_SEC 0.2f

namespace data {
class memstore;
}

namespace scene {

class animation {
 public:
  class frame {
   public:
    float timestamp;
    math::basis basis;
    math::mat4 transform;
  };

  animation();
  virtual ~animation();

  inline const uint32 num_keyframes() const { return frames.size(); }
  void compute_transform(const uint32 starti, const uint32 endi, const float t,
                         math::mat4& outTransform);
  void compute_transform(const float time, math::mat4& outTransform);

  void reload_from(const ::scene::animation& src);
  // void blendFrames(const uint32 firsti, const uint32 secondi, const float t,
  // math::mat4& outTransform);

  _size find_frame(float timestmp);

  structs::string id;
  structs::string targetId;
  bool is_stale = false;
  structs::list<frame> frames;

  void report_usage();
  bool is_used() const;

  data::memstore* usage_store = NULL;
  _size usage_bin_index = cNPOS;
  _size usage_index = cNPOS;

  ::scene::animation::frame current_frame;
};
}  // namespace scene

#endif