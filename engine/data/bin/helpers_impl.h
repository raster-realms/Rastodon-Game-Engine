#include "./helpers.h"
#include "./bin.h"

namespace data{

  template <typename T> void bin_read_number(res::stream* binstream, T* data, const uint32 len)
  {
    binstream->read_raw(data, len*sizeof(T));
  }

  void bin_read_string(res::stream* binstream, structs::string& str)
  {
    uint32 len= 0;
    bin_read_number<uint32>(binstream, &len, 1);
    str.resize(len);
    binstream->read_raw(str.cstr(), len*sizeof(char));//read string
  }

}

//bin doc parts impl
#include "./helpers_geom_impl.h"
#include "./helpers_anim_impl.h"
#include "./helpers_ctrl_impl.h"
#include "./helpers_scene_impl.h"
