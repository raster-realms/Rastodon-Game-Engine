#ifndef ENGINE_DATA_JSON_JSMNPP_H_
#define ENGINE_DATA_JSON_JSMNPP_H_

#include "../../dll.h"
#include "../../platf.h"

namespace data {
namespace json {

// JSON primitive
class value;

// JSON object
class object
{
public:
  object();
  object(const object& other);
  object& operator=(const object& other);
  ~object();

public:
  typedef structs::hashmap<structs::string, value> type;

  inline const type& map() const { return m_map; };
  inline type& map() { return m_map; };

  value& operator[](const structs::string& key);
  const value& operator[](const structs::string& key) const;

  inline uint32 size() const { return m_map.size(); }

  type m_map;
};

// JSON array
class array
{
public:
  array();
  array(const array& other);
  array& operator=(const array& other);
  ~array();

public:
  typedef structs::list<value> type;
  value& operator[](_size index);
  const value& operator[](_size index) const;

  void push(const value& value);
  void clear();

  inline uint32 size() const { return m_items.size(); }
  inline type& items() { return m_items; }
  inline const type& items() const { return m_items; }

  type m_items;
};

typedef double number;
typedef bool boolean;
typedef structs::string string;

// JSON primitive
class value
{
private:
  void common_init();
  void common_destroy();

public:
  value();
  value(const object& o);
  value(const array& a);
  value(const string& s);
  value(const char* s);
  value(const number& num);
  value(const int num);
  value(const boolean& b);

  value(const value& other);
  value& operator=(const value& other);
  ~value();

public:
  enum Type
  {
    TYPE_BOOLEAN,
    TYPE_NUMBER,
    TYPE_STRING,
    TYPE_ARRAY,
    TYPE_OBJECT,
    TYPE_NIL,
  };

  inline Type type() const { return type_; }
  template<typename T>
  T& unwrap();
  template<typename T>
  const T& unwrap() const;

  value& operator[](const structs::string& key);
  const value& operator[](const structs::string& key) const;

  value& operator[](int index);
  const value& operator[](int index) const;

  structs::string as_string() const;

private:
  object* o_;
  array* a_;
  string* s_;
  number num_;
  boolean b_;

  Type type_;
};

// value parse(const char* js, const jsmntok_t* token, int& count);
void
parse(const structs::string& jsonSTRING, data::json::object*& o);
void
parse_file(platf::file_ifc* file, data::json::object*& o);
void
parse_file(const char* filename, data::json::object*& o);

class serialization_args
{
public:
  static ENGINE_DATA serialization_args def;

  inline serialization_args(char tabs = '\t', char nls = '\n')
    : tabsmvl(tabs)
    , nlsmvl(nls)
    , tablev(0)
  {
  }
  inline serialization_args(const serialization_args& oth)
    : tabsmvl(oth.tabsmvl)
    , nlsmvl(oth.nlsmvl)
    , tablev(oth.tablev)
  {
  }

  char tabsmvl, nlsmvl;
  int tablev;
};

structs::string
serialize(const value& value,
           const serialization_args& args = serialization_args::def);
structs::string
serialize(const object& o,
           const serialization_args& args = serialization_args::def);

} // namespace json
} // namespace data
#endif