#ifndef ENGINE_DATA_OBJECTS_OG_OG_INSTANCE_H_
#define ENGINE_DATA_OBJECTS_OG_OG_INSTANCE_H_

#include "../../../dll.h"
#include "../../../geom.h"
#include "../../objects.h"
#include "./og_definition.h"

namespace data {

class og_instance
  : public objects_graph
  , public data::component
{
public:
  og_instance(og_definition* definition, data::game_object* rootObj);
  og_instance(const og_instance& oth);

  ~og_instance();

  virtual structs::string get_id();

  int64 version;
  og_definition* definition;
  structs::string og_path;

  void connect_collider(geom::collider* coll);

  void on_post_object_added(game_object* obj, bool update = true) override;
  void on_post_object_changed(game_object* obj) override;

  virtual void update(const float dt);
  virtual void paused_update();

  bool regenerate();

  void to_json(data::json::object* changes_obj);
  void from_json(data::json::object* changes_obj);

  // A copy of an object of the definition that is in no graph yet.
  static data::game_object* new_object_from(const og_definition* def, int index);
  // Use these in the next copy_definition_data, instead of making them there.
  void take_prepared_objects(structs::list<data::game_object*>& objs);

  void copy_definition_data();
  void duplicate_from(const og_instance& source);

  void try_finish_load();

  void sync_instance_visuals(bool recomputeFromRoot = false);
  void sync_instance_transforms();

  void clear_subgraph();

  // Called before the objects of an instance are deleted, for whoever keeps
  // pointers to them (the gdk its ids).
  static ENGINE_DATA void (*before_objects_deleted)(og_instance* inst);

  // silent: as for set_alive
  void on_ctx_live_state_switch(bool livestat, bool silent = false);

  mCLONEABLE(data::og_instance);

  inline geom::collider* collider() const
  {
    if (m_collider_constructed) {
      return m_instance_collider;
    }
    return NULL;
  }

private:
  void drop_objects();
  void finish_nested_instances();
  void take_follower_paths(int idOffset);
  // what the file has as disabled
  void switch_off_disabled();
  void create_bodies();
  void drop_prepared_objects();

  structs::list<data::game_object*> m_prepared_objects;
  geom::container_tree* m_instance_container_tree;
  geom::collider* m_instance_collider;
  bool m_collider_constructed;
  int64 m_definition_mtime;
};

} // namespace data

#endif
