#ifndef ENGINE_SCENE_VISUAL_EFFECTS_GI_PROBE_GRID_H_
#define ENGINE_SCENE_VISUAL_EFFECTS_GI_PROBE_GRID_H_

#include "../../../dll.h"
#include "../../../data/objects/components.h"
#include "../../../math.h"
#include "../../../structs/list.h"
#include "../../../structs/string.h"

namespace rend {
class texture_3d_ifc;
}
namespace scene {
class scene;
class light;
}

namespace scene {
namespace visual {
namespace effects {

class gi_probe_grid_ctl : public data::component
{
public:
  static const int SH_COEFF_COUNT = 9;
  static const int SH_SAMPLE_DIRS = 64;
  static const int MAX_RADIANCE_CASCADES = 4;
  static ENGINE_DATA bool debug_show_only;

  gi_probe_grid_ctl();
  gi_probe_grid_ctl(const gi_probe_grid_ctl& orig);
  virtual ~gi_probe_grid_ctl();

  mCLONEABLE(::scene::visual::effects::gi_probe_grid_ctl);

  virtual void init();
  virtual void uninit();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  void bake();
  void request_bake(bool saveAfter = true);
  static void process_pending_bakes(::scene::scene* scene);
  void release_gpu();
  void clear_bake();
  bool ensure_gpu();
  bool save_to_file(const structs::string& path) const;
  bool load_from_file(const structs::string& path);
  // the baked probes are saved beside the .og file the grid comes from;
  // NULL_STR for a grid that was made in code
  structs::string baked_file_path() const;
  void load_baked_file();

  inline bool is_baked() const { return m_baked && m_sh_tex != NULL; }
  inline int sh_tex_width() const { return dims_x; }
  inline int sh_tex_height() const { return dims_y; }
  int sh_tex_depth() const;
  int level0_sh_tex_depth() const;
  int radiance_cascade_count() const;
  int cascade_dim(int cascade, int axis) const;
  int cascade_z_offset(int cascade) const;

  void bind_sh(unsigned int unit) const;
  static void unbind(unsigned int unit);

  math::vec3 world_bounds_min() const;
  math::vec3 world_bounds_max() const;
  math::vec3 world_cell_size() const;
  void sync_layout_from_scale(const math::vec3& scale);

  void debug_draw(bool xray = false) const;

  bool enabled;
  math::vec3 bounds_min;
  math::vec3 bounds_max;
  math::vec3 unit_half;
  float voxel_scale;
  int dims_x;
  int dims_y;
  int dims_z;
  math::vec3 sky_color;
  math::vec3 ground_color;
  float sky_intensity;
  float energy_multiplier;
  float far_sample_cells;
  float reflection_mix;
  float ssao_probe_mix;
  float ao_radius;
  float ao_intensity;
  float ao_bias;
  float ao_contrast;
  int rays_per_corner;
  bool use_sun; // the scene's sun light goes into the bake
  float max_trace_dist;
  int bounce_iterations;

protected:
  void bake_sh_probes_cpu(::scene::scene* sceneRef);
  void bake_sh_probes_gpu(::scene::scene* sceneRef);
  void read_sh_volume_from_gpu();
  bool ensure_sh_gpu();
  bool ensure_sh_gpu(bool level0Only);
  void build_radiance_cascades();

  rend::texture_3d_ifc* m_sh_tex; // ours; NULL until there is something to show
  bool m_baked;
  bool m_registered;
  bool m_baked_file_tried;
  bool m_bake_pending;
  bool m_bake_save_after;
  structs::list<float> m_sh_cpu;
};

} // namespace effects
} // namespace visual
} // namespace scene

#endif
