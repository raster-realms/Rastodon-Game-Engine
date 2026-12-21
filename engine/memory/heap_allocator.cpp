// Adapted from ReactPhysics3D (zlib licence, see engine/memory/LICENSE.txt), and changed.
#include "./allocators.h"

namespace memory {

  heap_allocator::memory_unit_header::memory_unit_header(
      _size chnksize, memory_unit_header* previousUnit
    , memory_unit_header* nextUnit, bool isNextContiguousMemory
  ): 
      chunksize(chnksize), is_allocated(false), previous_unit(previousUnit)
    , next_unit(nextUnit), is_next_contiguous_memory(isNextContiguousMemory)
  {
    ASSERT(chunksize > 0);
  }

  _size heap_allocator::INIT_ALLOCATED_SIZE = 1024; // 5 Mb

  heap_allocator::heap_allocator(_size initallocatedmemory):
      allocator(), m_allocated_memory(0)
    , m_memory_units(NULL), m_cached_free_unit(NULL)
  {

  #ifdef ENV_MODE_DEBUG
    m_N_times_allocate_method_called = 0;
  #endif

    reserve(initallocatedmemory == 0 ? INIT_ALLOCATED_SIZE : initallocatedmemory);
  }

  heap_allocator::~heap_allocator() 
  {
  #ifndef NDEBUG
    //check that the allocate() and release() methods have been called the same number of times to avoid memory leaks.
    ASSERT(m_N_times_allocate_method_called == 0);
  #endif

    //release the memory allocated for memory unit
    memory_unit_header* unit = m_memory_units;
    while (unit != NULL)
    {
      ASSERT(!unit->is_allocated);

      memory_unit_header* next_unit = unit->next_unit;

      //destroy the unit
      unit->~memory_unit_header();
      //double check next line, not entirely sure about it
      allocator::_default_delete_arr_<byte>((byte*)unit,  unit->chunksize + sizeof(memory_unit_header));

      unit = next_unit;
    }
  }

  bool heap_allocator::allow_allocate(void* pointer, _size size)
  {
    //we cannot allocate zero bytes
    return size > 0;
  }

  //allocate memory of a given size (in bytes) and return a pointer to the allocated memory.
  void heap_allocator::on_allocate(void*& pointer, _size size)
  {
    ASSERT(size > 0);

    //we cannot allocate zero bytes
    if(size == 0) { pointer= NULL; return; }

  #ifdef ENV_MODE_DEBUG
    m_N_times_allocate_method_called++;
  #endif

    memory_unit_header* currentUnit = m_memory_units;
    ASSERT(m_memory_units->previous_unit == NULL);

    //if there is a cached free memory unit
    if (m_cached_free_unit != NULL)
    {
      ASSERT(!m_cached_free_unit->is_allocated);

      //if the cached free memory unit matches the request
      if (size <= m_cached_free_unit->chunksize)
      {
        currentUnit = m_cached_free_unit;
        m_cached_free_unit = NULL;
      }
    }

    //for each memory unit
    while (currentUnit != NULL)
    {
      //if we have found a free memory unit with size large enough for the allocation request
      if (!currentUnit->is_allocated && size <= currentUnit->chunksize)
      {
        //split the free memory unit in two memory units, one with the requested memory size and a second one with the left over space
        split_memory_unit(currentUnit, size);
        break;
      }

      currentUnit = currentUnit->next_unit;
    }

    //if we have not found a large enough memory unit we need to allocate more memory
    if (currentUnit == NULL)
    {
      reserve((m_allocated_memory + size) * 2);

      ASSERT(m_cached_free_unit != NULL);
      ASSERT(!m_cached_free_unit->is_allocated);

      //the cached free memory unit is large enough at this point
      currentUnit = m_cached_free_unit;

      ASSERT(currentUnit->chunksize >= size);
      split_memory_unit(currentUnit, size);
    }

    currentUnit->is_allocated = true;

    //cache the next memory unit if it is not allocated
    if (currentUnit->next_unit != NULL && !currentUnit->next_unit->is_allocated)
    {
      m_cached_free_unit = currentUnit->next_unit;
    }

    //return a pointer to the memory area inside the unit
    pointer= mSTAT_CAST(void*, reinterpret_cast<unsigned char*>(currentUnit) 
      + sizeof(memory_unit_header));
  }

  bool heap_allocator::allow_release(void* pointer, _size size)
  {
    //cannot release a 0-byte allocated memory
    return size > 0;
  }

