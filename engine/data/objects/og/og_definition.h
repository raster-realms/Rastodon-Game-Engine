#ifndef ENGINE_DATA_OBJECTS_OG_OG_DEFINITION_H_
#define ENGINE_DATA_OBJECTS_OG_OG_DEFINITION_H_

#include "../../../dll.h"
#include "../../load_steps.h"
#include "../../objects.h"
#include "../../../game/og/structs.h"

namespace data {

class og_definition : public objects_graph
{
public:
  og_definition(const structs::string& storagePath);
  virtual ~og_definition();

  virtual structs::string get_id();

  // `preparedObjs`: what og_instance::new_object_from has made of every object
  // of this definition, they are taken.
  void create_instance(data::game_object* rootObj,
                       structs::list<data::game_object*>* preparedObjs = NULL);

  static og_definition* get_or_load(const structs::string& ogPath);
  // NULL when it isn't loaded, or when its file has changed since
  static og_definition* find_loaded(const structs::string& storagePath);
  // To load it step by step. NULL when it is loaded, or among the `steps`.
  // Without assets: for a file whose assets are loaded already ("preloads").
  static load_task* new_load_task(const structs::string& ogPath,
                                  bool loadAssets,
                                  const load_steps& steps);
  static void release_cache();
  static structs::string resolve_storage_path(const structs::string& ogPath);

  int version;
  int64 file_mtime;
  structs::string storage_path;

  const data::json::object* drawinst_for(int objectIndex) const;
  const data::json::object* visibility_volume_for(int objectIndex) const;
  // see create_object_body
  const data::json::object* physics_for(int objectIndex) const;
  const data::json::object* visibility_graph_json() const;
  // by its name in "disabled_components"
  bool component_disabled(int objectIndex, const char* name) const;

private:
  structs::list<data::json::object> m_object_drawinst;
  structs::list<data::json::object> m_object_visibility_volume;
  structs::list<data::json::object> m_object_physics;
  structs::list<structs::list<structs::string>> m_object_disabled;
  data::json::object m_visibility_graph;

  friend class og_load_task;
  void add_object_from_json(data::json::object& objectJson);
  void add_link_from_json(data::json::object& linkJson, int index);
  void resolve_ids();

  static ENGINE_DATA structs::hashmap<structs::string, og_definition*> s_cache;
};

} // namespace data

#endif
