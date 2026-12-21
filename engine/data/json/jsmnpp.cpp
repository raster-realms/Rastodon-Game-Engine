#include "jsmnpp.h"

#include "../../3rdparty/jsmn/jsmn.h"
#include "../../res.h"

namespace data {
namespace json {

// maximum token size
const int MAX_TOKEN_SIZE = 1000000;

// most have a few keys, the 128 buckets a map has by default cost a lot here
object::object()
  : m_map(16)
{
}
object::object(const object& other)
{
  m_map = structs::hashmap<structs::string, value>(other.m_map);
}
object::~object() {}

object&
object::operator=(const object& other)
{
  ASSERT(this != NULL);
  if (this == &other)
    return *this;
  m_map = structs::hashmap<structs::string, value>(other.m_map);
  return *this;
}
value&
object::operator[](const structs::string& key)
{
  // return *object_[key];
  value* retVal = m_map[key];
  if (retVal == NULL) {
    retVal = &m_map.set(key.cstr(), value());
  }
  return *retVal;
}
const value&
object::operator[](const structs::string& key) const
{
  const value* retVal = m_map[key];
  ASSERT(retVal != NULL);
  return *retVal;
}

array::array() {}
array::array(const array& other)
{
  m_items = structs::list<value>(other.m_items);
}
array::~array() {}

array&
array::operator=(const array& other)
{
  ASSERT(this != NULL);
  if (this == &other)
    return (*this);
  m_items = structs::list<value>(other.m_items);
  return (*this);
}
value&
array::operator[](_size index)
{
  ASSERT(index < m_items.size());
  return m_items[index];
}
const value&
array::operator[](_size index) const
{
  ASSERT(index < m_items.size());
  return m_items[index];
}

void
array::push(const value& value)
{
  m_items.push_back(value);
}
void
array::clear()
{
  m_items.clear();
}

void
value::common_init()
{
  o_ = NULL;
  a_ = NULL;
  s_ = NULL;
  num_ = 0.0f;
  b_ = false;
}
void
value::common_destroy()
{
  mSAFE_DELETE(o_);
  mSAFE_DELETE(a_);
  mSAFE_DELETE(s_);
}

value::value()
  : type_(TYPE_NIL)
{
  common_init();
}
value::value(const object& o)
  : type_(TYPE_OBJECT)
{
  common_init();
  o_ = new object(o);
}
value::value(const array& a)
  : type_(TYPE_ARRAY)
{
  common_init();
  a_ = new array(a);
}
value::value(const string& s)
  : type_(TYPE_STRING)
{
  common_init();
  s_ = new string(s);
}
value::value(const char* s)
  : type_(TYPE_STRING)
{
  common_init();
  s_ = new string(s);
}

value::value(const number& num)
  : type_(TYPE_NUMBER)
{
  common_init();
  num_ = num;
}
value::value(const int num)
  : type_(TYPE_NUMBER)
{
  common_init();
  num_ = num;
}
value::value(const boolean& b)
  : type_(TYPE_BOOLEAN)
{
  common_init();
  b_ = b;
}
value::value(const value& other)
  : type_(other.type_)
{
  common_init();
  (*this) = other;
  /*
  common_init();
  switch (type_) {
  case json::value::TYPE_BOOLEAN:
    b_ = other.b_; break;
  case json::value::TYPE_NUMBER:
    num_ = other.num_; break;
  case json::value::TYPE_STRING:
    s_ = new string(*other.s_);  break;
  case json::value::TYPE_ARRAY:
    a_ = new array(*other.a_);  break;
  case json::value::TYPE_OBJECT:
    o_ = new object(*other.o_); break;
  case json::value::TYPE_NIL:
  default:
    break;
  }*/
}
value::~value()
{
  common_destroy();
}

value&
value::operator=(const value& other)
{
  if (this == &other)
    return *this;
  common_destroy();
  common_init();
  type_ = other.type_;
  switch (type_) {
    case json::value::TYPE_BOOLEAN:
      b_ = other.b_;
      break;
    case json::value::TYPE_NUMBER:
      num_ = other.num_;
      break;
    case json::value::TYPE_STRING:
      s_ = new string(*other.s_);
      break;
    case json::value::TYPE_ARRAY:
      a_ = new array(*other.a_);
      break;
    case json::value::TYPE_OBJECT:
      o_ = new object(*other.o_);
      break;
    case json::value::TYPE_NIL:
    default:
      break;
  }
  return *this;
}

// unwrappers

template<>
number&
value::unwrap<number>()
{
  ASSERT(type_ == TYPE_NUMBER);
  return num_;
}
template<>
const number&
value::unwrap<number>() const
{
  ASSERT(type_ == TYPE_NUMBER);
  return num_;
}

template<>
boolean&
value::unwrap<boolean>()
{
  ASSERT(type_ == TYPE_BOOLEAN);
  return b_;
}
template<>
const boolean&
value::unwrap<boolean>() const
{
  ASSERT(type_ == TYPE_BOOLEAN);
  return b_;
}

template<>
string&
value::unwrap<string>()
{
  ASSERT(type_ == TYPE_STRING);
  return *s_;
}
template<>
const string&
value::unwrap<string>() const
{
  ASSERT(type_ == TYPE_STRING);
  return *s_;
}

template<>
object&
value::unwrap<object>()
{
  ASSERT(type_ == TYPE_OBJECT);
  return *o_;
}
template<>
const object&
value::unwrap<object>() const
{
  ASSERT(type_ == TYPE_OBJECT);
  return *o_;
}

template<>
array&
value::unwrap<array>()
{
  ASSERT(type_ == TYPE_ARRAY);
  return *a_;
}
template<>
const array&
value::unwrap<array>() const
{
  ASSERT(type_ == TYPE_ARRAY);
  return *a_;
}

value&
value::operator[](const structs::string& key)
{
  ASSERT(type_ == TYPE_OBJECT);
  value& res = (*o_)[key];
  return res;
}
const value&
value::operator[](const structs::string& key) const
{
  ASSERT(type_ == TYPE_OBJECT);
  return (*o_)[key];
}

value&
value::operator[](int index)
{
  ASSERT(type_ == TYPE_ARRAY);
  return (*a_)[index];
}
const value&
value::operator[](int index) const
{
  ASSERT(type_ == TYPE_ARRAY);
  return (*a_)[index];
}

structs::string
value::as_string() const
{
  return serialize(*this, data::json::serialization_args('\ ', '\ '));
}

static structs::string
string_from_buf(const char* buf, const int len)
{
  const int n = len < 0 ? 0 : len;
  structs::string s((uint32)n, '\0');
  if (n > 0 && buf != NULL && s.cstr() != NULL) {
    platf::memcpy(s.cstr(), buf, (_size)n);
    s.cstr()[n] = '\0';
  }
  return s;
}

static bool
json_is_hex(const char c)
{
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}

static structs::string
json_unescape_range(const char* js, const int start, const int end)
{
  const int maxLen = end > start ? (end - start) : 0;
  char* buf = new char[(_size)maxLen + 1u];
  int w = 0;
  for (int i = start; i < end; ++i) {
    const char c = js[i];
    if (c != '\\' || i + 1 >= end) {
      buf[w++] = c;
      continue;
    }
    const char n = js[++i];
    switch (n) {
      case '"':
      case '\\':
      case '/':
        buf[w++] = n;
        break;
      case 'b':
        buf[w++] = '\b';
        break;
      case 'f':
        buf[w++] = '\f';
        break;
      case 'n':
        buf[w++] = '\n';
        break;
      case 'r':
        buf[w++] = '\r';
        break;
      case 't':
        buf[w++] = '\t';
        break;
      case 'u':
        i += 4;
        break;
      default:
        buf[w++] = n;
        break;
    }
  }
  buf[w] = '\0';
  structs::string out = string_from_buf(buf, w);
  delete[] buf;
  return out;
}

static structs::string
json_escape(const structs::string& s)
{
  const _size n = s.getLength();
  char* buf = new char[n * 2u + 1u];
  int w = 0;
  const char* p = s.cstr();
  for (_size i = 0; i < n; ++i) {
    const char c = p[i];
    switch (c) {
      case '"':
        buf[w++] = '\\';
        buf[w++] = '"';
        break;
      case '\\':
        buf[w++] = '\\';
        buf[w++] = '\\';
        break;
      case '\b':
        buf[w++] = '\\';
        buf[w++] = 'b';
        break;
      case '\f':
        buf[w++] = '\\';
        buf[w++] = 'f';
        break;
      case '\n':
        buf[w++] = '\\';
        buf[w++] = 'n';
        break;
      case '\r':
        buf[w++] = '\\';
        buf[w++] = 'r';
        break;
      case '\t':
        buf[w++] = '\\';
        buf[w++] = 't';
        break;
      default:
        buf[w++] = c;
        break;
    }
  }
  buf[w] = '\0';
  structs::string out = string_from_buf(buf, w);
  delete[] buf;
  return out;
}

static structs::string
json_fix_invalid_escapes(const char* js, const int len)
{
  const int cap = len * 2 + 8;
  char* buf = new char[(_size)cap];
  int w = 0;
  bool in_str = false;
  bool esc = false;
  for (int i = 0; i < len && w < cap - 2; ++i) {
    const char c = js[i];
    if (c == '\0') {
      break;
    }
    if (!in_str) {
      if (c == '"') {
        in_str = true;
      }
      buf[w++] = c;
      continue;
    }
    if (esc) {
      esc = false;
      buf[w++] = c;
      continue;
    }
    if (c == '\\') {
      if (i + 1 >= len || js[i + 1] == '\0') {
        buf[w++] = '\\';
        buf[w++] = '\\';
        continue;
      }
      const char n = js[i + 1];
      bool valid = n == '"' || n == '\\' || n == '/' || n == 'b' || n == 'f' ||
                   n == 'n' || n == 'r' || n == 't';
      if (n == 'u' && i + 5 < len) {
        valid = json_is_hex(js[i + 2]) && json_is_hex(js[i + 3]) &&
                json_is_hex(js[i + 4]) && json_is_hex(js[i + 5]);
      }
      if (valid) {
        buf[w++] = c;
        esc = true;
      } else {
        buf[w++] = '\\';
        buf[w++] = '\\';
      }
      continue;
    }
    if (c == '"') {
      in_str = false;
    }
    buf[w++] = c;
  }
  buf[w] = '\0';
  structs::string out = string_from_buf(buf, w);
  delete[] buf;
  return out;
}

void
parse_file(platf::file_ifc* file, data::json::object*& o)
{
  o = NULL;
  if (file == NULL) {
    return;
  }
  _size fileSize = file->totalSize();
  structs::string jsonbuff = structs::string((uint32)fileSize, '\0');
  // less than the file's size when it has CRLF line ends (text mode), and what
  // is behind it in the buffer is not empty
  const _size got = file->read(jsonbuff.cstr(), 1, fileSize);
  jsonbuff.cstr()[got < fileSize ? got : fileSize] = '\0';
  jsonbuff.recomputeGetLength();
  parse(jsonbuff, o);
}

void
parse_file(const char* filename, data::json::object*& o)
{
  o = NULL;
  if (filename == NULL || filename[0] == '\0' ||
      !platf::fileExists(filename)) {
    return;
  }
  platf::file_ifc* file = platf::openFile(filename, "r");
  parse_file(file, o);
  discardFile(file);
}

static int
parse_object(const char* js, const jsmntok_t* token, object& out);

// Reads the token and what is in it straight into `out` (an empty value), a
// returned value would be copied with all its contents at every level. Returns
// how many tokens it took.
static int
parse_value(const char* js, const jsmntok_t* token, value& out)
{
  if (token->type == JSMN_STRING) {
    out = value(json_unescape_range(js, token->start, token->end));
    return 1;
  }

  if (token->type == JSMN_PRIMITIVE) {
    if (js[token->start] == 't') {
      out = value(true);
    } else if (js[token->start] == 'f') {
      out = value(false);
    } else if (js[token->start] != 'n') {
      structs::string s(js, token->start, token->end);
      out = value(platf::stod(s.cstr()));
    }
    return 1;
  }

  if (token->type == JSMN_ARRAY) {
    out = value(array());
    structs::list<value>& items = out.unwrap<array>().items();
    if (token->size > 0) {
      items.resize(token->size);
    }
    int offset = 1;
    for (int i = 0; i < token->size; i++) {
      offset += parse_value(js, token + offset, items[i]);
    }
    return offset;
  }

  if (token->type == JSMN_OBJECT) {
    out = value(object());
    return parse_object(js, token, out.unwrap<object>());
  }

  // Unsupported token type!
  return 1;
}

static int
parse_object(const char* js, const jsmntok_t* token, object& out)
{
  int offset = 1;
  for (int i = 0; i < token->size; i++) {
    value key;
    offset += parse_value(js, token + offset, key);
    if (key.type() == value::TYPE_STRING) {
      value& val = out[key.unwrap<string>()];
      val = value(); // the last one of two equal keys is kept
      offset += parse_value(js, token + offset, val);
    } else {
      value skipped;
      offset += parse_value(js, token + offset, skipped);
    }
  }
  return offset;
}

void
parse(const structs::string& jsonSTRING, data::json::object*& o)
{
  o = NULL;
  const structs::string sanitized =
    json_fix_invalid_escapes(jsonSTRING.cstr(), (int)jsonSTRING.getLength());
  const char* buff = sanitized.cstr();
  const int buff_size = (int)sanitized.getLength();
  if (buff_size <= 0) {
    return;
  }

  jsmn_parser parser;
  jsmn_init(&parser);
  int token_size = MAX_TOKEN_SIZE;
  jsmntok_t* tokens = new jsmntok_t[token_size];
  if (tokens == NULL) {
    return;
  }

  int r = jsmn_parse(&parser, buff, buff_size, tokens, token_size);
  if (r < 1 || tokens[0].type != JSMN_OBJECT) {
    delete[] tokens;
    return;
  }

  o = new data::json::object();
  parse_object(buff, tokens, *o);
  delete[] tokens;
}

void
tabulate(structs::string& str, const char tabchar, const int tabcnt)
{
  if (tabcnt <= 0) {
    return;
  }
  if (tabchar == ' ') {
    for (int i = 0; i < tabcnt * 2; i++) {
      str += ' ';
    }
    return;
  }
  for (int i = 0; i < tabcnt; i++) {
    str += tabchar;
  }
}

serialization_args serialization_args::def = serialization_args();

structs::string
serialize(const value& value, const serialization_args& args)
{
  const char tabsmvl = args.tabsmvl;
  const char nlsmvl = args.nlsmvl;
  const int tablev = args.tablev;
  const value::Type type = value.type();
  if (type == value::TYPE_BOOLEAN) {
    if (value.unwrap<boolean>() == true)
      return structs::string("true");
    else
      return structs::string("false");
  }

  if (type == value::TYPE_STRING) {
    structs::string res_ = structs::string("\"");
    (res_) += json_escape(value.unwrap<string>());
    (res_) += "\"";
    return res_;
  }

  if (type == value::TYPE_NIL) {
    return structs::string("null");
  }

  serialization_args sublev_args = args;
  sublev_args.tablev++;

  if (type == value::TYPE_NUMBER) {
    structs::string outp = structs::string(64);
    double numberVal = static_cast<double>(value.unwrap<number>());
    int numberValInt = (int)numberVal;
    if (numberVal == numberValInt) {
      platf::sprintf(outp.cstr(), "%d", numberValInt);
    } else {
      platf::sprintf(outp.cstr(), "%f", numberVal);
    }

    return outp;
  }
  if (type == value::TYPE_ARRAY) {
    const array& a = value.unwrap<array>();
    structs::string s;
    (s) += "[";
    (s) += nlsmvl;

    for (int i = 0; i < (a.size() > 0 ? a.size() - 1 : 0); i++) {
      tabulate(s, tabsmvl, tablev + 1);
      (s) += serialize(a[i], sublev_args) + ",";
      (s) += nlsmvl;
    }
    if (a.size() >= 1) {
      tabulate(s, tabsmvl, tablev + 1);
      (s) += serialize(a[a.size() - 1], sublev_args);
    }
    if (a.size() > 0) {
      (s) += nlsmvl;
    }
    tabulate(s, tabsmvl, tablev);
    (s) += "]";
    return s;
  }

  if (type == value::TYPE_OBJECT) {
    return serialize(value.unwrap<object>(), args);
  }

  return "";
}

structs::string
serialize(const object& o, const serialization_args& args)
{
  const char tabsmvl = args.tabsmvl;
  const char nlsmvl = args.nlsmvl;
  const int tablev = args.tablev;

  serialization_args sublev_args = args;
  sublev_args.tablev++;

  structs::string s = structs::string();
  (s) += "{";
  s += nlsmvl;
  _size cnt_ = o.map().size();
  for (_size it = 0; it < cnt_; it++) {
    // ASSERT(keyvals__[it] != NULL);
    auto keyval_ = o.map().keyval(it);
    const structs::string& key = keyval_.first;
    tabulate(s, tabsmvl, tablev + 1);
    (s) += "\"";
    (s) += json_escape(key) + "\": ";
    value& val_ = keyval_.second;
    (s) += serialize(val_, sublev_args);

    if (it < cnt_ - 1) {
      (s) += ",";
      (s) += nlsmvl;
    }
  }
  if (cnt_ > 0) {
    (s) += nlsmvl;
  }
  tabulate(s, tabsmvl, tablev);
  (s) += "}";
  return s;
}

} // namespace json
} // namespace data