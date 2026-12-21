#include "./og_definition.h"

#include "../../../geom/spline/path_follower.h"
#include "./og_instance.h"
#include "../object_link.h"

#include "../../../conf.h"
#include "../../../game/og/og_helpers.h"
#include "../../../macros.h"
#include "../../../platf/functions.h"
#include "../../../settings.h"
#include "../../memstore/assets.h"

#include <string.h>

namespace data {

structs::hashmap<structs::string, og_definition*> og_definition::s_cache;

og_definition::og_definition(const structs::string& storagePath)
  : objects_graph(NULL)
  , version(1)
  , file_mtime(0)
  , storage_path(storagePath)
{
}

og_definition::~og_definition() {}

const data::json::object*
og_definition::drawinst_for(int objectIndex) const
{
  if (objectIndex < 0 || objectIndex >= m_object_drawinst.size()) {
    return NULL;
  }
  const data::json::object& stored = m_object_drawinst[objectIndex];
  if (stored.size() == 0) {
    return NULL;
  }
  return &stored;
}

const data::json::object*
og_definition::visibility_volume_for(int objectIndex) const
{
  if (objectIndex < 0 || objectIndex >= m_object_visibility_volume.size()) {
    return NULL;
  }
  const data::json::object& stored = m_object_visibility_volume[objectIndex];
  if (stored.size() == 0) {
    return NULL;
  }
  return &stored;
}

const data::json::object*
og_definition::physics_for(int objectIndex) const
{
  if (objectIndex < 0 || objectIndex >= m_object_physics.size() ||
      m_object_physics[objectIndex].size() == 0) {
    return NULL;
  }
  return &m_object_physics[objectIndex];
}

const data::json::object*
og_definition::visibility_graph_json() const
{
  if (m_visibility_graph.size() == 0) {
    return NULL;
  }
  return &m_visibility_graph;
}

bool
og_definition::component_disabled(int objectIndex, const char* name) const
{
  if (objectIndex < 0 || objectIndex >= m_object_disabled.size()) {
    return false;
  }
  const structs::list<structs::string>& names = m_object_disabled[objectIndex];
  for (int i = 0; i < names.size(); ++i) {
    if (names[i] == name) {
      return true;
    }
  }
  return false;
}

void
og_definition::create_instance(data::game_object* rootObj,
                               structs::list<data::game_object*>* preparedObjs)
{
  if (rootObj == NULL) {
    return;
  }
  data::og_instance* ogInst = new data::og_instance(this, NULL);
  if (preparedObjs != NULL) {
    ogInst->take_prepared_objects(*preparedObjs);
  }
  rootObj->set(ogInst, true, true);
  ogInst->regenerate();
}

structs::string
og_definition::get_id()
{
  return storage_path;
}

structs::string
og_definition::resolve_storage_path(const structs::string& ogPath)
{
  if (ogPath.getLength() == 0) {
    return NULL_STR;
  }

  const char* c = ogPath.cstr();
  if (c[0] == '/' || (ogPath.getLength() > 1 && c[1] == ':')) {
    return ogPath;
  }

  if (global_settings != NULL) {
    const structs::string& dataDir = global_settings->data_dir;
    if (dataDir.getLength() > 0 && ogPath.getLength() >= dataDir.getLength() &&
        platf::strncmp(
          ogPath.cstr(), dataDir.cstr(), dataDir.getLength()) == 0) {
      return ogPath;
    }
  }

  structs::string leaf = ogPath;
  const _size len = leaf.getLength();
  if (len < 3 || leaf.cstr()[len - 3] != '.' || leaf.cstr()[len - 2] != 'o' ||
      leaf.cstr()[len - 1] != 'g') {
    leaf += OG_EXTENSION;
  }

  if (global_settings == NULL) {
    return leaf;
  }
  // "x.og" is taken from the ogs folder, "other/x.og" from the data folder if it
  // isn't there
  const structs::string inOgs = global_settings->data_dir + "ogs/" + leaf;
  if (strchr(leaf.cstr(), '/') != NULL && !platf::fileExists(inOgs.cstr())) {
    const structs::string inData = global_settings->data_dir + leaf;
    if (platf::fileExists(inData.cstr())) {
      return inData;
    }
  }
  return inOgs;
}

// A file counts its objects from 1 and names the graph after itself, so the ids
// are resolved here and not by from_json, which looks graphs up by their name.
static g_object_id
take_link_end(data::json::object& linkObj, const char* key, og_definition* def)
{
  data::json::value& val = linkObj[key];
  if (val.type() != data::json::value::TYPE_ARRAY) {
    return NULL_GOID;
  }
  data::json::array& ends = val.unwrap<data::json::array>();
  if (ends.size() == 0 || ends[0].type() != data::json::value::TYPE_NUMBER) {
    return NULL_GOID;
  }
  const int fileId = (int)ends[0].unwrap<data::json::number>();
  val = data::json::value();
  if (fileId < 1 || fileId > (int)def->objects().size()) {
    return NULL_GOID;
  }
  return g_object_id((_size)(fileId - 1), def);
}

// Reads the file of a definition: its assets, then its objects and links one by
// one. A nested og is read before the object that uses it.
class og_load_task : public load_task
{
public:
  og_load_task(const structs::string& storagePath, bool loadAssets)
    : m_def(new og_definition(storagePath))
    , m_load_assets(loadAssets)
    , m_json(NULL)
    , m_object(0)
    , m_link(0)
    , m_nested_ready(false)
  {
    og_path = storagePath;
    ok = false;
  }
  ~og_load_task()
  {
    mSAFE_DELETE(m_json);
    mSAFE_DELETE(m_def);
  }

