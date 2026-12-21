#include "./string.h"

#include <stdio.h>

namespace structs {

const structs::string&
structs::string::NULLSTR()
{
  static structs::string null_str = structs::string();
  return null_str;
}
}

namespace platf {
structs::string
trim(structs::string& str)
{
  return platf::trim(str, ' ', true, true);
}

structs::string
trim(structs::string& str, const char chr, const bool ltrim, const bool rtrim)
{
  _size strlen_ = str.getLength();
  if (strlen_ == 0)
    return str;
  _size lind = 0;
  _size rind = strlen_;

  _size ii = strlen_ - 1;
  _size k = 0;
  if (rtrim) {
    while (str.cstr()[ii] == chr || k > strlen_) {
      rind = ii;
      ii--;
      k++;
    }
  }
  ii = 0;
  k = 0;
  if (ltrim) {
    while (str.cstr()[ii] == chr || k > strlen_) {
      ii++;
      lind = ii;
      k++;
    }
  }
  return structs::string(str.cstr(), lind, rind);
}

}