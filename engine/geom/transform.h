#ifndef ENGINE_GEOM_TRANSFORM_H_
#define ENGINE_GEOM_TRANSFORM_H_

#include "../data/objects.h"
#include "../data/property.h"
#include "../math.h"

namespace geom {

class transform : public data::component
{
public:
  transform(const math::basis& locbas = math::basis(),
            const bool useparrot = true,
            const bool useparscal = true);
  transform(const transform& oth);

  math::mat4 world_mat4() const;
  math::mat4 local_mat4() const;
  const void set_local(const math::mat4& trans);
  const void set_local(const math::basis& localbasis);
  void set_world_pose(const math::vec3& worldPos, const math::quat& worldRot);

  inline const math::basis& world() const { return m_world_basis; }
  inline const math::basis local()
  {
    return math::basis((*pos), (*rot), (*scale));
  }
  // inline math::basis& local_mutable() { return m_basis; }

  mCLONEABLE(transform);

  virtual void update(const float dt);
  virtual void paused_update();

  void recompute_transform(bool recurse = false);
  // The world pose as it is now, with every change made to the parents since
  // the last frame.
  const math::basis& refresh_world();

  bool m_use_parent_rot;
  bool m_use_parent_scale;
  bool m_is_updated;

  void on_property_changed(bool silent) override;

  data::property<math::vec3> pos;
  data::property<math::quat> rot;
  data::property<math::mat3> scale;

  inline bool is_changed() const { return m_is_changed_this_frame; }

  void to_json(data::json::object* changes_obj) override;
  void from_json(data::json::object* changes_obj) override;

protected:
  math::basis m_world_basis;
  bool m_is_changed_this_frame;
};

} // namespace geom
#endif