  //release previously allocated memory.
  void heap_allocator::on_release(void*& pointer, _size size)
  {
    ASSERT(size > 0);

    //cannot release a 0-byte allocated memory
    if(size == 0) return;

  #ifdef ENV_MODE_DEBUG
    m_N_times_allocate_method_called--;
  #endif

    unsigned char* unitLocation = static_cast<unsigned char*>(pointer) - sizeof(memory_unit_header);
    memory_unit_header* unit = reinterpret_cast<memory_unit_header*>(unitLocation);
    ASSERT(unit->is_allocated);
    unit->is_allocated = false;

    memory_unit_header* currentUnit = unit;
    pointer= NULL;//don't truly delete

    //if the last is free, and we have just freed the current one, we should merge them together
    if (
         unit->previous_unit != NULL && !unit->previous_unit->is_allocated
      && unit->previous_unit->is_next_contiguous_memory
    ) {

      currentUnit = unit->previous_unit;
      merge_units(unit->previous_unit, unit);// Merge the two contiguous memory units
    }

    //if the next is free, and we have just freed the current one, we should merge them together
    if (currentUnit->next_unit != NULL && !currentUnit->next_unit->is_allocated && currentUnit->is_next_contiguous_memory)
    {
      //merge the two contiguous memory units
      merge_units(currentUnit, currentUnit->next_unit);
    }

    m_cached_free_unit = currentUnit;
  }

  //split a memory unit in two units. One of size "size" and the second with left over space. The second unit is put into the free memory units
  void heap_allocator::split_memory_unit(memory_unit_header* unit, _size size)
  {
    ASSERT(unit->chunksize >= size);
    ASSERT(!unit->is_allocated);

    //split the free memory unit in two memory units, one with the requested memory size and a second one with the left over space
    if (size + sizeof(memory_unit_header) < unit->chunksize)
    {
      ASSERT(unit->chunksize - size > 0);

      //create a new memory unit with left over space
      unsigned char* newUnitLocation = (reinterpret_cast<unsigned char*>(unit)) + sizeof(memory_unit_header) + size;
      memory_unit_header* newUnit = new (mSTAT_CAST(void*, newUnitLocation)) memory_unit_header(unit->chunksize - sizeof(memory_unit_header) - size, unit, unit->next_unit, unit->is_next_contiguous_memory);
      ASSERT(newUnit->next_unit != newUnit);
      unit->next_unit = newUnit;
      if (newUnit->next_unit != NULL) { newUnit->next_unit->previous_unit = newUnit; }

      ASSERT(unit->next_unit != unit);
      unit->is_next_contiguous_memory = true;
      unit->chunksize = size;

      ASSERT(unit->previous_unit == NULL || unit->previous_unit->next_unit == unit);
      ASSERT(unit->next_unit == NULL || unit->next_unit->previous_unit == unit);

      ASSERT(newUnit->previous_unit == NULL || newUnit->previous_unit->next_unit == newUnit);
      ASSERT(newUnit->next_unit == NULL || newUnit->next_unit->previous_unit == newUnit);
    }
  }

  //merge two contiguous memory units that are not allocated.
  //memory unit 2 will be merged into memory unit 1 and memory unit 2 will be removed
  void heap_allocator::merge_units(memory_unit_header* unit1, memory_unit_header* unit2)
  {
    ASSERT(unit2->previous_unit == unit1);
    ASSERT(unit1->next_unit == unit2);
    ASSERT(!unit1->is_allocated);
    ASSERT(!unit2->is_allocated);
    ASSERT(unit1->is_next_contiguous_memory);

    unit1->chunksize += unit2->chunksize + sizeof(memory_unit_header);
    unit1->next_unit = unit2->next_unit;
    ASSERT(unit1->next_unit != unit1);
    if (unit2->next_unit != NULL) { unit2->next_unit->previous_unit = unit1; }
    unit1->is_next_contiguous_memory = unit2->is_next_contiguous_memory;

    //destroy unit 2
    unit2->~memory_unit_header();

    ASSERT(unit1->previous_unit == NULL || unit1->previous_unit->next_unit == unit1);
    ASSERT(unit1->next_unit == NULL || unit1->next_unit->previous_unit == unit1);
  }

  //reserve more memory for the allocator
  void heap_allocator::reserve(_size sizetoalloc)
  {
    //allocate memory
    void* memory = (void*)_default_new_arr_<byte>(sizetoalloc + sizeof(memory_unit_header));
    ASSERT(memory != NULL);

    //create a new memory unit for the allocated memory
    memory_unit_header* memoryUnit = new (memory) memory_unit_header(sizetoalloc, NULL, m_memory_units, false);

    if(m_memory_units != NULL) { m_memory_units->previous_unit = memoryUnit; }

    //add the memory unit at the beginning of the linked-list of memory units
    m_memory_units = memoryUnit;
    m_cached_free_unit = m_memory_units;
    m_allocated_memory += sizetoalloc;
  }

}