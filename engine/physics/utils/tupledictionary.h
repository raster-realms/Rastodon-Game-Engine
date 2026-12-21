// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_UTILS_TUPLEDICTIONARY_H_
#define ENGINE_PHYSICS_UTILS_TUPLEDICTIONARY_H_

#include "../../math.h"
#include "../../platf.h"

namespace physics {

  template<typename T> class tuple_dictionary
  {
  public:
    inline tuple_dictionary() {}

    inline T get(const _size i, const _size j)
    {
      _size i_ = i, j_= j;
      if(i_ > j_) { _size temp= j_; j_= i_; i_= temp; }
      static char key_[256];
      platf::snprintf(key_, 256, "%d-%d", (int)i_, (int)j_);
      T* slot = data[key_];
      if (slot == NULL) {
        return T();
      }
      return *slot;
    }

    inline void set(const _size i, const _size j, T& value)
    {
      _size i_ = i, j_ = j;
      if(i_ > j_) { _size temp= j_; j_= i_; i_= temp; }
      static char key_[256];
      platf::snprintf(key_, 256, "%d-%d", (int)i_, (int)j_);
      data.set(key_, value);
    }

    inline void clear() { data.clear(); }

    structs::hashmap<structs::string, T> data;
  };

}

#endif