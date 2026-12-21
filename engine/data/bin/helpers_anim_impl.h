#include "./helpers.h"

namespace data {

bool bin_read_anim(
    res::stream* binstream,
    structs::hashmap<structs::string, ::scene::animation*>& anims) {
  // read animation id
  structs::string animId;
  bin_read_string(binstream, animId);

  // read animation target id
  structs::string animTargetId;
  bin_read_string(binstream, animTargetId);

  // create animation instance
  ::scene::animation* animInst = new ::scene::animation();
  anims.set(animId, animInst);
  animInst->id = animId;
  animInst->targetId = animTargetId;

  // read number of keyframes
  uint32 nframes = 0;
  bin_read_number<uint32>(binstream, &nframes, 1);

  // read keyframes
  for (uint32 fi = 0; fi < nframes; fi++) {
    float timestamp_ = 0.0f;
    bin_read_number<float>(binstream, &timestamp_, 1);

    // add frame object to anim
    ::scene::animation::frame frameObj;
    frameObj.timestamp = timestamp_;

    animInst->frames.push_back(frameObj);
  }

  // read keyframe timestamps
  for (uint32 fi = 0; fi < nframes; fi++) {
    math::mat4 trans_;
    bin_read_number<float>(binstream, &trans_.e00, 16);
    animInst->frames[fi].transform = trans_;
    animInst->frames[fi].basis.set_pos(animInst->frames[fi].transform.getPos());
    animInst->frames[fi].basis.set_rot(animInst->frames[fi].transform.getRot());
  }

  return true;
}

}  // namespace data