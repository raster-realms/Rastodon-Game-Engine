#include "./assets.h"
#include "./assets_reload_stale_impl.h"
#include "../json/helpers.h"

#include "../../ui.h"
#include "../../ui/control.h"

namespace data {

::ui::control* constr_control(const structs::string& type,
                             const data::json::array& args);
bool parse_ui_ctrl(data::json::object& uiObj, ::ui::control*& ctrl);

static bool
populate_ui_screen_from_file(::ui::screen* screen, const structs::string& dataFn)
{
  if (screen == NULL || dataFn.is_empty()) {
    return false;
  }

  screen->clear_children();

  data::json::object* uiObj = NULL;
  data::json::parse_file(dataFn.cstr(), uiObj);
  if (uiObj == NULL) {
    return false;
  }

  structs::string& name_ = (*uiObj)["name"].unwrap<structs::string>();
  screen->name = name_;

  data::json::array& controlsArr =
    (*uiObj)["controls"].unwrap<data::json::array>();
  ::ui::control* ctrl = NULL;
  for (int chi = 0; chi < controlsArr.size(); chi++) {
    data::json::object& ctrlObj = controlsArr[chi].unwrap<data::json::object>();
    if (!parse_ui_ctrl(ctrlObj, ctrl)) {
      delete uiObj;
      return false;
    }
    screen->addChild(ctrl);
  }
  delete uiObj;
  return true;
}

bool
load_ui_screens(data::json::object& assetsObj, const asset_load_args& largs)
{
  LARGS_VALID(largs);

  if (assetsObj["ui_screens"].type() == data::json::value::TYPE_NIL) {
    return true;
  }
  data::json::array& uisArr = assetsObj["ui_screens"].unwrap<data::json::array>();

  structs::hashmap<structs::string, bool> present(32);

  for (int mati = 0; mati < uisArr.size(); mati++) {
    data::json::object& uiobj__ = uisArr[mati].unwrap<data::json::object>();

    structs::string& uisid = uiobj__["id"].unwrap<structs::string>();
    present.set(uisid, true);

    structs::string& uideffile = uiobj__["file"].unwrap<structs::string>();
    const structs::string dataFn =
      resolve_asset_full_filename(uideffile, largs);
    if (dataFn.is_empty()) {
      return false;
    }

    stored_resource<::ui::screen>** existingScreen = largs.store->screens[uisid];
    if (existingScreen != NULL && *existingScreen != NULL) {
      if (!populate_ui_screen_from_file((*existingScreen)->get(), dataFn)) {
        return false;
      }
      (*existingScreen)->is_stale = false;
      (*existingScreen)->owning_assets_file = largs.parent_filename;
      continue;
    }

    ::ui::screen* scr_ = new ::ui::screen();
    stored_resource<::ui::screen>* screenEntry = largs.store->emplace_stored(
      largs.store->screens, uisid, scr_, res_type::RESTYPE_UI_SCREEN);
    if (!populate_ui_screen_from_file(screenEntry->get(), dataFn)) {
      return false;
    }
    screenEntry->is_stale = false;
    screenEntry->owning_assets_file = largs.parent_filename;
  }

  if (largs.is_reload) {
    mark_absent_stored_resources_stale<::ui::screen>(
      largs.store->screens, present, largs.parent_filename);
  }

  return true;
}

::ui::control*
constr_control(const structs::string& type, data::json::array& args)
{
  if (data::json::type_eq(type, "control")) {
    ::ui::pos pos_;
    ::ui::size size_;
    if (args.size() >= 1) {
      data::json::object& obj_ = args[0].unwrap<data::json::object>();
      data::constr_pos(obj_, pos_);
    }
    if (args.size() >= 2) {
      data::json::object& obj_ = args[1].unwrap<data::json::object>();
      data::constr_size(obj_, size_);
    }
    return new ::ui::control(pos_, size_);
  }
  ASSERT(false);
  return NULL;
}

bool
parse_ui_ctrl(data::json::object& uiObj, ::ui::control*& ctrl)
{
  structs::string ctrl_type_;
  data::json::array args_;
  if (!data::json::parse_constr(uiObj, ctrl_type_, args_)) {
    return false;
  }

  ctrl = constr_control(ctrl_type_, args_);
  if (ctrl == NULL) {
    return false;
  }

  structs::string& name_ = uiObj["name"].unwrap<structs::string>();
  ctrl->name = name_;

  if (uiObj["children"].type() != data::json::value::TYPE_NIL) {
    data::json::array& childrArr = uiObj["children"].unwrap<data::json::array>();
    ::ui::control* chictrl = NULL;
    for (int chi = 0; chi < childrArr.size(); chi++) {
      data::json::object& chiObj = childrArr[chi].unwrap<data::json::object>();
      if (!parse_ui_ctrl(chiObj, chictrl)) {
        return false;
      }
      ctrl->addChild(chictrl);
    }
  }

  return true;
}

bool
constr_pos(data::json::object& posObj, ::ui::pos& pos)
{
  structs::string type_;
  data::json::array args_;
  if (!parse_constr(posObj, type_, args_)) {
    return false;
  }
  if (!data::json::type_eq(type_, "pos")) {
    return false;
  }

  pos = ::ui::pos();

  for (int dim_ = 0; dim_ < args_.size(); dim_++) {

    if (dim_ < 2) {
      data::json::array& darr = args_[dim_].unwrap<data::json::array>();
      pos.vert[dim_] = 0.0f;
      pos.func[dim_] = ::ui::pos::FUNC_AFTER;

      if (darr.size() == 2) {
        double sizen_ = darr[0].unwrap<double>();
        pos.vert[dim_] = sizen_;
        structs::string& funct_ = darr[1].unwrap<structs::string>();
        if (funct_ == "px") {
          pos.func[dim_] = ::ui::pos::FUNC_PIXEL;
        } else if (funct_ == "%") {
          pos.func[dim_] = ::ui::pos::FUNC_PERCENT;
        } else {
          ASSERT(false);
        }
      }
    } else if (dim_ == 2) {
      data::json::array& piva_ = (args_[2]).unwrap<data::json::array>();
      pos.pivot.horDir = ::ui::pivot::HLEFT;
      structs::string& wp_ = piva_[0].unwrap<structs::string>();
      if (wp_ == "center") {
        pos.pivot.horDir = ::ui::pivot::HCENTER;
      } else if (wp_ == "right") {
        pos.pivot.horDir = ::ui::pivot::HRIGHT;
      }
      pos.pivot.vertDir = ::ui::pivot::VTOP;
      wp_ = piva_[1].unwrap<structs::string>();
      if (wp_ == "middle") {
        pos.pivot.vertDir = ::ui::pivot::VMIDDLE;
      } else if (wp_ == "bottom") {
        pos.pivot.vertDir = ::ui::pivot::VBOTTOM;
      }
    }
  }
  return true;
}

bool
constr_size(data::json::object& sizeObj, ::ui::size& size)
{
  structs::string type_;
  data::json::array args_;
  if (!parse_constr(sizeObj, type_, args_)) {
    return false;
  }
  if (!data::json::type_eq(type_, "size")) {
    return false;
  }

  size = ::ui::size();

  for (int dim_ = 0; dim_ < args_.size(); dim_++) {
    data::json::array& darr = (args_[dim_]).unwrap<data::json::array>();
    size.vert[dim_] = 0.0f;
    size.func[dim_] = ::ui::size::FUNC_AUTO;

    if (darr.size() == 2) {
      double sizen_ = darr[0].unwrap<double>();
      size.vert[dim_] = sizen_;
      structs::string& funct_ = darr[1].unwrap<structs::string>();
      if (funct_ == "px") {
        size.func[dim_] = ::ui::size::FUNC_PIXEL;
      } else if (funct_ == "%") {
        size.func[dim_] = ::ui::size::FUNC_PERCENT;
      } else {
        ASSERT(false);
      }
    }
  }
  return true;
}

}
