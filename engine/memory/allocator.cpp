// Adapted from ReactPhysics3D (zlib licence, see engine/memory/LICENSE.txt), and changed.
#include "./allocators.h"
#include <stdlib.h>

namespace memory {

  allocator* allocator::default_allocator()
  {
    static allocator* default_allocator__= NULL;
    if(default_allocator__ == NULL)
    {
      default_allocator__= new allocator();
    }
    return default_allocator__;
  }
  
  pool_allocator allocator::default_pool_allocator= pool_allocator();

  bool allocator::allow_allocate(void* pointer, _size size) { return true; }
  void allocator::on_allocate(void*& pointer, _size size) { pointer= NULL; }

  bool allocator::allow_release(void* pointer, _size size) { return true; }
  void allocator::on_release(void*& pointer, _size size) {}

}
