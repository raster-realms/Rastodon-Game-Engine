#include "./assets.h"
#include <engine/rend/gl_constants.h>
#include "./assets_reload_stale_impl.h"

namespace data {

bool
load_shadercodes(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["shadercodes"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  data::json::array& scodes_ =
    assetsObj["shadercodes"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int itt = 0; itt < scodes_.size(); itt++) {
    data::json::object& scodeobj = scodes_[itt].unwrap<data::json::object>();

    // parse name
    structs::string& shadname = scodeobj["name"].unwrap<structs::string>();
    present.set(shadname, true);

    // parse vert filename
    structs::string& filename = scodeobj["file"].unwrap<structs::string>();

    // determine shader code type
    structs::string& codetype = scodeobj["type"].unwrap<structs::string>();
    uint32 codeTyp = rend::consts::NONE;
    if (codetype == "frag") {
      codeTyp = rend::consts::FRAGMENT_SHADER;
    } else if (codetype == "vert") {
      codeTyp = rend::consts::VERTEX_SHADER;
    } else {
      ASSERT(false);
      return false;
    }

    // compile defines
    structs::hashmap<structs::string, structs::string> compileDefinesMap;
    if (scodeobj["defines"].type() == data::json::value::TYPE_OBJECT) {
      data::json::object& jsonDefinesMap =
        scodeobj["defines"].unwrap<data::json::object>();
      for (int i = 0; i < jsonDefinesMap.size(); ++i) {
        const structs::string& defineKey = jsonDefinesMap.map().keys()[i];
        const data::json::value& defineVal = jsonDefinesMap.map().values()[i];
        ONLY_DEBUG(const data::json::value::Type defineValType =
                     jsonDefinesMap[defineKey].type();)
        // Only primitive types allowed.
        ASSERT(defineValType != data::json::value::TYPE_NIL &&
               defineValType != data::json::value::TYPE_ARRAY &&
               defineValType != data::json::value::TYPE_OBJECT);
        compileDefinesMap.set(defineKey, defineVal.as_string());
      }
    }

    // for indstanced rendering
    bool forInstancedRendering = false;
    if (scodeobj["instanced_rendering"].type() != data::json::value::TYPE_NIL) {
      forInstancedRendering = scodeobj["instanced_rendering"].unwrap<bool>();
    }

    const structs::string shaderCodeFileName=
      resolve_asset_full_filename(filename, largs);
    if (shaderCodeFileName.is_empty()) {
      return false;
    }
    stored_resource<gl::shader_code>** existingCode =
      largs.store->shader_codes[shadname];
    if (existingCode != NULL) {
      (*existingCode)->get()->reload(shaderCodeFileName);
      (*existingCode)->is_stale = false;
      (*existingCode)->owning_assets_file = largs.parent_filename;
      continue;
    }
    if (!largs.store->load_shader_code(shadname,
                                       shaderCodeFileName,
                                       codeTyp,
                                       forInstancedRendering,
                                       compileDefinesMap)) {
      return false;
    }
    stored_resource<gl::shader_code>** addedCode =
      largs.store->shader_codes[shadname];
    if (addedCode != NULL && *addedCode != NULL) {
      (*addedCode)->is_stale = false;
      (*addedCode)->owning_assets_file = largs.parent_filename;
    }
  }

  if (largs.is_reload) {
    mark_absent_stored_resources_stale<gl::shader_code>(
      largs.store->shader_codes, present, largs.parent_filename);
  }

  return true;
}

bool
load_shaderprogs(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["shaderprograms"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  data::json::array& sprogs_ =
    assetsObj["shaderprograms"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int itt = 0; itt < sprogs_.size(); itt++) {
    data::json::object& sprogobj = sprogs_[itt].unwrap<data::json::object>();

    // parse name
    structs::string& progname = sprogobj["name"].unwrap<structs::string>();
    present.set(progname, true);

    // parse vert code id
    structs::string& vertcode_id =
      sprogobj["vertcode"].unwrap<structs::string>();

    structs::string* shadowvertcode_id = NULL;
    if (sprogobj["shadowvertcode"].type() != data::json::value::TYPE_NIL) {
      shadowvertcode_id =
        &sprogobj["shadowvertcode"].unwrap<structs::string>();
    }

    // parse frag code id
    structs::string* fragcode_id = NULL;
    structs::string* shadfragcode_id = NULL;
    if (sprogobj["fragcode"].type() == data::json::value::TYPE_OBJECT) {
      data::json::object& fragcodes =
        sprogobj["fragcode"].unwrap<data::json::object>();
      ASSERT(fragcodes["render"].type() != data::json::value::TYPE_NIL);
      fragcode_id = &fragcodes["render"].unwrap<structs::string>();
      if (fragcodes["shadow"].type() != data::json::value::TYPE_NIL) {
        shadfragcode_id = &fragcodes["shadow"].unwrap<structs::string>();
      }
    } else if (sprogobj["fragcode"].type() == data::json::value::TYPE_STRING) {
      fragcode_id = &sprogobj["fragcode"].unwrap<structs::string>();
    }

    ASSERT(fragcode_id != NULL);

    stored_resource<gl::shader_code>** vertcode_ =
      largs.store->shader_codes[vertcode_id];
    stored_resource<gl::shader_code>** fragcode_ =
      largs.store->shader_codes[(*fragcode_id)];

    gl::shader_code* shadfragcode_ = NULL;
    if (shadfragcode_id != NULL) {
      stored_resource<gl::shader_code>** shadfragcode__ =
        largs.store->shader_codes[(*shadfragcode_id)];
      shadfragcode_ = (*shadfragcode__)->get();
    }

    ASSERT(vertcode_ != NULL);
    ASSERT(fragcode_ != NULL);
    if (vertcode_ == NULL || fragcode_ == NULL) {
      return false;
    }

    structs::string shadprogname_ = "shadowpass_";
    shadprogname_ += progname;
    present.set(shadprogname_, true);

    stored_resource<gl::shader_program>** existingProg =
      largs.store->shader_programs[progname];
    if (existingProg != NULL) {
      (*existingProg)->get()->reload(false);
      (*existingProg)->is_stale = false;
      (*existingProg)->owning_assets_file = largs.parent_filename;
    } else if (!largs.store->load_shader_program(
                 progname, (*vertcode_)->get(), (*fragcode_)->get())) {
      return false;
    } else {
      stored_resource<gl::shader_program>** addedProg =
        largs.store->shader_programs[progname];
      if (addedProg != NULL && *addedProg != NULL) {
        (*addedProg)->is_stale = false;
        (*addedProg)->owning_assets_file = largs.parent_filename;
      }
    }
    if (shadfragcode_ != NULL) {
      gl::shader_code* shadow_vertcode_ = (*vertcode_)->get();
      if (shadowvertcode_id != NULL) {
        stored_resource<gl::shader_code>** shadow_vertcode__ =
          largs.store->shader_codes[(*shadowvertcode_id)];
        ASSERT(shadow_vertcode__ != NULL);
        if (shadow_vertcode__ == NULL) {
          return false;
        }
        shadow_vertcode_ = (*shadow_vertcode__)->get();
      }

      stored_resource<gl::shader_program>** existingShadowProg =
        largs.store->shader_programs[shadprogname_];
      if (existingShadowProg != NULL) {
        (*existingShadowProg)->get()->reload(false);
        (*existingShadowProg)->is_stale = false;
        (*existingShadowProg)->owning_assets_file = largs.parent_filename;
      } else if (!largs.store->load_shader_program(
                   shadprogname_, shadow_vertcode_, shadfragcode_)) {
        return false;
      } else {
        stored_resource<gl::shader_program>** addedShadowProg =
          largs.store->shader_programs[shadprogname_];
        if (addedShadowProg != NULL && *addedShadowProg != NULL) {
          (*addedShadowProg)->is_stale = false;
          (*addedShadowProg)->owning_assets_file = largs.parent_filename;
        }
      }
    }

    /*
    // attach uniform declarations
    gl::shader_program** rendprogram_ = largs.store->shader_programs[progname];
    ASSERT(rendprogram_ != NULL);
    gl::shader_program* rendaddr_ = *rendprogram_;

    gl::shader_program* shadaddr_ = NULL;
    if (shadfragcode_ != NULL) {
      gl::shader_program** shadprogram_ =
        largs.store->shader_programs[shadprogname_];
      ASSERT(shadprogram_ != NULL);
      shadaddr_ = *shadprogram_;
    }*/

    /*
    //fill ints
    if(sprogobj["int_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["int_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<int>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<int>(varname_.cstr());
      }
    }
    //fill floats
    if(sprogobj["float_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["float_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<float>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<float>(varname_.cstr());
      }
    }
    //fill vec2s
    if(sprogobj["vec2_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["vec2_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<math::vec2>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<math::vec2>(varname_.cstr());
      }
    }
    //fill vec3s
    if(sprogobj["vec3_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["vec3_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<math::vec3>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<math::vec3>(varname_.cstr());
      }
    }
    //fill vec4s
    if(sprogobj["vec4_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["vec4_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<math::vec4>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<math::vec4>(varname_.cstr());
      }
    }
    //fill mat4s
    if(sprogobj["mat4_vars"].type() != data::json::value::TYPE_NIL)
    {
      data::json::array& vars__=
    sprogobj["mat4_vars"].unwrap<data::json::array>(); for(int vi= 0; vi<
    vars__.size(); vi++)
      {
        structs::string& varname_= vars__[vi].unwrap<structs::string>();
        rendaddr_->add_var<math::mat4>(varname_.cstr());
        if(shadaddr_ != NULL) shadaddr_->add_var<math::mat4>(varname_.cstr());
      }
    }
    */
  }

  if (largs.is_reload) {
    mark_absent_stored_resources_stale<gl::shader_program>(
      largs.store->shader_programs, present, largs.parent_filename);
  }

  return true;
}

static gl::shader_program*
resolve_shader_program(data::memstore* store, const structs::string& prog_id)
{
  if (store == NULL || prog_id.getLength() == 0) {
    return NULL;
  }
  stored_resource<gl::shader_program>** prog =
    store->shader_programs[prog_id];
  if (prog == NULL || *prog == NULL) {
    return NULL;
  }
  return (*prog)->get();
}

static gl::shader_program*
resolve_shadow_shader_program(data::memstore* store,
                              const structs::string& shadowprog_id_raw)
{
  if (store == NULL || shadowprog_id_raw.getLength() == 0) {
    return NULL;
  }
  structs::string shadowprog_id = structs::string("shadowpass_");
  shadowprog_id += shadowprog_id_raw;
  return resolve_shader_program(store, shadowprog_id);
}

static gl::shader_program*
resolve_shader_program_field(data::memstore* store,
                             data::json::object& shadobj,
                             const char* field)
{
  if (shadobj[field].type() != data::json::value::TYPE_STRING) {
    return NULL;
  }
  structs::string& prog_id = shadobj[field].unwrap<structs::string>();
  return resolve_shader_program(store, prog_id);
}

static gl::shader_program*
resolve_shadow_shader_program_field(data::memstore* store,
                                    data::json::object& shadobj,
                                    const char* field)
{
  if (shadobj[field].type() != data::json::value::TYPE_STRING) {
    return NULL;
  }
  structs::string& shadowprog_id_raw =
    shadobj[field].unwrap<structs::string>();
  return resolve_shadow_shader_program(store, shadowprog_id_raw);
}

bool
load_shaders(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["shaders"].type() == data::json::value::TYPE_NIL) {
    return true;
  }

  data::json::array& shadersArr =
    assetsObj["shaders"].unwrap<data::json::array>();
  structs::hashmap<structs::string, bool> present(32);
  for (int mati = 0; mati < shadersArr.size(); mati++) {
    data::json::object& shadobj = shadersArr[mati].unwrap<data::json::object>();

    // parse name
    structs::string& shadname = shadobj["name"].unwrap<structs::string>();
    present.set(shadname, true);

    // parse render program id
    structs::string& renderprog_id =
      shadobj["renderprog"].unwrap<structs::string>();
    gl::shader_program* rendprog = resolve_shader_program(largs.store, renderprog_id);
    ASSERT(rendprog != NULL);
    if (rendprog == NULL) {
      return false;
    }

    gl::shader_program* shadprog_ =
      resolve_shadow_shader_program_field(largs.store, shadobj, "shadowprog");
    gl::shader_program* skinned_rendprog_ =
      resolve_shader_program_field(largs.store, shadobj, "skinned_renderprog");
    gl::shader_program* skinned_shadprog_ =
      resolve_shadow_shader_program_field(
        largs.store, shadobj, "skinned_shadowprog");

    bool isInternal = shadname.getLength() >= 2 && shadname.cstr()[0] == '_' &&
                      shadname.cstr()[1] == '_';
    if (shadobj["internal"].type() == data::json::value::TYPE_NUMBER) {
      isInternal = shadobj["internal"].unwrap<double>() > 0.0;
    } else if (shadobj["internal"].type() == data::json::value::TYPE_BOOLEAN) {
      isInternal = shadobj["internal"].unwrap<bool>();
    }

    stored_resource<gl::shader>** existingShader = largs.store->shaders[shadname];
    if (existingShader != NULL) {
      (*existingShader)->get()->reload();
      (*existingShader)->get()->internal = isInternal;
      (*existingShader)->is_stale = false;
      (*existingShader)->owning_assets_file = largs.parent_filename;
      continue;
    }
    if (!largs.store->load_shader(shadname,
                                  rendprog,
                                  shadprog_,
                                  skinned_rendprog_,
                                  skinned_shadprog_)) {
      return false;
    }
    stored_resource<gl::shader>** addedShader = largs.store->shaders[shadname];
    if (addedShader != NULL && *addedShader != NULL) {
      (*addedShader)->is_stale = false;
      (*addedShader)->owning_assets_file = largs.parent_filename;
      if ((*addedShader)->get() != NULL) {
        (*addedShader)->get()->internal = isInternal;
      }
    }
  }

  if (largs.is_reload) {
    mark_absent_stored_resources_stale<gl::shader>(
      largs.store->shaders, present, largs.parent_filename);
  }

  return true;
}

}