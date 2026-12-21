#ifndef ENGINE_SCENE_VISUAL_M3D_MATERIAL_H_
#define ENGINE_SCENE_VISUAL_M3D_MATERIAL_H_

namespace scene {
namespace visual {

class material;

// Gives a material with the shader "m3d" (shaders/pipelines/deferred/mesh/m3d.frag, for the
// materials of m3d models) everything the shader asks for and the material
// does not have: a uniform that is not set keeps what the material
// drawn before it set. To call after its values or textures change; does
// nothing to materials with another shader.
void complete_m3d_material(material* mat);

}
}

#endif
