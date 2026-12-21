#ifndef ENGINE_GEOM_SPLINE_PATH_FOLLOWER_H_
#define ENGINE_GEOM_SPLINE_PATH_FOLLOWER_H_

#include "../../data/objects/components.h"

namespace geom {
namespace spline {

class spline_ctl;

// Moves its object along the spline of another object, and turns it to where
// it goes. The scene moves the followers once per frame (objects_graph::move_followers)
// and not once per physics step, so they go as smoothly as the screen.
class path_follower : public data::component
{
public:
  enum follow_mode
  {
    FOLLOW_ONCE = 0,
    FOLLOW_LOOP = 1,
    FOLLOW_PINGPONG = 2
  };

  path_follower();
  path_follower(const path_follower& orig);
  virtual ~path_follower();

  mCLONEABLE(geom::spline::path_follower);

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  // "dt" is the time of the frame.
  void move(float dt);

  // A finished follower that goes once starts again from the other end.
  void set_active(bool active);
  inline bool is_active() const { return m_active; }

  void set_speed(float newSpeed);
  void set_direction(float newDirection); // 1 or -1

  // NULL when there is no path
  data::game_object* path_object() const;
  void set_path_object(data::game_object* obj);

  // The object with the spline. If it is in another graph than the follower,
  // whoever deletes that graph has to clear this.
  data::g_object_id path_id;

  follow_mode mode;
  float speed;
  float accel; // 0: at full speed at once
  float decel; // 0: stops at once
  float current_speed;
  float distance; // from the start of the path
  float direction;

  // how many there are
  static int count();

private:
  spline_ctl* path_spline() const;
  void change_speed(float dt, float path_length);
  void change_distance(float dt, float path_length);
  void place_object(spline_ctl* path, float path_length);

  bool m_active;
};

} // namespace spline
} // namespace geom

#endif
