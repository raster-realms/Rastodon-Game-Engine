#ifndef ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_RENDERER_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_TRAIL_RENDERER_H_

#include "../../../data/objects/components.h"
#include "./trail_visual.h"

namespace scene {
namespace visual {
namespace effects {

class trail_instance;

class trail_renderer : public data::component
{
public:
  trail_renderer();
  trail_renderer(const trail_renderer& orig);
  virtual ~trail_renderer();

  mCLONEABLE(::scene::visual::effects::trail_renderer);

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  bool enabled;
  bool follow_object;
  float width;
  float length;
  int sections;
  float min_segment_len;

protected:
  enum
  {
    HIST_CAP = 256
  };

  bool is_empty_object() const;
  void ensure_trail_instance();
  void rebuild_trail_transforms();
  int clamped_sections() const;
  math::vec3 sample_world_pos() const;
  void reset_history(const math::vec3& pos);
  void push_sample(const math::vec3& pos);
  math::vec3 hist_at(int i) const;
  math::vec3 sample_back(const math::vec3& head, float dist) const;

  trail_instance* m_trail_inst;
  math::vec3 m_history[TRAIL_NPNTS];
  math::vec3 m_samples[HIST_CAP];
  int m_hist_start;
  int m_hist_count;
  math::vec3 m_last_sample_pos;
  bool m_has_sample;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
