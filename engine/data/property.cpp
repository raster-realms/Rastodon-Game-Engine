#include "./property.h"

#include "./json/helpers.h"

namespace data {

bool properties_silent_mode_enabled = false;

property_base::property_base(const structs::string& propertyname,
                             property_dictionary* own)
  : owner(own)
{
  ASSERT(owner != NULL && propertyname.getLength() > 0);
  owner->properties.set(propertyname, this);
}

void
property_base::send_property_changed(bool silent)
{
  owner->on_property_changed(silent);
}

property_dictionary::property_dictionary()
  : skip_to_json(false)
{}

property_dictionary::property_dictionary(const property_dictionary& oth)
  : skip_to_json(oth.skip_to_json)
{}

void
property_dictionary::to_json(data::json::object* changes_obj)
{
  if (skip_to_json) {
    return;
  }
  for (_size mi = 0; mi < properties.values().size(); mi++) {
    structs::string& key_ = properties.keys()[mi];
    (*changes_obj)[key_] = data::json::value();
    const bool written =
      properties.values()[mi]->to_json(&(*changes_obj)[key_]);
    ASSERT(written);
    (void)written;
  }
}
void
property_dictionary::from_json(data::json::object* changes_obj)
{
  for (_size mi = 0; mi < properties.values().size(); mi++) {
    structs::string& key_ = properties.keys()[mi];
    data::json::value* val_ = &(*changes_obj)[key_];
    if (val_->type() != data::json::value::TYPE_NIL) {
      // (not inside the ASSERT: that is gone in a release build)
      const bool parsed = properties.values()[mi]->from_json(val_);
      ASSERT(parsed);
      (void)parsed;
    }
  }
}

} // namespace data
