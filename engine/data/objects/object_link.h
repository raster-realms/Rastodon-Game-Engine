#ifndef ENGINE_DATA_GAME_OBJECT_LINK_H_
#define ENGINE_DATA_GAME_OBJECT_LINK_H_

#include "../../graphs/edge.h"
#include "./structs.h"


namespace data {

class game_object;
class objects_graph;

class object_link
  : public data::objects_graph_element
  , public graphs::edge
{
public:
  static object_link* get_from_id(const g_id& id);

  object_link(
    const data::g_object_id& idA,
    const data::g_object_id& idB,
    bool persistent = false);
  object_link(const object_link& oth);

  virtual ~object_link();

  virtual void soft_delete_link();

  void remove_refs();
  // `obj`, at one of its ends, is about to be deleted
  void detach(data::game_object* obj);

  void to_json(data::json::object* changes_obj) override;
  void from_json(data::json::object* changes_obj) override;

  mCLONEABLE(data::object_link);

  // graph edge
  virtual const structs::list<graphs::node*> neighbours(
    graphs::node* from) const;

  structs::string link_tag;
  // 0: both ways, else from A to B
  int dir;

  data::g_object_id m_id_A;
  data::g_object_id m_id_B;

  data::game_object* m_obj_A;
  data::game_object* m_obj_B;

  void on_post_elem_added(bool update = true) override;
  void on_post_elem_changed() override;
  void on_pre_elem_removed() override;

  void update_link_refs();

protected:
  void on_lifestate_set(bool silent) override;
};

} // namespace data

#endif