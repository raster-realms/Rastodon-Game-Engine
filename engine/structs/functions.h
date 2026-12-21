#ifndef ENGINE_STRUCTS_FUNCTIONS_H_
#define ENGINE_STRUCTS_FUNCTIONS_H_

#include "./string.h"
#include "./list.h"

namespace structs {

  const structs::list<structs::string> explode(const structs::string& s, const char& c= ' ');

}

#endif