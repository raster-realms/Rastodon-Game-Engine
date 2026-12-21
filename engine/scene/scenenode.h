#ifndef ENGINE_SCENE_SCENENODE_H_
#define ENGINE_SCENE_SCENENODE_H_

#include "../data/property.h"
#include "../data/objects.h"
#include "./animations/animation.h"

namespace scene {

class scene;
class scene_node : public data::component {
 public:
  scene_node(::scene::scene* actscene = NULL);
  scene_node(const scene_node& orig);

  virtual ~scene_node();

  // cloning
  mCLONEABLE(::scene::scene_node);

  inline void set_active_scene(::scene::scene* actscene = NULL) {
    m_active_scene = actscene;
  }
  inline ::scene::scene* get_active_scene() const { return m_active_scene; }

  ::scene::scene* m_active_scene;
};

}  // namespace scene

#endif