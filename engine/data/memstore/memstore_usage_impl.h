#ifndef ENGINE_DATA_MEMSTORE_USAGE_IMPL_H_
#define ENGINE_DATA_MEMSTORE_USAGE_IMPL_H_

#include "../../macros.h"
#include "./enums.h"
#include "../../structs.h"

namespace data {

struct memstore_usage_slots
{
  structs::list<bool> frame_mark;
  structs::list<bool> is_used;

  void clear()
  {
    frame_mark.clear();
    is_used.clear();
  }

  void note(_size index)
  {
    if (index == cNPOS) {
      return;
    }
    while (frame_mark.size() <= index) {
      frame_mark.push_back(false);
      is_used.push_back(false);
    }
    frame_mark[index] = true;
  }

  bool query(_size index) const
  {
    if (index == cNPOS || index >= is_used.size()) {
      return false;
    }
    return is_used[index];
  }

  void finalize_frame()
  {
    const _size n = frame_mark.size() > is_used.size() ? frame_mark.size()
                                                       : is_used.size();
    while (is_used.size() < n) {
      is_used.push_back(false);
    }
    while (frame_mark.size() < n) {
      frame_mark.push_back(false);
    }
    for (_size i = 0; i < n; ++i) {
      is_used[i] = frame_mark[i];
      frame_mark[i] = false;
    }
  }
};

struct memstore_usage_state
{
  memstore_usage_slots textures;
  memstore_usage_slots texture_fonts;
  memstore_usage_slots shader_codes;
  memstore_usage_slots shader_programs;
  memstore_usage_slots shaders;
  memstore_usage_slots screens;
  memstore_usage_slots materials;

  structs::list<memstore_usage_slots> bin_meshes;
  structs::list<memstore_usage_slots> bin_animations;
  structs::list<memstore_usage_slots> bin_controllers;

  void clear()
  {
    textures.clear();
    texture_fonts.clear();
    shader_codes.clear();
    shader_programs.clear();
    shaders.clear();
    screens.clear();
    materials.clear();
    bin_meshes.clear();
    bin_animations.clear();
    bin_controllers.clear();
  }

  memstore_usage_slots& bin_slots(structs::list<memstore_usage_slots>& list,
                                  _size binIndex)
  {
    while (list.size() <= binIndex) {
      list.push_back(memstore_usage_slots());
    }
    return list[binIndex];
  }

  const memstore_usage_slots* bin_slots_const(
    const structs::list<memstore_usage_slots>& list,
    _size binIndex) const
  {
    if (binIndex == cNPOS || binIndex >= list.size()) {
      return NULL;
    }
    return &list[binIndex];
  }

  memstore_usage_slots* slots_for(data::res_type type,
                                  _size binIndex,
                                  structs::list<memstore_usage_slots>*& binListOut)
  {
    binListOut = NULL;
    switch (type) {
      case data::res_type::RESTYPE_TEXTURE:
        return &textures;
      case data::res_type::RESTYPE_TEXTURE_FONT:
        return &texture_fonts;
      case data::res_type::RESTYPE_SHADER_CODE:
        return &shader_codes;
      case data::res_type::RESTYPE_SHADER_PROGRAM:
        return &shader_programs;
      case data::res_type::RESTYPE_SHADER:
        return &shaders;
      case data::res_type::RESTYPE_UI_SCREEN:
        return &screens;
      case data::res_type::RESTYPE_MATERIAL:
        return &materials;
      case data::res_type::RESTYPE_MESHES:
        binListOut = &bin_meshes;
        return NULL;
      case data::res_type::RESTYPE_ANIMATIONS:
        binListOut = &bin_animations;
        return NULL;
      case data::res_type::RESTYPE_CONTROLLERS:
        binListOut = &bin_controllers;
        return NULL;
      default:
        return NULL;
    }
  }

  void note(data::res_type type, _size resid, _size binIndex)
  {
    structs::list<memstore_usage_slots>* binList = NULL;
    memstore_usage_slots* direct = slots_for(type, binIndex, binList);
    if (direct != NULL) {
      direct->note(resid);
      return;
    }
    if (binList != NULL && binIndex != cNPOS) {
      bin_slots(*binList, binIndex).note(resid);
    }
  }

  bool query(data::res_type type, _size resid, _size binIndex) const
  {
    const structs::list<memstore_usage_slots>* binList = NULL;
    const memstore_usage_slots* direct =
      slots_for_const(type, binIndex, binList);
    if (direct != NULL) {
      return direct->query(resid);
    }
    if (binList != NULL && binIndex != cNPOS) {
      const memstore_usage_slots* slot = bin_slots_const(*binList, binIndex);
      if (slot == NULL) {
        return false;
      }
      return slot->query(resid);
    }
    return false;
  }

  const memstore_usage_slots* slots_for_const(
    data::res_type type,
    _size binIndex,
    const structs::list<memstore_usage_slots>*& binListOut) const
  {
    binListOut = NULL;
    switch (type) {
      case data::res_type::RESTYPE_TEXTURE:
        return &textures;
      case data::res_type::RESTYPE_TEXTURE_FONT:
        return &texture_fonts;
      case data::res_type::RESTYPE_SHADER_CODE:
        return &shader_codes;
      case data::res_type::RESTYPE_SHADER_PROGRAM:
        return &shader_programs;
      case data::res_type::RESTYPE_SHADER:
        return &shaders;
      case data::res_type::RESTYPE_UI_SCREEN:
        return &screens;
      case data::res_type::RESTYPE_MATERIAL:
        return &materials;
      case data::res_type::RESTYPE_MESHES:
        binListOut = &bin_meshes;
        return NULL;
      case data::res_type::RESTYPE_ANIMATIONS:
        binListOut = &bin_animations;
        return NULL;
      case data::res_type::RESTYPE_CONTROLLERS:
        binListOut = &bin_controllers;
        return NULL;
      default:
        return NULL;
    }
  }

  void finalize_frame()
  {
    textures.finalize_frame();
    texture_fonts.finalize_frame();
    shader_codes.finalize_frame();
    shader_programs.finalize_frame();
    shaders.finalize_frame();
    screens.finalize_frame();
    materials.finalize_frame();

    for (_size bi = 0; bi < bin_meshes.size(); ++bi) {
      bin_meshes[bi].finalize_frame();
    }
    for (_size bi = 0; bi < bin_animations.size(); ++bi) {
      bin_animations[bi].finalize_frame();
    }
    for (_size bi = 0; bi < bin_controllers.size(); ++bi) {
      bin_controllers[bi].finalize_frame();
    }
  }
};

} // namespace data

#endif
