#include "../math/functions.h"
#include "./visibility_graph.h"

namespace {

geom::aabb
transform_aabb(const math::basis& world, const geom::aabb& box)
{
  const math::vec3 mn = box.vmin();
  const math::vec3 mx = box.vmax();
  const math::vec3 corners[8] = {
    world * math::vec3(mn.x, mn.y, mn.z),
    world * math::vec3(mx.x, mn.y, mn.z),
    world * math::vec3(mn.x, mx.y, mn.z),
    world * math::vec3(mx.x, mx.y, mn.z),
    world * math::vec3(mn.x, mn.y, mx.z),
    world * math::vec3(mx.x, mn.y, mx.z),
    world * math::vec3(mn.x, mx.y, mx.z),
    world * math::vec3(mx.x, mx.y, mx.z),
  };

  math::vec3 outMin = corners[0];
  math::vec3 outMax = corners[0];
  for (int i = 1; i < 8; ++i) {
    outMin.x = math::fmin(outMin.x, corners[i].x);
    outMin.y = math::fmin(outMin.y, corners[i].y);
    outMin.z = math::fmin(outMin.z, corners[i].z);
    outMax.x = math::fmax(outMax.x, corners[i].x);
    outMax.y = math::fmax(outMax.y, corners[i].y);
    outMax.z = math::fmax(outMax.z, corners[i].z);
  }
  return geom::aabb(outMin, outMax);
}

} // namespace

void
visibility_graph::clear()
{
  m_areas.clear_size();
}

bool
visibility_graph::empty() const
{
  return m_areas.size() == 0;
}

bool
visibility_graph::list_contains(const structs::list<_size>& list, _size value)
{
  return list.find(value) != list.end();
}

const visibility_area*
visibility_graph::find_area(_size areaId) const
{
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id == areaId) {
      return &m_areas[i];
    }
  }
  return NULL;
}

void
visibility_graph::load_from_json(data::json::object* root)
{
  clear();
  if (root == NULL) {
    return;
  }

  data::json::value& graphVal = (*root)["visibility_graph"];
  if (graphVal.type() != data::json::value::TYPE_OBJECT) {
    return;
  }

  data::json::object& graphObj = graphVal.unwrap<data::json::object>();
  data::json::value& areasVal = graphObj["areas"];
  if (areasVal.type() != data::json::value::TYPE_ARRAY) {
    return;
  }

  data::json::array& areasArr = areasVal.unwrap<data::json::array>();
  for (int i = 0; i < areasArr.size(); i++) {
    if (areasArr[i].type() != data::json::value::TYPE_OBJECT) {
      continue;
    }

    data::json::object& areaObj = areasArr[i].unwrap<data::json::object>();
    visibility_area area;
    area.id = cNPOS;
    area.name = NULL_STR;

    if (areaObj["id"].type() == data::json::value::TYPE_NUMBER) {
      area.id = (_size)areaObj["id"].unwrap<double>();
    }
    if (areaObj["name"].type() == data::json::value::TYPE_STRING) {
      area.name = areaObj["name"].unwrap<structs::string>();
    }

    if (areaObj["bounds_min"].type() == data::json::value::TYPE_ARRAY &&
        areaObj["bounds_max"].type() == data::json::value::TYPE_ARRAY) {
      math::vec3 bmin;
      math::vec3 bmax;
      if (data::json::parse<math::vec3>(&areaObj["bounds_min"], &bmin) &&
          data::json::parse<math::vec3>(&areaObj["bounds_max"], &bmax)) {
        area.bounds = geom::aabb(bmin, bmax);
      }
    }

    if (areaObj["neighbors"].type() == data::json::value::TYPE_ARRAY) {
      data::json::array& neighborsArr =
        areaObj["neighbors"].unwrap<data::json::array>();
      for (int ni = 0; ni < neighborsArr.size(); ni++) {
        if (neighborsArr[ni].type() == data::json::value::TYPE_NUMBER) {
          area.neighbors.push_back((_size)neighborsArr[ni].unwrap<double>());
        }
      }
    }

    if (areaObj["lights"].type() == data::json::value::TYPE_ARRAY) {
      data::json::array& lightsArr =
        areaObj["lights"].unwrap<data::json::array>();
      for (int li = 0; li < lightsArr.size(); li++) {
        if (lightsArr[li].type() == data::json::value::TYPE_STRING) {
          area.lights.push_back(lightsArr[li].unwrap<structs::string>());
        }
      }
    }

    if (area.id != cNPOS) {
      m_areas.push_back(area);
    }
  }
}

