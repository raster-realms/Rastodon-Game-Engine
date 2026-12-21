#ifndef ENGINE_STRUCTS_STRING_H_
#define ENGINE_STRUCTS_STRING_H_

#include "../ext.h"
#include "../math.h"
#include "../memory/allocators.h"
#include "../platf/functions.h"

#define NULL_STR structs::string::NULLSTR()

namespace structs {
class string;
}

namespace platf {
structs::string
trim(structs::string& str);
structs::string
trim(structs::string& str, const char chr, const bool ltrim, const bool rtrim);
} // namespace platf

namespace structs {

memory::allocator*
default_string_alloc();

class string
{
public:
  static const string& NULLSTR();

  inline string(memory::allocator* memalloc = default_string_alloc())
    : m_string(NULL)
    , m_length(0)
    , m_size(1)
    , m_allocator(memalloc)
  {
    ASSERT(m_allocator != NULL);
    m_string = m_allocator->new_arr_<char>(1); // new char[1];
    m_string[0] = '\0';
  }
  inline string(const uint32 len,
                const char fillChar = ' ',
                memory::allocator* memalloc = default_string_alloc())
    : m_string(NULL)
    , m_length(len)
    , m_size(len + 1)
    , m_allocator(memalloc)
  {
    ASSERT(m_allocator != NULL);
    m_string = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    for (int ci = 0; ci < m_size - 1; ci++)
      m_string[ci] = fillChar;
    m_string[m_size - 1] = '\0';
  }
  inline string(const char* str,
                memory::allocator* memalloc = default_string_alloc())
    : m_string(NULL)
    , m_length(0)
    , m_size(1)
    , m_allocator(memalloc)
  {
    ASSERT(m_allocator != NULL);
    m_length = platf::strlen(str);
    m_size = m_length + 1;

    m_string = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    platf::strcpy(m_string, str);
    m_string[m_size - 1] = '\0';
  }
  inline string(const string& str)
    : m_string(NULL)
    , m_length(0)
    , m_size(1)
  {
    m_length = platf::strlen(str.cstr());
    m_size = m_length + 1;
    m_allocator = str.m_allocator;

    ASSERT(m_allocator != NULL);
    m_string = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    platf::strcpy(m_string, str.cstr());
    m_string[m_size - 1] = '\0';
  }
  inline string(const char* str,
                uint32 starti,
                uint32 endi,
                memory::allocator* memalloc = default_string_alloc())
    : m_string(NULL)
    , m_length(0)
    , m_size(1)
    , m_allocator(memalloc)
  {
    ASSERT(m_allocator != NULL);

    if (str == NULL || starti >= endi) {
      m_length = 0;
      m_size = 1;
      m_string = m_allocator->new_arr_<char>(1);
      m_string[0] = '\0';
      return;
    }

    m_length = endi - starti;
    m_size = m_length + 1;

    m_string = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    platf::strncpy(m_string, &str[starti], m_length);
    m_string[m_size - 1] = '\0';
  }

  inline ~string()
  {
    ASSERT(m_allocator != NULL);
    if (m_string != NULL) {
      m_allocator->delete_arr_(m_string, m_size);
    } // delete[] m_string;
    m_string = NULL;
  }

  inline bool is_empty() const { return m_length == 0; }
  inline _size getLength() const { return m_length; }
  inline _size recomputeGetLength()
  {
    m_length = platf::strlen(m_string);
    return m_length;
  }
  inline _size size() const { return m_size; }
  inline char* cstr() const { return m_string; }

  inline string operator+(const char* str) const
  {
    ASSERT(m_allocator != NULL);

    const int len__ = platf::strlen(str) + m_length + 1;
    char* dest_ = m_allocator->new_arr_<char>(len__); // new char[len__];
    platf::concat(m_string, str, dest_);

    string val_ = string(dest_);
    m_allocator->delete_arr_(dest_, len__); // delete[] dest_;
    return val_;
  }
  inline string operator+(const string& str) const
  {
    string str__ = ((*this) + str.cstr());
    return str__;
  }
  inline string& operator=(const string& str) { return (*this) = str.cstr(); }

