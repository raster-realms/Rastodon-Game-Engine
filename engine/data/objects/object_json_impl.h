#include "./objects_graph.h"
#include "./structs.h"
#include "./og/og_instance.h"

#include "../memstore/memstore.h"
#include "../memstore/memstore_resource.h"
#include "../m3d/m3d_loader.h"


#include "../../geom/sphere.h"
#include "../../geom/cylinder.h"
#include "../../geom/spline/spline_ctl.h"
#include "../../physics/objects/body.h"
#include "../../scene/visual/core/drawlist.h"
#include "../../scene/visual/core/material.h"
#include "../../scene/visual/effects/decal_spawner.h"
#include "../../scene/visual/effects/gi_probe_grid.h"
#include "../../scene/visual/meshes/box.h"
#include "../../scene/visual/meshes/mesh.h"
#include "../../scene/visual/meshes/meshinstance.h"
#include "../../scene/visual/meshes/billboard.h"
#include "../../scene/visual/meshes/text_label.h"
#include "../../scene/visual/meshes/uvsphere.h"
#include "../../game/game.h"
#include "../../platf.h"

#include "./properties_map.h"


namespace data {

static ::scene::visual::material*
json_default_mesh_material()
{
  if (game_instance == NULL || game_instance->assets == NULL) {
    return NULL;
  }
  ::scene::visual::material** mat = game_instance->assets->materials_map["default"];
  if (mat != NULL && *mat != NULL) {
    return *mat;
  }
  mat = game_instance->assets->materials_map["__debug_mat"];
  if (mat != NULL && *mat != NULL) {
    return *mat;
  }
  return NULL;
}

static void
apply_json_drawable_materials(data::game_object* obj,
                              data::json::object& constrobj)
{
  if (obj == NULL ||
      constrobj["materials"].type() != data::json::value::TYPE_ARRAY) {
    return;
  }
  ::scene::visual::drawable_instance* dinst = obj->drawable_inst().ref();
  if (dinst == NULL || dinst->drawable() == NULL) {
    return;
  }
  ::scene::visual::drawlist_ref::requirements* req =
    dinst->drawlist()->drawlist_requirements;
  dinst->drawlist()->drawlist_requirements = NULL;
  ::scene::visual::drawlist* oldList = dinst->drawlist->ref;
  if (oldList != NULL) {
    oldList->remove_instance(dinst);
  }
  dinst->drawlist()->ref = NULL;
  dinst->drawlist()->drawlist_index = cNPOS;
  if (req == NULL) {
    req = new ::scene::visual::drawlist_ref::requirements(dinst->drawable());
  }
  req->drawable_type = dinst->drawable();
  req->mat_refs_list.clear();
  const data::json::array& materialReqArr =
    constrobj["materials"].unwrap<data::json::array>();
  for (int i = 0; i < materialReqArr.size(); ++i) {
    if (materialReqArr[i].type() != data::json::value::TYPE_STRING) {
      continue;
    }
    structs::string raw = materialReqArr[i].unwrap<structs::string>();
    ::scene::visual::material* mat =
      data::memstore::get_resource<::scene::visual::material>(raw);
    if (mat == NULL && game_instance != NULL &&
        game_instance->assets != NULL) {
      ::scene::visual::material** slot =
        game_instance->assets->materials_map[raw];
      if (slot != NULL) {
        mat = *slot;
      }
    }
    if (mat == NULL && raw == "default") {
      mat = json_default_mesh_material();
    }
    if (mat != NULL) {
      req->mat_refs_list.push_back(mat->get_reference());
    }
  }
  if (req->mat_refs_list.size() == 0) {
    ::scene::visual::material* fallback = json_default_mesh_material();
    if (fallback != NULL) {
      req->mat_refs_list.push_back(fallback->get_reference());
    }
  }
  dinst->drawlist()->drawlist_requirements = req;
}

static ::scene::visual::mesh*
json_load_mesh_from_url(const structs::string& meshurl, bool fixUpAxis)
{
  const data::resource_ref meshResRef =
    data::memstore::get_resource_ref(meshurl);
  const data::mesh_ref meshRes(meshResRef);
  ::scene::visual::mesh* mesh = meshRes.as_mesh();
  if (mesh != NULL) {
    return mesh;
  }

  if (!meshurl.contains(".m3d")) {
    return NULL;
  }

  data::m3d_loader::load_options options;
  options.fix_up_axis = fixUpAxis;
  data::m3d_loader::load_result loaded =
    data::m3d_loader::load_file(meshurl.cstr(), 0, options);
  if (!loaded.ok || loaded.mesh == NULL) {
    data::m3d_loader::free_result(loaded);
    return NULL;
  }

  ::scene::visual::mesh* outMesh = loaded.mesh;
  ::scene::armature_ctl* armature = loaded.armature;
  loaded.mesh = NULL;
  loaded.armature = NULL;
  data::m3d_loader::free_result(loaded);
  if (armature != NULL) {
    outMesh->set_armature_ctl(armature);
  }
  return outMesh;
}

static ::scene::visual::mesh*
json_create_primitive_mesh(const structs::string& kind,
                           const data::json::array& args)
{
  ::scene::visual::material* mat = json_default_mesh_material();
  if (mat == NULL) {
    return NULL;
  }
  static int primSerial = 0;
  char meshName[64];
  platf::snprintf(meshName, sizeof(meshName), "__og_prim_%d", ++primSerial);
  if (kind == "sphere") {
    const float size = args.size() > 1 &&
                       args[1].type() == data::json::value::TYPE_NUMBER
                         ? (float)args[1].unwrap<data::json::number>()
                         : 1.0f;
    return new ::scene::visual::uv_sphere_mesh(
      meshName, mat, 12, 12, size * 0.5f);
  }
  if (kind == "box") {
    const float w = args.size() > 1 &&
                    args[1].type() == data::json::value::TYPE_NUMBER
                      ? (float)args[1].unwrap<data::json::number>()
                      : 1.0f;
    const float h = args.size() > 2 &&
                    args[2].type() == data::json::value::TYPE_NUMBER
                      ? (float)args[2].unwrap<data::json::number>()
                      : 1.0f;
    const float d = args.size() > 3 &&
                    args[3].type() == data::json::value::TYPE_NUMBER
                      ? (float)args[3].unwrap<data::json::number>()
                      : 1.0f;
    return new ::scene::visual::box_mesh(meshName, math::vec3(w, d, h), mat);
  }
  const float size = args.size() > 1 &&
                     args[1].type() == data::json::value::TYPE_NUMBER
                       ? (float)args[1].unwrap<data::json::number>()
                       : 1.0f;
  return new ::scene::visual::box_mesh(
    meshName, math::vec3(size, size, size), mat);
}

static ::scene::visual::billboard::billboard_type
json_billboard_mode(data::json::value& mode)
{
  if (mode.type() == data::json::value::TYPE_STRING) {
    return ::scene::visual::billboard::type_from_json_mode(
      mode.unwrap<structs::string>().cstr());
  }
  if (mode.type() == data::json::value::TYPE_NUMBER) {
    return ::scene::visual::billboard::type_from_int((int)mode.unwrap<double>());
  }
  return ::scene::visual::billboard::BILLBOARDTYPE_FACING;
}

static ::scene::visual::text_label*
json_create_text_label(data::json::array& args, data::json::object& constr)
{
  ::scene::visual::text_label* label = new ::scene::visual::text_label();
  if (args.size() > 0 && args[0].type() == data::json::value::TYPE_NUMBER) {
    label->set_size((float)args[0].unwrap<double>());
  }
  label->set_mode(json_billboard_mode(constr["mode"]));
  label->set_text(constr["text"].type() == data::json::value::TYPE_STRING
                    ? constr["text"].unwrap<structs::string>().cstr()
                    : "Label");
  if (constr["color"].type() == data::json::value::TYPE_ARRAY) {
    data::json::array& rgba = constr["color"].unwrap<data::json::array>();
    if (rgba.size() >= 3) {
      label->set_color(
        math::vec4((float)rgba[0].unwrap<double>(),
                   (float)rgba[1].unwrap<double>(),
                   (float)rgba[2].unwrap<double>(),
                   rgba.size() >= 4 ? (float)rgba[3].unwrap<double>() : 1.0f));
    }
  }
  if (constr["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    label->enabled = constr["enabled"].unwrap<bool>();
  }
  if (constr["fixed_screen_size"].type() == data::json::value::TYPE_BOOLEAN) {
    label->fixed_screen_size = constr["fixed_screen_size"].unwrap<bool>();
  }
  return label;
}

bool
parse_transform_obj(data::json::value& transfJsonVal,
                    math::basis& outBasis,
                    bool inclScale = true)
{
  if (transfJsonVal.type() != data::json::value::TYPE_OBJECT) {
    return false;
  }
  data::json::object& transfJsonObj =
    transfJsonVal.unwrap<data::json::object>();
  if (transfJsonObj["pos"].type() != data::json::value::TYPE_NIL) {
    math::vec3 outPos;
    bool posParseRes =
      data::json::parse<math::vec3>(&transfJsonObj["pos"], &outPos);
    ASSERT(posParseRes);
    outBasis.set_pos(outPos);
  }
  if (transfJsonObj["rot"].type() != data::json::value::TYPE_NIL) {
    math::quat outRot;
    bool rotParseRes =
      data::json::parse<math::quat>(&transfJsonObj["rot"], &outRot);
    ASSERT(rotParseRes);
    outBasis.set_rot(outRot);
  }
  if (inclScale &&
      transfJsonObj["scale"].type() != data::json::value::TYPE_NIL) {
    math::mat3 outScale;
    bool scalParseRes =
      data::json::parse<math::mat3>(&transfJsonObj["scale"], &outScale);
    ASSERT(scalParseRes);
    outBasis.set_scale(outScale);
  }
  return true;
}

#define mSAFE_TO_JSON_COMP(comp_, compname_)                                   \
  mSAFE_CALL_COMPONENT(                                                        \
    comp_, if (!comp_->skip_to_json) {                                         \
      data::json::object obj_ = data::json::object();                          \
      comp_->to_json(&obj_);                                                   \
      if (obj_.size() > 0) {                                                   \
        (*changes_obj)[compname_] = data::json::value(obj_);                   \
      }                                                                        \
    })

// Written even when all its settings are the default ones: that it is there has
// to be saved too.
#define mSAFE_TO_JSON_ADDED_COMP(comp_, compname_)                             \
  mSAFE_CALL_COMPONENT(                                                        \
    comp_, if (!comp_->skip_to_json) {                                         \
      data::json::object obj_ = data::json::object();                          \
      comp_->to_json(&obj_);                                                   \
      (*changes_obj)[compname_] = data::json::value(obj_);                     \
    })

void
game_object::to_json(data::json::object* changes_obj)
{
  // export objects properties
  if (object_type != OBJTYPE_STATIC) {
    (*changes_obj)["type"] = (int)object_type;
  }
  data::json::value& idval_ = (*changes_obj)["id"];
  data::json::to_json(id, &idval_);

  data::objects_graph_element::to_json(changes_obj);
  (*changes_obj)["name"] = m_name;
  data::json::to_json(m_parent_id, &(*changes_obj)["parent_obj"]);

  // export common components
  mSAFE_TO_JSON_COMP(m_transform, "transform");
  mSAFE_TO_JSON_ADDED_COMP(m_spline_ctl, "spline");
  mSAFE_TO_JSON_ADDED_COMP(m_path_follower, "path_follower");
  mSAFE_TO_JSON_ADDED_COMP(m_nav_mesh, "nav_mesh");
  mSAFE_TO_JSON_ADDED_COMP(m_gi_probe_grid, "gi_probe_grid");

  // og instance
  mSAFE_TO_JSON_COMP(m_og_instance, "og_instance");
  {
    // drawable instance
    if (m_drawable_instance.ref() != NULL &&
        !m_drawable_instance->skip_to_json) {
      data::json::object obj_ = data::json::object();
      data::json::object constr_obj_ = data::json::object();

      ::scene::visual::mesh_instance* minst_ =
        mDYN_CAST(::scene::visual::mesh_instance*, m_drawable_instance.ref());
      if (minst_ != NULL) {
        ASSERT(minst_->get_mesh() != NULL);
        constr_obj_["type"] = "mesh";
        data::json::array arr_ = data::json::array();

        arr_.push(minst_->mesh_res.get_url());
        arr_.push(!(minst_->armature_ctl_instance.ref() ==
                    NULL)); // use armature controller
        // include more data on the armature controller here!
        constr_obj_["args"] = arr_;
      } else {
        // can't handle these
        ASSERT(false);
        constr_obj_["disabled"] = true;
      }
      obj_["*"] = constr_obj_;
      (*changes_obj)["drawinst"] = obj_;
    }

    // collider
    if (m_collider.ref() != NULL && !m_collider->skip_to_json) {
      data::json::object obj_ = data::json::object();
      data::json::object constr_obj_ = data::json::object();

      data::json::array argsArr = data::json::array();
      geom::proxy_collider* prox_ =
        mDYN_CAST(geom::proxy_collider*, m_collider.ref());

      geom::obb* box_ = mDYN_CAST(geom::obb*, m_collider.ref());
      geom::sphere* sphere_ = mDYN_CAST(geom::sphere*, m_collider.ref());
      geom::cylinder* cylinder_ =
        mDYN_CAST(geom::cylinder*, m_collider.ref());

      if (prox_ != NULL) {
        constr_obj_["type"] = "proxy";
        argsArr.push(true);
      } else if (cylinder_ != NULL) {
        constr_obj_["type"] = "cylinder_collider";
        math::vec3 size(cylinder_->radius,
                        cylinder_->radius,
                        cylinder_->z_cap - cylinder_->z_base);
        data::json::value sizeJson;
        data::json::to_json(size, &sizeJson);
        argsArr.push(sizeJson);
      } else if (sphere_ != NULL) {
        constr_obj_["type"] = "sphere_collider";
        math::vec3 size(sphere_->radius);
        data::json::value sizeJson;
        data::json::to_json(size, &sizeJson);
        argsArr.push(sizeJson);
      } else if (box_ != NULL) {
        constr_obj_["type"] = "box_collider";
        math::vec3 half = box_->half_length();
        data::json::value halfJson;
        data::json::to_json(half, &halfJson);
        argsArr.push(halfJson);
      } else {
        constr_obj_["type"] = "container";
      }
      constr_obj_["args"] = argsArr;
      obj_["*"] = constr_obj_;
      (*changes_obj)["collider"] = obj_;
    }

    // serialize changes of component mutables
    // mSAFE_TO_JSON_COMP(m_collider, "collider");
    // mSAFE_TO_JSON_COMP(m_drawable_instance, "drawinst");
    mSAFE_TO_JSON_COMP(m_scene_node, "scenenod");
    mSAFE_TO_JSON_COMP(m_camera_ctl, "camctl");

    mSAFE_TO_JSON_COMP(m_controller, "controller");
    mSAFE_TO_JSON_ADDED_COMP(m_animator, "animator");
    mSAFE_TO_JSON_ADDED_COMP(m_trail_renderer, "trail_renderer");
    mSAFE_TO_JSON_ADDED_COMP(m_particle_emitter, "particle_emitter");
    mSAFE_TO_JSON_ADDED_COMP(m_decal_spawner, "decal_spawner");
    mSAFE_TO_JSON_ADDED_COMP(m_light_ctl, "light_ctl");
    mSAFE_TO_JSON_COMP(m_properties_map, "props");
  }
}

#undef mSAFE_TO_JSON_ADDED_COMP
#undef mSAFE_TO_JSON_COMP

#define mSAFE_FROM_JSON_COMP(comp_, compname_)                                 \
                                                                               \
  if ((*changes_obj)[compname_].type() == data::json::value::TYPE_OBJECT) {    \
    data::json::object& obj_ =                                                 \
      (*changes_obj)[compname_].unwrap<data::json::object>();                  \
    mSAFE_CALL_COMPONENT(comp_, comp_->from_json(&obj_));                      \
  }

void
game_object::apply_drawinst_json(data::json::object* drawJson)
{
  if (drawJson == NULL) {
    return;
  }

  structs::string typ_;
  data::json::array args_;
  data::json::object constrobj_;
  data::json::parse_constr(*drawJson, typ_, args_, &constrobj_);

  bool disabl_ = (constrobj_["disabled"].type() != data::json::value::TYPE_NIL)
                   ? constrobj_["disabled"].unwrap<bool>()
                   : false;
  if (disabl_) {
    return;
  }

  if (m_drawable_instance.ref() == NULL) {
    if (typ_.equals_i("mesh")) {
      if (args_.size() > 0 && args_[0].type() == data::json::value::TYPE_STRING) {
        structs::string meshurl_ = args_[0].unwrap<structs::string>();
        bool useArmatureCtl = false;
        if (args_.size() > 1 && args_[1].type() == data::json::value::TYPE_BOOLEAN) {
          useArmatureCtl = args_[1].unwrap<bool>();
        }

        bool fixUpAxis = false;
        if (constrobj_["fix_up_axis"].type() == data::json::value::TYPE_BOOLEAN) {
          fixUpAxis = constrobj_["fix_up_axis"].unwrap<bool>();
        }

        ::scene::visual::mesh* mesh_ =
          json_load_mesh_from_url(meshurl_, fixUpAxis);
        if (mesh_ != NULL) {
          ::scene::visual::mesh_instance* meshInst =
            new ::scene::visual::mesh_instance(*mesh_);
          mesh_ = meshInst->get_mesh();

          if (args_.size() > 3 && args_[3].type() == data::json::value::TYPE_ARRAY) {
            ::scene::visual::drawlist_ref ref = ::scene::visual::drawlist_ref(NULL, NULL);

            meshInst->drawlist.set(ref);
            meshInst->drawlist()->drawlist_requirements =
              new ::scene::visual::drawlist_ref::requirements(mesh_);

            const data::json::array& materialReqArr =
              args_[3].unwrap<data::json::array>();
            meshInst->drawlist->drawlist_requirements->mat_refs_list.clear();
            for (int i = 0; i < materialReqArr.size(); ++i) {
              if (materialReqArr[i].type() != data::json::value::TYPE_STRING) {
                continue;
              }
              structs::string matName =
                materialReqArr[i].unwrap<structs::string>();

              ::scene::visual::material* mat =
                data::memstore::get_resource<::scene::visual::material>(matName);
              if (mat == NULL) {
                continue;
              }
              meshInst->drawlist->drawlist_requirements->mat_refs_list.push_back(
                mat->get_reference());
            }
          }

          if (useArmatureCtl && mesh_ != NULL && mesh_->get_armature_ctl() != NULL) {
            meshInst->armature_ctl_instance =
              new ::scene::armature_ctl_instance(mesh_->get_armature_ctl());
            object_type = data::game_object::OBJTYPE_ANIM_MOVING;
          }

          set(meshInst, true);
        }
      }
    } else if (typ_.equals_i("primitive")) {
      structs::string kind = "cube";
      if (args_.size() > 0 && args_[0].type() == data::json::value::TYPE_STRING) {
        kind = args_[0].unwrap<structs::string>();
      }
      ::scene::visual::mesh* primMesh = json_create_primitive_mesh(kind, args_);
      if (primMesh != NULL) {
        set(new ::scene::visual::mesh_instance(*primMesh), true);
      }
    } else if (typ_.equals_i("text_label")) {
      set(json_create_text_label(args_, constrobj_), true);
      mSTAT_CAST(::scene::visual::text_label*, m_drawable_instance.ref())->init();
    } else if (typ_.equals_i("billboard")) {
      float size = 1.0f;
      if (args_.size() > 0 && args_[0].type() == data::json::value::TYPE_NUMBER) {
        size = (float)args_[0].unwrap<double>();
      }
      const ::scene::visual::billboard::billboard_type bbType =
        json_billboard_mode(constrobj_["mode"]);
      bool enabled = true;
      if (constrobj_["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
        enabled = constrobj_["enabled"].unwrap<bool>();
      }
      bool useTextureAspect = false;
      if (constrobj_["use_texture_aspect"].type() ==
          data::json::value::TYPE_BOOLEAN) {
        useTextureAspect = constrobj_["use_texture_aspect"].unwrap<bool>();
      }
      ::scene::visual::billboard* bb = new ::scene::visual::billboard();
      bb->set_size(size);
      bb->set_mode(bbType);
      if (constrobj_["texture"].type() == data::json::value::TYPE_STRING) {
        bb->set_texture(constrobj_["texture"].unwrap<structs::string>().cstr());
      }
      bb->enabled = enabled;
      bb->use_texture_aspect = useTextureAspect;
      set(bb, true);
      bb->init();
    }
  }
  if (m_drawable_instance.ref() != NULL) {
    apply_json_drawable_materials(this, constrobj_);
    m_drawable_instance->from_json(drawJson);
  }
}

void
game_object::from_json(data::json::object* changes_obj)
{
  // og instance
  if ((*changes_obj)["og_instance"].type() ==
      data::json::value::TYPE_OBJECT) {
    if (m_og_instance.ref() == NULL) {
      set(new data::og_instance(NULL, NULL), true, true);
    }
    mSAFE_FROM_JSON_COMP(m_og_instance, "og_instance");
  }

  // parse object components one by one

  // transform
  transform(); // force set object tranform
  m_transform->m_is_updated = true;

  mSAFE_FROM_JSON_COMP(m_transform, "transform");

  if ((*changes_obj)["spline"].type() == data::json::value::TYPE_OBJECT) {
    if (m_spline_ctl.ref() == NULL) {
      set(geom::spline::spline_ctl::create_default(), true, true);
    }
    mSAFE_FROM_JSON_COMP(m_spline_ctl, "spline");
  }
  if ((*changes_obj)["path_follower"].type() ==
      data::json::value::TYPE_OBJECT) {
    if (m_path_follower.ref() == NULL) {
      set(new geom::spline::path_follower(), true, true);
    }
    mSAFE_FROM_JSON_COMP(m_path_follower, "path_follower");
    object_type = OBJTYPE_ANIM_MOVING;
  }
  if ((*changes_obj)["nav_mesh"].type() == data::json::value::TYPE_OBJECT) {
    if (m_nav_mesh.ref() == NULL) {
      set(new geom::nav::nav_mesh(), true, true);
    }
    mSAFE_FROM_JSON_COMP(m_nav_mesh, "nav_mesh");
  }

  {
    // mesh instance
    if ((*changes_obj)["drawinst"].type() == data::json::value::TYPE_OBJECT) {
      apply_drawinst_json(
        &(*changes_obj)["drawinst"].unwrap<data::json::object>());
    }

    if ((*changes_obj)["collider"].type() == data::json::value::TYPE_OBJECT) {
      data::json::object& obj_ =
        (*changes_obj)["collider"].unwrap<data::json::object>();
      structs::string typ_;
      data::json::array args_;
      data::json::object constrobj_;
      data::json::parse_constr(obj_, typ_, args_, &constrobj_);

      bool collIsDisabled =
        (constrobj_["disabled"].type() != data::json::value::TYPE_NIL)
          ? constrobj_["disabled"].unwrap<bool>()
          : false;

      geom::collider* newColl = NULL;

      if (!collIsDisabled) {
        // if (m_collider.ref() == NULL) {
        // constr
        if (typ_.equals_i("proxy")) {
          bool frommesh_ = args_.size() > 0 &&
                           args_[0].type() == data::json::value::TYPE_BOOLEAN &&
                           args_[0].unwrap<bool>();
          if (frommesh_) {
            ::scene::visual::mesh_instance* minst_ = mDYN_CAST(
              ::scene::visual::mesh_instance*, m_drawable_instance.ref());
            if (minst_ != NULL && minst_->get_mesh() != NULL &&
                minst_->get_mesh()->bake_get_collider() != NULL) {
              newColl =
                new geom::proxy_collider(minst_->get_mesh()->bake_get_collider());
            }
          }
        } else if (typ_.equals_i("container")) {
          newColl = new geom::container_tree();
        } else if (typ_.equals_i("box_collider")) {
          math::vec3 boxSize;
          bool parseBoxSize =
            data::json::parse<math::vec3>(&args_[0], &boxSize);
          ASSERT(parseBoxSize);
          boxSize *= 2.0f;
          newColl = new geom::obb(math::basis(), boxSize);
        } else if (typ_.equals_i("sphere_collider")) {
          math::vec3 scale;
          bool parseScale = data::json::parse<math::vec3>(&args_[0], &scale);
          ASSERT(parseScale);
          float radius = scale.x;
          if (scale.y > radius) {
            radius = scale.y;
          }
          if (scale.z > radius) {
            radius = scale.z;
          }
          newColl = new geom::sphere(math::basis(), radius);
        } else if (typ_.equals_i("cylinder_collider")) {
          math::vec3 scale;
          bool parseScale = data::json::parse<math::vec3>(&args_[0], &scale);
          ASSERT(parseScale);
          float radius = scale.x;
          if (scale.y > radius) {
            radius = scale.y;
          }
          float halfH = scale.z * 0.5f;
          newColl =
            new geom::cylinder(math::basis(), -halfH, halfH, radius);
        } else if (typ_.equals_i("mesh_collider")) {
          ASSERT(args_.size() >= 1);
          structs::string meshurl_ = args_[0].unwrap<structs::string>();
          const data::resource_ref meshResRef =
            data::memstore::get_resource_ref(meshurl_);
          const data::mesh_ref meshRes(meshResRef);
          if (meshRes.as_mesh() != NULL &&
              meshRes.as_mesh()->bake_get_collider() != NULL) {
            newColl = new geom::proxy_collider(
              meshRes.as_mesh()->bake_get_collider());
          }
        }
        //}
        if (newColl != NULL) {
          set(newColl, true);
          // fill in mutables
          newColl->from_json(&obj_);
        }
      }
    }

    // ("physbody" is read by the og, see create_object_body)
    // mSAFE_FROM_JSON_COMP(m_drawable_instance, "drawinst");
    mSAFE_FROM_JSON_COMP(m_scene_node, "scenenod");
    mSAFE_FROM_JSON_COMP(m_camera_ctl, "camctl");

    mSAFE_FROM_JSON_COMP(m_controller, "controller");

    if ((*changes_obj)["animator"].type() == data::json::value::TYPE_OBJECT) {
      if (m_animator.ref() == NULL) {
        set(new data::animator(), true, true);
      }
      mSAFE_FROM_JSON_COMP(m_animator, "animator");
    }

    if ((*changes_obj)["trail_renderer"].type() ==
        data::json::value::TYPE_OBJECT) {
      if (m_trail_renderer.ref() == NULL) {
        set(new ::scene::visual::effects::trail_renderer(), true, true);
      }
      mSAFE_FROM_JSON_COMP(m_trail_renderer, "trail_renderer");
    }

    if ((*changes_obj)["particle_emitter"].type() ==
        data::json::value::TYPE_OBJECT) {
      if (m_particle_emitter.ref() == NULL) {
        set(new ::scene::visual::effects::particle_emitter(), true, true);
      }
      mSAFE_FROM_JSON_COMP(m_particle_emitter, "particle_emitter");
    }

    if ((*changes_obj)["decal_spawner"].type() ==
        data::json::value::TYPE_OBJECT) {
      if (m_decal_spawner.ref() == NULL) {
        set(new ::scene::visual::effects::decal_spawner(), true, true);
      }
      mSAFE_FROM_JSON_COMP(m_decal_spawner, "decal_spawner");
    }

    if (m_trail_renderer.ref() != NULL || m_particle_emitter.ref() != NULL ||
        m_decal_spawner.ref() != NULL) {
      if (m_particle_emitter.ref() != NULL &&
          m_particle_emitter->ctx == NULL) {
        m_particle_emitter->set_ctx(this);
      }
      if (m_decal_spawner.ref() != NULL && m_decal_spawner->ctx == NULL) {
        m_decal_spawner->set_ctx(this);
      }
      set_is_updated(true, true);
    }

    if ((*changes_obj)["light_ctl"].type() == data::json::value::TYPE_OBJECT) {
      if (m_light_ctl.ref() == NULL) {
        set(new ::scene::light_ctl(), true, true);
      }
      mSAFE_FROM_JSON_COMP(m_light_ctl, "light_ctl");
    }

  }

  if ((*changes_obj)["gi_probe_grid"].type() ==
      data::json::value::TYPE_OBJECT) {
    if (m_gi_probe_grid.ref() == NULL) {
      set(new ::scene::visual::effects::gi_probe_grid_ctl(), true, true);
    }
    mSAFE_FROM_JSON_COMP(m_gi_probe_grid, "gi_probe_grid");
  }

  if ((*changes_obj)["props"].type() == data::json::value::TYPE_OBJECT) {
    if (m_properties_map.ref() == NULL) {
      set(new data::properties_map(), true, true);
    }
    data::json::object& props_obj =
        (*changes_obj)["props"].unwrap<data::json::object>();
    m_properties_map->from_json(&props_obj);
  }

  data::objects_graph_element::from_json(changes_obj);
  if ((*changes_obj)["name"].type() == data::json::value::TYPE_STRING) {
    set_name((*changes_obj)["name"].unwrap<structs::string>());
  }
  g_object_id parentId;
  if (data::json::parse(&(*changes_obj)["parent_obj"], &parentId)) {
    // (read while the objects are put together: updated when they are whole)
    change_parent(parentId, false);
  }
  // objects of a graph file are only a template: what they nest is built in
  // every instance of it (og_instance::finish_nested_instances)
  if (m_og_instance.ref() != NULL &&
      mDYN_CAST(data::og_definition*, id.graph) == NULL) {
    m_og_instance->try_finish_load();
  }
  if (id.graph != NULL) {
    id.graph->on_post_object_changed(this);
  }
}

#undef mSAFE_FROM_JSON_COMP
} // namespace data