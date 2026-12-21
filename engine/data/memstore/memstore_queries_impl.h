#include "../bin/helpers.h"
#include "./memstore.h"

#include "../../structs/functions.h"

#include "../../scene/visual/core/material.h"

namespace data {

template<>
::scene::visual::mesh*
memstore::get_resource<::scene::visual::mesh>(const structs::string& resurl)
{
  const data::resource_ref ref = get_resource_ref(resurl);
  return ref.as_mesh();
}

template<>
::scene::visual::material*
memstore::get_resource<::scene::visual::material>(const structs::string& resurl)
{
  structs::string collname, resname;
  data::res_type restype;
  deconstruct_res_url(resurl, collname, resname, restype);

  ::scene::visual::material** found =
    data::memstore::global.materials_map[resname];
  return found != NULL ? *found : NULL;
}

}