  inline string& operator=(const char* str)
  {
    ASSERT(m_allocator != NULL);

    if (m_string != NULL) {
      m_allocator->delete_arr_(m_string, m_size);
    } // delete[] m_string; }
    m_length = platf::strlen(str);
    m_size = m_length + 1;

    m_string = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    platf::strcpy(m_string, str);
    m_string[m_size - 1] = '\0';
    return *this;
  }
  inline string& operator+=(const string& str)
  {
    (*this) += str.cstr();
    return (*this);
  }
  inline string& operator+=(const char* str)
  {
    ASSERT(m_allocator != NULL);

    m_length = m_length + platf::strlen(str);
    m_size = m_length + 1;

    const int len__ = m_length + 1;

    char* dest_ = m_allocator->new_arr_<char>(len__); // new char[len__];
    platf::concat(m_string, str, dest_);
    if (m_string != NULL) {
      m_allocator->delete_arr_(m_string, m_size);
    } // delete[] m_string;
    m_string =
      m_allocator->new_arr_<char>(m_length + 1); // new char[m_length+1];
    platf::memcpy(m_string, dest_, m_length);
    m_string[m_size - 1] = '\0';
    m_allocator->delete_arr_(dest_, len__); // delete[] dest_;
    return (*this);
  }
  inline string& operator+=(char ch)
  {
    char buf[2] = {ch, '\0'};
    return (*this) += buf;
  }
  inline bool operator==(const char* str) const
  {
    return platf::strcmp(cstr(), str) == 0;
  }
  inline bool operator==(const structs::string& str) const
  {
    return platf::strcmp(cstr(), str.cstr()) == 0;
  }
  inline bool equals_i(const char* str) const
  {
    return platf::stricmp(cstr(), str) == 0;
  }
  inline bool equals_i(const structs::string& str) const
  {
    return platf::stricmp(cstr(), str.cstr()) == 0;
  }

  inline bool operator!=(const char* str) const { return !(*this == str); }
  inline bool operator!=(const structs::string& str) const
  {
    return !(*this == str);
  }
  inline void resize(const uint32 newlen)
  {
    ASSERT(m_allocator != NULL);

    _size oldSize = m_size;
    m_length = newlen;
    m_size = newlen + 1;

    // ASSERT(newlen > 0);
    char* newstr = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    if (m_string != NULL) {
      ASSERT(oldSize > 0 && m_size > 0);
      platf::strcpy(newstr, m_string);
      m_allocator->delete_arr_(
        m_string, oldSize); // delete[] m_string; // mistakes everywhere!!!!!
    }
    m_string = newstr;
    m_string[m_size - 1] = '\0';
    // m_length = platf::strlen(m_string);
  }

  inline void reserve(const uint32 newsize)
  {
    ASSERT(m_allocator != NULL);
    if (m_size >= newsize) {
      return;
    }
    _size oldSize = m_size;
    m_size = newsize;
    char* newstr = m_allocator->new_arr_<char>(m_size); // new char[m_size];
    if (m_string != NULL) {
      platf::strcpy(newstr, m_string);
      m_allocator->delete_arr_(m_string, oldSize); // delete[] m_string;
    }
    m_string = newstr;
    m_length = platf::strlen(m_string);
    for (int i = m_length; i < m_size; i++) {
      m_string[i] = '\0';
    }
  }

  inline bool starts_with(const char* prefix) const
  {
    return platf::strncmp(m_string, prefix, platf::strlen(prefix)) == 0;
  }

  inline bool contains(const char* ch) const
  {
    return platf::str_find(ch, m_string, 0) != cNPOS;
  }

  inline _size find(const char* ch) const
  {
    return platf::str_find(ch, m_string, 0);
  }

  inline string substr(_size start, _size length = cNPOS) const
  {
    if (start >= m_length) {
      return string();
    }
    if (length == cNPOS || start + length > m_length) {
      length = m_length - start;
    }
    return string(m_string + start, 0, length, m_allocator);
  }

  inline string trim() const
  {
    string tmp = *this;
    return platf::trim(tmp);
  }

  inline string trim_left() const
  {
    string tmp = *this;
    return platf::trim(tmp, ' ', true, false);
  }

  inline string trim_right() const
  {
    string tmp = *this;
    return platf::trim(tmp, ' ', false, true);
  }

private:
  int m_size;
  int m_length;
  char* m_string;

  memory::allocator* m_allocator;

  // static string null_str;
};

} // namespace structs

#endif