  bool step(load_steps& steps) override
  {
    if (m_json == NULL) {
      return open(steps);
    }

    data::json::value& objects = (*m_json)["objects"];
    if (objects.type() != data::json::value::TYPE_ARRAY) {
      return false;
    }
    data::json::array& objectsArr = objects.unwrap<data::json::array>();
    while (m_object < (int)objectsArr.size()) {
      data::json::value& object = objectsArr[m_object];
      if (object.type() != data::json::value::TYPE_OBJECT) {
        m_object++;
        continue;
      }
      data::json::object& objectJson = object.unwrap<data::json::object>();
      if (!m_nested_ready) {
        m_nested_ready = true;
        if (start_nested_og(steps, objectJson)) {
          return true;
        }
      }
      PROPERTIES_DO_SILENT({ m_def->add_object_from_json(objectJson); });
      m_object++;
      m_nested_ready = false;
      return true;
    }

    data::json::value& links = (*m_json)["links"];
    if (links.type() == data::json::value::TYPE_ARRAY) {
      data::json::array& linksArr = links.unwrap<data::json::array>();
      while (m_link < (int)linksArr.size()) {
        data::json::value& link = linksArr[m_link++];
        if (link.type() == data::json::value::TYPE_OBJECT) {
          PROPERTIES_DO_SILENT({
            m_def->add_link_from_json(link.unwrap<data::json::object>(),
                                      m_link - 1);
          });
          return true;
        }
      }
    }

    m_def->resolve_ids();
    m_def->root_object()->set_is_updated(true);
    // somebody else can have loaded the file since this task has begun
    if (og_definition::find_loaded(og_path) == NULL) {
      og_definition::s_cache.set(og_path, m_def);
      m_def = NULL;
    }
    ok = true;
    return false;
  }

private:
  bool open(load_steps& steps)
  {
    int64 mtime = 0;
    if (platf::file_modification_time(og_path.cstr(), &mtime)) {
      m_def->file_mtime = mtime;
    }

    const og_file_binding binding(og_path, 0);
    structs::string* fileStr = NULL;
    if (!read_file_from_og(binding, OG_ROOT_GRAPH_JSON, fileStr)) {
      return false;
    }
    data::json::parse(*fileStr, m_json);
    mSAFE_DELETE(fileStr);
    if (m_json == NULL) {
      return false;
    }

    if ((*m_json)["version"].type() == data::json::value::TYPE_NUMBER) {
      m_def->version =
        (int)(*m_json)["version"].unwrap<data::json::number>();
    }
    if ((*m_json)["visibility_graph"].type() ==
        data::json::value::TYPE_OBJECT) {
      m_def->m_visibility_graph =
        (*m_json)["visibility_graph"].unwrap<data::json::object>();
    }

    if (m_load_assets) {
      structs::list<structs::string> openFiles;
      openFiles.push_back(og_path);
      steps.push(data::new_load_assets_task(*m_json, og_path, openFiles));
    }
    return true;
  }