bool
visibility_graph::ensure_area(_size areaId,
                              const structs::string& name,
                              const geom::aabb& bounds)
{
  if (areaId == cNPOS) {
    return false;
  }

  for (int i = 0; i < m_areas.size(); ++i) {
    if (m_areas[i].id == areaId) {
      m_areas[i].bounds = bounds;
      if (name.getLength() > 0) {
        m_areas[i].name = name;
      }
      return true;
    }
  }

  visibility_area area;
  area.id = areaId;
  area.name = name;
  area.bounds = bounds;
  m_areas.push_back(area);
  return true;
}

void
visibility_graph::merge_from_json(const data::json::object& graphObj,
                                  const math::basis* worldTransform)
{
  data::json::value areasVal = graphObj["areas"];
  if (areasVal.type() != data::json::value::TYPE_ARRAY) {
    return;
  }

  data::json::array& areasArr = areasVal.unwrap<data::json::array>();
  for (int i = 0; i < areasArr.size(); ++i) {
    if (areasArr[i].type() != data::json::value::TYPE_OBJECT) {
      continue;
    }

    data::json::object& areaObj = areasArr[i].unwrap<data::json::object>();
    _size areaId = cNPOS;
    structs::string areaName = NULL_STR;
    geom::aabb bounds;

    if (areaObj["id"].type() == data::json::value::TYPE_NUMBER) {
      areaId = (_size)areaObj["id"].unwrap<double>();
    }
    if (areaObj["name"].type() == data::json::value::TYPE_STRING) {
      areaName = areaObj["name"].unwrap<structs::string>();
    }
    if (areaObj["bounds_min"].type() == data::json::value::TYPE_ARRAY &&
        areaObj["bounds_max"].type() == data::json::value::TYPE_ARRAY) {
      math::vec3 bmin;
      math::vec3 bmax;
      if (data::json::parse<math::vec3>(&areaObj["bounds_min"], &bmin) &&
          data::json::parse<math::vec3>(&areaObj["bounds_max"], &bmax)) {
        bounds = geom::aabb(bmin, bmax);
        if (worldTransform != NULL) {
          bounds = transform_aabb(*worldTransform, bounds);
        }
      }
    }

    if (areaId != cNPOS) {
      ensure_area(areaId, areaName, bounds);
    }
  }

  for (int i = 0; i < areasArr.size(); ++i) {
    if (areasArr[i].type() != data::json::value::TYPE_OBJECT) {
      continue;
    }

    data::json::object& areaObj = areasArr[i].unwrap<data::json::object>();
    if (areaObj["id"].type() != data::json::value::TYPE_NUMBER) {
      continue;
    }
    const _size areaId = (_size)areaObj["id"].unwrap<double>();
    if (areaObj["neighbors"].type() != data::json::value::TYPE_ARRAY) {
      continue;
    }

    data::json::array& neighborsArr =
      areaObj["neighbors"].unwrap<data::json::array>();
    for (int ni = 0; ni < neighborsArr.size(); ++ni) {
      if (neighborsArr[ni].type() == data::json::value::TYPE_NUMBER) {
        link_areas(areaId, (_size)neighborsArr[ni].unwrap<double>());
      }
    }
  }
}

void
visibility_graph::save_to_json(data::json::object* root) const
{
  if (root == NULL || m_areas.size() == 0) {
    return;
  }

  data::json::object graphObj;
  data::json::array areasArr;

  for (int i = 0; i < m_areas.size(); i++) {
    const visibility_area& area = m_areas[i];
    data::json::object areaObj;
    areaObj["id"] = data::json::value((double)area.id);
    if (area.name != NULL_STR) {
      areaObj["name"] = data::json::value(area.name.cstr());
    }

    data::json::array bminArr;
    bminArr.push(data::json::value((double)area.bounds.vmin().x));
    bminArr.push(data::json::value((double)area.bounds.vmin().y));
    bminArr.push(data::json::value((double)area.bounds.vmin().z));
    data::json::array bmaxArr;
    bmaxArr.push(data::json::value((double)area.bounds.vmax().x));
    bmaxArr.push(data::json::value((double)area.bounds.vmax().y));
    bmaxArr.push(data::json::value((double)area.bounds.vmax().z));
    areaObj["bounds_min"] = data::json::value(bminArr);
    areaObj["bounds_max"] = data::json::value(bmaxArr);

    data::json::array neighborsArr;
    for (int ni = 0; ni < area.neighbors.size(); ni++) {
      neighborsArr.push(data::json::value((double)area.neighbors[ni]));
    }
    areaObj["neighbors"] = data::json::value(neighborsArr);

    if (area.lights.size() > 0) {
      data::json::array lightsArr;
      for (int li = 0; li < area.lights.size(); li++) {
        if (area.lights[li].getLength() > 0) {
          lightsArr.push(data::json::value(area.lights[li].cstr()));
        }
      }
      if (lightsArr.size() > 0) {
        areaObj["lights"] = data::json::value(lightsArr);
      }
    }
    areasArr.push(data::json::value(areaObj));
  }

  graphObj["areas"] = data::json::value(areasArr);
  (*root)["visibility_graph"] = data::json::value(graphObj);
}

