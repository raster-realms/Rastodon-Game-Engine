#include "./list.h"

#include "../memory/allocators.h"

namespace structs {

  memory::allocator* default_list_alloc(){ return memory::allocator::default_allocator(); }
  memory::allocator* default_hashmap_alloc() { return memory::allocator::default_allocator(); }
  memory::allocator* default_string_alloc()
  {
    return memory::allocator::default_allocator();

    static memory::pool_allocator* str_pool_alloc_= NULL;
    if(str_pool_alloc_ == NULL)
    {
      str_pool_alloc_= new memory::pool_allocator();
    }
    return str_pool_alloc_;

  }

}