  // True when the og nested by this object has to be read first.
  bool start_nested_og(load_steps& steps, data::json::object& objectJson)
  {
    if (objectJson["og_instance"].type() != data::json::value::TYPE_OBJECT) {
      return false;
    }
    data::json::value& nested =
      objectJson["og_instance"].unwrap<data::json::object>()["og"];
    if (nested.type() != data::json::value::TYPE_STRING) {
      return false;
    }
    const structs::string path =
      og_definition::resolve_storage_path(nested.unwrap<structs::string>());
    if (steps.is_loading_og(path)) {
      mLOG(platf::log_type::ERROR,
           "\"%s\" nests \"%s\", which nests it in turn. Left out.",
           og_path.cstr(),
           path.cstr());
      objectJson["og_instance"] = data::json::value();
      return false;
    }
    load_task* task = og_definition::new_load_task(path, true, steps);
    if (task == NULL) {
      return false;
    }
    steps.push(task);
    return true;
  }

  og_definition* m_def;
  bool m_load_assets;
  data::json::object* m_json;
  int m_object, m_link; // the next ones
  bool m_nested_ready;  // for the next object
};

static data::json::object
take_object(data::json::object& from, const char* key)
{
  data::json::value& val = from[key];
  return val.type() == data::json::value::TYPE_OBJECT
           ? val.unwrap<data::json::object>()
           : data::json::object();
}

// The og editor keeps its collider settings in "ogedit_collider". It writes the
// "collider" too, but older files have an empty container there.
static void
take_editor_collider(data::json::object& objectJson)
{
  data::json::object from = take_object(objectJson, "ogedit_collider");
  if (from["type"].type() != data::json::value::TYPE_STRING) {
    return;
  }
  const structs::string type = from["type"].unwrap<structs::string>();
  if (type == "none") {
    objectJson["collider"] = data::json::value();
    return;
  }
  data::json::object constr;
  data::json::array args;
  math::vec3 size(0.5f);
  if (type == "mesh") {
    constr["type"] = "proxy";
    args.push(true);
  } else {
    const bool box = type == "box";
    const char* keys[3] = { box ? "x" : "radius",
                            box ? "y" : "radius",
                            box ? "z" : (type == "cylinder" ? "height" : "radius") };
    float* to[3] = { &size.x, &size.y, &size.z };
    for (int i = 0; i < 3; ++i) {
      if (from[keys[i]].type() == data::json::value::TYPE_NUMBER) {
        *to[i] = (float)from[keys[i]].unwrap<double>();
      }
    }
    constr["type"] = box ? "box_collider"
                         : (type == "cylinder" ? "cylinder_collider"
                                               : "sphere_collider");
    data::json::value sizeJson;
    data::json::to_json(size, &sizeJson);
    args.push(sizeJson);
  }
  constr["args"] = args;
  data::json::object collider;
  collider["*"] = constr;
  objectJson["collider"] = collider;
}

void
og_definition::add_object_from_json(data::json::object& objectJson)
{
  take_editor_collider(objectJson);

  data::game_object::game_obj_type objType = data::game_object::OBJTYPE_STATIC;
  if (objectJson["type"].type() != data::json::value::TYPE_NIL) {
    objType = (data::game_object::game_obj_type)objectJson["type"]
                .unwrap<data::json::number>();
  }

  m_object_drawinst.push_back(take_object(objectJson, "drawinst"));
  m_object_visibility_volume.push_back(
    take_object(objectJson, "visibility_volume"));
  m_object_physics.push_back(take_object(objectJson, "physbody"));

  structs::list<structs::string> disabled;
  data::json::value& disabledJson = objectJson["disabled_components"];
  if (disabledJson.type() == data::json::value::TYPE_ARRAY) {
    data::json::array& names = disabledJson.unwrap<data::json::array>();
    for (int i = 0; i < names.size(); ++i) {
      if (names[i].type() == data::json::value::TYPE_STRING) {
        disabled.push_back(names[i].unwrap<structs::string>());
      }
    }
  }
  m_object_disabled.push_back(disabled);

  data::game_object* newObj = new data::game_object(data::NULL_GOID, objType);
  add_game_object(newObj);
  newObj->from_json(&objectJson);

  if (objectJson["life_state"].type() == data::json::value::TYPE_NIL) {
    newObj->set_lifestate(data::life_state(true), true);
  }
}

void
og_definition::add_link_from_json(data::json::object& linkJson, int index)
{
  data::object_link* newLink =
    new data::object_link(data::NULL_GOID, data::NULL_GOID, true);
  const g_object_id idA = take_link_end(linkJson, "A", this);
  const g_object_id idB = take_link_end(linkJson, "B", this);
  if (idA == NULL_GOID || idB == NULL_GOID) {
    mLOG(platf::log_type::ERROR,
         "\"%s\": link %d has no object at one end.",
         storage_path.cstr(),
         index);
    mSAFE_DELETE(newLink);
    return;
  }
  newLink->from_json(&linkJson);
  newLink->m_id_A = idA;
  newLink->m_id_B = idB;
  add_object_link(newLink);
  if (linkJson["life_state"].type() == data::json::value::TYPE_NIL) {
    newLink->set_lifestate(data::life_state(true), true);
  }
  newLink->update_link_refs();
}

// The file counts its objects from 1.
void
og_definition::resolve_ids()
{
  const int nObjs = objects().size();
  for (int i = 0; i < nObjs; ++i) {
    data::game_object* obj = objects()[i];
    if (obj == NULL) {
      continue;
    }
    data::g_object_id parentId = obj->parent_id();
    if (parentId.i != cNPOS && parentId.i > 0 && parentId.i <= (_size)nObjs) {
      parentId.i -= 1;
      parentId.graph = this;
      parentId.gtype = data::g_type::GTYPE_OBJECT;
      obj->change_parent(parentId);
    }
    geom::spline::path_follower* follower = obj->path_follower().ref();
    if (follower != NULL && follower->path_id.i != cNPOS) {
      follower->path_id.i -= 1; // (0, for no path, becomes cNPOS)
    }
  }
}

og_definition*
og_definition::find_loaded(const structs::string& storagePath)
{
  og_definition** cached = s_cache.get(storagePath);
  if (cached == NULL || *cached == NULL) {
    return NULL;
  }
  int64 mtime = 0;
  if (platf::file_modification_time(storagePath.cstr(), &mtime) &&
      mtime == (*cached)->file_mtime) {
    return *cached;
  }
  mSAFE_DELETE(*cached);
  s_cache.remove(storagePath);
  return NULL;
}

load_task*
og_definition::new_load_task(const structs::string& ogPath,
                             bool loadAssets,
                             const load_steps& steps)
{
  const structs::string storagePath = resolve_storage_path(ogPath);
  if (storagePath.getLength() == 0 || find_loaded(storagePath) != NULL ||
      steps.is_loading_og(storagePath)) {
    return NULL;
  }
  return new og_load_task(storagePath, loadAssets);
}

og_definition*
og_definition::get_or_load(const structs::string& ogPath)
{
  const structs::string storagePath = resolve_storage_path(ogPath);
  if (storagePath.getLength() == 0) {
    return NULL;
  }
  og_definition* loaded = find_loaded(storagePath);
  if (loaded != NULL) {
    return loaded;
  }
  load_steps steps;
  steps.push(new og_load_task(storagePath, true));
  return steps.run() ? find_loaded(storagePath) : NULL;
}

void
og_definition::release_cache()
{
  const structs::list<structs::string>& keys = s_cache.keys();
  for (int i = 0; i < keys.size(); ++i) {
    og_definition** slot = s_cache.get(keys[i]);
    if (slot != NULL && *slot != NULL) {
      mSAFE_DELETE(*slot);
    }
  }
  s_cache.clear();
}

} // namespace data
