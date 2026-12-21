#ifndef ENGINE_SCENE_VISIBILITY_GRAPH_H_
#define ENGINE_SCENE_VISIBILITY_GRAPH_H_

#include "../data/json/helpers.h"
#include "../geom/boxes/aabb.h"

struct visibility_area
{
  _size id;
  structs::string name;
  geom::aabb bounds;
  structs::list<_size> neighbors;
  structs::list<structs::string> lights;
};

class visibility_graph
{
public:
  void clear();
  bool empty() const;

  void load_from_json(data::json::object* root);
  void save_to_json(data::json::object* root) const;
  void merge_from_json(const data::json::object& graphObj,
                       const math::basis* worldTransform = NULL);
  bool ensure_area(_size areaId,
                   const structs::string& name,
                   const geom::aabb& bounds);

  _size find_area_at_point(const math::vec3& point) const;
  void collect_active_areas(const math::vec3& point,
                            structs::list<_size>& outAreas) const;
  bool is_area_in_active_set(_size areaId, const math::vec3& cameraPos) const;

  const visibility_area* find_area(_size areaId) const;
  const visibility_area* area_at(int index) const;
  _size create_area(const structs::string& name, const geom::aabb& bounds);
  bool remove_area(_size areaId);
  bool set_area_bounds(_size areaId, const geom::aabb& bounds);
  bool set_area_name(_size areaId, const structs::string& name);
  bool set_area_lights(_size areaId, const structs::list<structs::string>& lights);
  void link_areas(_size areaA, _size areaB);
  void unlink_areas(_size areaA, _size areaB);
  int area_count() const;

private:
  static bool list_contains(const structs::list<_size>& list, _size value);
  _size allocate_area_id() const;

  structs::list<visibility_area> m_areas;
};

#endif
