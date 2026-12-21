#ifndef ENGINE_DATA_OBJECTS_ANIMATOR_H_
#define ENGINE_DATA_OBJECTS_ANIMATOR_H_

#include "./animatable_targets.h"
#include "./components.h"

namespace data {

class animator : public component {
 public:
  animator();
  animator(const animator& oth);
  virtual ~animator();

  mCLONEABLE(data::animator);

  virtual void init();
  virtual void update(const float dt);
  virtual void paused_update();

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

  void play(const structs::string& clip_name, bool restart = true);
  void stop();

  structs::hashmap<structs::string, structs::string> clips;
  structs::list<structs::string> target_queries;

  structs::string active_clip;
  bool playing;
  float time;
  float speed;
  bool loop;
  int frame_start;
  int frame_end;

 protected:
  void refresh_targets();
  void apply_playback();
  float clip_duration(const structs::string& anim_id) const;

  structs::list<animatable_target> cached_targets;
  bool targets_dirty;
};

}  // namespace data

#endif