_size
visibility_graph::allocate_area_id() const
{
  _size maxId = 0;
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id > maxId) {
      maxId = m_areas[i].id;
    }
  }
  return maxId + 1;
}

int
visibility_graph::area_count() const
{
  return m_areas.size();
}

const visibility_area*
visibility_graph::area_at(int index) const
{
  if (index < 0 || index >= m_areas.size()) {
    return NULL;
  }
  return &m_areas[index];
}

bool
visibility_graph::set_area_bounds(_size areaId, const geom::aabb& bounds)
{
  visibility_area* area = NULL;
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id == areaId) {
      area = &m_areas[i];
      break;
    }
  }
  if (area == NULL) {
    return false;
  }
  area->bounds = bounds;
  return true;
}

bool
visibility_graph::set_area_name(_size areaId, const structs::string& name)
{
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id == areaId) {
      m_areas[i].name = name;
      return true;
    }
  }
  return false;
}

bool
visibility_graph::set_area_lights(_size areaId,
                                  const structs::list<structs::string>& lights)
{
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id == areaId) {
      m_areas[i].lights.clear_size();
      for (int li = 0; li < lights.size(); li++) {
        m_areas[i].lights.push_back(lights[li]);
      }
      return true;
    }
  }
  return false;
}

_size
visibility_graph::create_area(const structs::string& name,
                              const geom::aabb& bounds)
{
  visibility_area area;
  area.id = allocate_area_id();
  area.name = name;
  area.bounds = bounds;
  m_areas.push_back(area);
  return area.id;
}

bool
visibility_graph::remove_area(_size areaId)
{
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].id != areaId) {
      continue;
    }

    m_areas.removeAt(i);
    for (int j = 0; j < m_areas.size(); j++) {
      const structs::list<_size>::itt neighborIt =
        m_areas[j].neighbors.find(areaId);
      if (neighborIt != m_areas[j].neighbors.end()) {
        m_areas[j].neighbors.remove(neighborIt);
      }
    }
    return true;
  }
  return false;
}

void
visibility_graph::link_areas(_size areaA, _size areaB)
{
  if (areaA == areaB || areaA == cNPOS || areaB == cNPOS) {
    return;
  }

  for (int i = 0; i < m_areas.size(); i++) {
    visibility_area& area = m_areas[i];
    if (area.id == areaA) {
      if (!list_contains(area.neighbors, areaB)) {
        area.neighbors.push_back(areaB);
      }
    } else if (area.id == areaB) {
      if (!list_contains(area.neighbors, areaA)) {
        area.neighbors.push_back(areaA);
      }
    }
  }
}

void
visibility_graph::unlink_areas(_size areaA, _size areaB)
{
  if (areaA == areaB) {
    return;
  }

  for (int i = 0; i < m_areas.size(); i++) {
    visibility_area& area = m_areas[i];
    if (area.id == areaA || area.id == areaB) {
      const _size other = area.id == areaA ? areaB : areaA;
      const structs::list<_size>::itt neighborIt = area.neighbors.find(other);
      if (neighborIt != area.neighbors.end()) {
        area.neighbors.remove(neighborIt);
      }
    }
  }
}

_size
visibility_graph::find_area_at_point(const math::vec3& point) const
{
  for (int i = 0; i < m_areas.size(); i++) {
    if (m_areas[i].bounds.is_inside(point)) {
      return m_areas[i].id;
    }
  }
  return cNPOS;
}

void
visibility_graph::collect_active_areas(const math::vec3& point,
                                       structs::list<_size>& outAreas) const
{
  outAreas.clear_size();
  if (m_areas.size() == 0) {
    return;
  }

  for (int i = 0; i < m_areas.size(); i++) {
    const visibility_area& area = m_areas[i];
    if (!area.bounds.is_inside(point)) {
      continue;
    }

    if (!list_contains(outAreas, area.id)) {
      outAreas.push_back(area.id);
    }

    for (int ni = 0; ni < area.neighbors.size(); ni++) {
      const _size neighborId = area.neighbors[ni];
      if (!list_contains(outAreas, neighborId)) {
        outAreas.push_back(neighborId);
      }
    }
  }
}

bool
visibility_graph::is_area_in_active_set(_size areaId,
                                        const math::vec3& cameraPos) const
{
  if (areaId == cNPOS || m_areas.size() == 0) {
    return true;
  }

  structs::list<_size> activeAreas;
  collect_active_areas(cameraPos, activeAreas);
  if (activeAreas.size() == 0) {
    return true;
  }

  return list_contains(activeAreas, areaId);
}
