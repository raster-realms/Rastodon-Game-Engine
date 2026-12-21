#include "./animator.h"

#include "./object.h"

#include "../../scene/animations/animation.h"

namespace data {

animator::animator()
  : component((uint32)component_type::COMP_ANIMATOR)
  , playing(false)
  , time(0.0f)
  , speed(1.0f)
  , loop(false)
  , frame_start(-1)
  , frame_end(-1)
  , targets_dirty(true)
{
}

animator::animator(const animator& oth)
  : component((uint32)component_type::COMP_ANIMATOR)
  , clips(oth.clips)
  , target_queries(oth.target_queries)
  , active_clip(oth.active_clip)
  , playing(oth.playing)
  , time(oth.time)
  , speed(oth.speed)
  , loop(oth.loop)
  , frame_start(oth.frame_start)
  , frame_end(oth.frame_end)
  , cached_targets(oth.cached_targets)
  , targets_dirty(oth.targets_dirty)
{
}

animator::~animator() {}

void
animator::init()
{
  refresh_targets();
  apply_playback();
}

void
animator::refresh_targets()
{
  cached_targets.clear();
  if (ctx == NULL) {
    targets_dirty = false;
    return;
  }
  for (int qi = 0; qi < target_queries.size(); ++qi) {
    const structs::list<animatable_target> resolved =
        resolve_animatable_targets(ctx, target_queries[qi], 0);
    for (int ti = 0; ti < resolved.size(); ++ti) {
      cached_targets.push_back(resolved[ti]);
    }
  }
  targets_dirty = false;
}

float
animator::clip_duration(const structs::string& anim_id) const
{
  float duration = 0.0f;
  for (int ti = 0; ti < cached_targets.size(); ++ti) {
    ::scene::animation* anim = cached_targets[ti].find_animation_by_id(anim_id);
    if (anim != NULL && anim->num_keyframes() > 0) {
      const float end_t = anim->frames[anim->num_keyframes() - 1].timestamp;
      if (end_t > duration) {
        duration = end_t;
      }
    }
  }
  return duration;
}

void
animator::apply_playback()
{
  const structs::string* anim_id_ptr = clips.get(active_clip);
  if (ctx == NULL || active_clip.is_empty() || anim_id_ptr == NULL) {
    return;
  }
  if (anim_id_ptr->is_empty()) {
    return;
  }
  const structs::string& anim_id = *anim_id_ptr;

  for (int ti = 0; ti < cached_targets.size(); ++ti) {
    animatable_target& target = cached_targets[ti];
    ::scene::animation* anim = target.find_animation_by_id(anim_id);
    if (anim == NULL || anim->num_keyframes() == 0) {
      continue;
    }

    if (frame_start >= 0 && frame_end >= 0) {
      const uint32 starti = (uint32)frame_start;
      const uint32 endi = (uint32)frame_end;
      float t = 0.0f;
      const float duration = clip_duration(anim_id);
      if (duration > 0.0f) {
        t = time / duration;
      }
      target.set_anim_frame(starti, endi, t);
    } else {
      target.set_anim_time(time);
    }
  }
}

void
animator::play(const structs::string& clip_name, bool restart)
{
  if (clips.get(clip_name) == NULL) {
    return;
  }
  if (restart || active_clip != clip_name) {
    time = 0.0f;
  }
  active_clip = clip_name;
  playing = true;
  targets_dirty = true;
  if (ctx != NULL) {
    ctx->set_is_updated(true, true);
    ctx->object_type = game_object::OBJTYPE_ANIM_STATIC;
  }
}

void
animator::stop()
{
  playing = false;
}

void
animator::update(const float dt)
{
  if (targets_dirty) {
    refresh_targets();
  }
  const structs::string* anim_id_ptr = clips.get(active_clip);
  if (!playing || active_clip.is_empty() || anim_id_ptr == NULL) {
    return;
  }

  const structs::string& anim_id = *anim_id_ptr;
  time += dt * speed;

  const float duration = clip_duration(anim_id);
  if (duration > 0.0f && time >= duration) {
    if (loop) {
      while (time >= duration) {
        time -= duration;
      }
    } else {
      time = duration;
      playing = false;
    }
  }

  apply_playback();

  if (playing && ctx != NULL) {
    ctx->set_is_updated(true, true);
  }
}

void
animator::paused_update() {}

static void
parse_clip_table(data::json::object& clips_obj,
                 structs::hashmap<structs::string, structs::string>& out)
{
  out.clear();
  for (int pi = 0; pi < clips_obj.size(); ++pi) {
    const structs::string& key = clips_obj.map().keys()[pi];
    const data::json::value& val = clips_obj[key];
    if (val.type() != data::json::value::TYPE_STRING) {
      continue;
    }
    out.set(key, val.unwrap<structs::string>());
  }
}

void
animator::to_json(data::json::object* changes_obj)
{
  if (clips.size() > 0) {
    data::json::object clips_obj;
    for (int ki = 0; ki < clips.size(); ++ki) {
      const structs::pair<structs::string&, structs::string&> kv =
          clips.keyval(ki);
      clips_obj[kv.first] = data::json::value(kv.second);
    }
    (*changes_obj)["clips"] = data::json::value(clips_obj);
  }
  if (target_queries.size() > 0) {
    data::json::array queries_arr;
    for (int qi = 0; qi < target_queries.size(); ++qi) {
      queries_arr.push(target_queries[qi]);
    }
    (*changes_obj)["target_queries"] = data::json::value(queries_arr);
  }
  if (!active_clip.is_empty()) {
    (*changes_obj)["clip"] = data::json::value(active_clip);
  }
  if (playing) {
    (*changes_obj)["playing"] = data::json::value(true);
  }
  if (time != 0.0f) {
    (*changes_obj)["time"] = data::json::value(time);
  }
  if (speed != 1.0f) {
    (*changes_obj)["speed"] = data::json::value(speed);
  }
  if (loop) {
    (*changes_obj)["loop"] = data::json::value(true);
  }
  if (frame_start >= 0) {
    (*changes_obj)["frame_start"] = data::json::value(frame_start);
  }
  if (frame_end >= 0) {
    (*changes_obj)["frame_end"] = data::json::value(frame_end);
  }
}

void
animator::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["clips"].type() == data::json::value::TYPE_OBJECT) {
    parse_clip_table((*changes_obj)["clips"].unwrap<data::json::object>(),
                     clips);
  }
  if ((*changes_obj)["target_queries"].type() ==
      data::json::value::TYPE_ARRAY) {
    target_queries.clear();
    const data::json::array& arr =
        (*changes_obj)["target_queries"].unwrap<data::json::array>();
    for (int qi = 0; qi < arr.size(); ++qi) {
      if (arr[qi].type() == data::json::value::TYPE_STRING) {
        target_queries.push_back(arr[qi].unwrap<structs::string>());
      }
    }
  }
  if ((*changes_obj)["clip"].type() == data::json::value::TYPE_STRING) {
    active_clip = (*changes_obj)["clip"].unwrap<structs::string>();
  }
  if ((*changes_obj)["playing"].type() == data::json::value::TYPE_BOOLEAN) {
    playing = (*changes_obj)["playing"].unwrap<bool>();
  }
  if ((*changes_obj)["time"].type() == data::json::value::TYPE_NUMBER) {
    time = (float)(*changes_obj)["time"].unwrap<double>();
  }
  if ((*changes_obj)["speed"].type() == data::json::value::TYPE_NUMBER) {
    speed = (float)(*changes_obj)["speed"].unwrap<double>();
  }
  if ((*changes_obj)["loop"].type() == data::json::value::TYPE_BOOLEAN) {
    loop = (*changes_obj)["loop"].unwrap<bool>();
  }
  if ((*changes_obj)["frame_start"].type() == data::json::value::TYPE_NUMBER) {
    frame_start = (int)(*changes_obj)["frame_start"].unwrap<double>();
  }
  if ((*changes_obj)["frame_end"].type() == data::json::value::TYPE_NUMBER) {
    frame_end = (int)(*changes_obj)["frame_end"].unwrap<double>();
  }
  targets_dirty = true;
}

}  // namespace data
