#ifndef ENGINE_DATA_HELPERS_H_
#define ENGINE_DATA_HELPERS_H_

#include "../../ext.h"
#include "../../res.h"
#include "../../scene.h"
#include "./bin.h"

namespace data {

// bin
template <typename T>
void bin_read_number(res::stream* binstream, T* data, const uint32 len);
void bin_read_string(res::stream* binstream, structs::string& str);

// geoms
bool bin_read_mesh_geom(
    res::stream* binstream,
    structs::hashmap<structs::string, ::scene::visual::mesh*>& meshes,
    data::bin* bin);

// anims
bool bin_read_anim(
    res::stream* binstream,
    structs::hashmap<structs::string, ::scene::animation*>& anims);

// controllers
bool bin_read_ctrl(
    res::stream* binstream,
    structs::hashmap<structs::string, ::scene::armature_ctl*>& ctls,
    ::scene::armature_ctl*& outCtrl);

// scene
bool bin_read_scene(res::stream* binstream, data::bin* binobj,
                     ::scene::scene* scene);

}  // namespace data

#endif