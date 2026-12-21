#ifndef ENGINE_DATA_PROPERTY_H_
#define ENGINE_DATA_PROPERTY_H_

#include "../dll.h"
#include "../ext.h"
#include "../structs.h"
#include "./json/helpers.h"
#include "./json/jsmnpp.h"

namespace data {

extern ENGINE_DATA bool properties_silent_mode_enabled;

#define PROPERTIES_DO_SILENT(code)                                             \
  {                                                                            \
    const bool old_properties_silent_state =                                   \
      data::properties_silent_mode_enabled;                                    \
    data::properties_silent_mode_enabled = true;                               \
    { code } data::properties_silent_mode_enabled =                            \
      old_properties_silent_state;                                             \
  }

class property_dictionary;

// A value of a component that goes to json under its name, and tells its
// component when it is changed.
class property_base
{
public:
  property_base(const structs::string& propertyname, property_dictionary* own);
  virtual ~property_base() {}

  virtual bool to_json(data::json::value* val) = 0;
  virtual bool from_json(data::json::value* val) = 0;

  property_dictionary* const owner;

protected:
  void send_property_changed(bool silent);

private:
  property_base(const property_base&);
  property_base& operator=(const property_base&);
};

class property_dictionary
{
public:
  property_dictionary();
  // (the properties are of this one, the copy has its own)
  property_dictionary(const property_dictionary& oth);
  virtual ~property_dictionary() {}

  structs::hashmap<structs::string, property_base*> properties;

  bool skip_to_json;

  virtual void to_json(data::json::object* changes_obj);
  virtual void from_json(data::json::object* changes_obj);

protected:
  friend class property_base;
  virtual void on_property_changed(bool silent) {}
};

template<typename T>
class property : public property_base
{
public:
  inline property(const structs::string& name,
                  const T& initval,
                  property_dictionary* own)
    : property_base(name, own)
    , val(initval)
  {}

  inline T& set(const T& newval, bool silent = false)
  {
    if (newval != val) {
      val = newval;
      send_property_changed(silent);
    }
    return val;
  }

  virtual bool to_json(data::json::value* jsonval)
  {
    return data::json::to_json(val, jsonval);
  }
  virtual bool from_json(data::json::value* jsonval)
  {
    T newval = T();
    const bool parsed = data::json::parse(jsonval, &newval);
    val = newval;
    send_property_changed(true);
    return parsed;
  }

  inline T& operator=(const T& newval) { return set(newval); }
  inline const T& operator*() const { return val; }
  inline const T* operator->() const { return &val; }
  inline T* operator()() { return &val; }

  T val;
};

typedef property<int64> property_int;

} // namespace data
#endif
