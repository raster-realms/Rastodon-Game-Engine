#include "./scenenode.h"
#include "./scene.h"

namespace scene {

  scene_node::scene_node(::scene::scene* actscene):
      data::component((uint32)data::component_type::COMP_SCENE_NODE)
    , m_active_scene(actscene)
  {}

  scene_node::scene_node(
    const scene_node& orig
  ):
      data::component(orig)
    , m_active_scene(orig.get_active_scene())
  {}

  scene_node::~scene_node() {}

}