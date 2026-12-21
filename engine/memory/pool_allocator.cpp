// Adapted from ReactPhysics3D (zlib licence, see engine/memory/LICENSE.txt), and changed.
#include "./allocators.h"
#include "../ext.h"

#include "../math.h"

namespace memory {

  /*
    A pool allocator is a useful and practical tool,
    which you can use to speed up your app in case 
    of many predefined size objects. As an exercise,
    experiment and extend the allocator with some other
    convenient methods: for example, allow deallocating
    a whole block at once if requested, and returning
    it back to the global OS allocator.
  */
  //pool_allocator pool_allocator::instance= pool_allocator();

  //Initialization of static variables
  //bool pool_allocator::is_map_size_to_head_index_initialized = false;
  //_size pool_allocator::m_unit_sizes[NB_HEAPS];
  //int pool_allocator::m_map_size_to_heap_index[MAX_UNIT_SIZE + 1];

  pool_allocator::pool_allocator(const _size max_unit_size):
      allocator()
    , MAX_UNIT_SIZE(mMAX(max_unit_size, 512))
    , NB_HEAPS(MAX_UNIT_SIZE/8)
    , BLOCK_SIZE(MAX_UNIT_SIZE*16)
    , m_free_memory_units(NULL)
    , m_unit_sizes(NULL)
    , m_map_size_to_heap_index(NULL)
  {

    //allocate lookup arrays
    m_free_memory_units= allocator::_default_new_arr_<memory_unit*>(NB_HEAPS);
    m_unit_sizes= allocator::_default_new_arr_<_size>(NB_HEAPS);
    m_map_size_to_heap_index= allocator::_default_new_arr_<int>(MAX_UNIT_SIZE+1);

    //Allocate some memory to manage the blocks
    m_N_allocated_memory_blocks = 64;
    m_N_current_memory_blocks = 0;
    //const _size sizeToAllocate = m_N_allocated_memory_blocks * sizeof(memory_block);
    m_memory_blocks= allocator::_default_new_arr_<memory_block>(m_N_allocated_memory_blocks);

    //ASSERT(false);
    //not sure about the next line - its OK, just setting every memblock pointer to NULL
    for(_size mb= 0; mb< m_N_allocated_memory_blocks; mb++)
    {
      m_memory_blocks[mb]= memory_block();
    }
    for(_size mu= 0; mu< NB_HEAPS; mu++)
    {
      m_free_memory_units[mu]= NULL;
    }
    //platf::memset(m_memory_blocks, 0, sizeToAllocate);//maybe NULL?
    //platf::memset(m_free_memory_units, 0, sizeof(m_free_memory_units));

  #ifdef ENV_MODE_DEBUG
    m_N_times_allocate_method_called = 0;
  #endif

    //If the m_map_size_to_heap_index has not been initialized yet
    //if(!is_map_size_to_head_index_initialized)
    {
      //Initialize the array that contains the sizes of the memory units that will be allocated in each different heap
      for(_size i= 0; i< NB_HEAPS; i++) { m_unit_sizes[i] = (i+1) * 8; }

      //Initialize the lookup table that maps the size to allocated to the corresponding heap we will use for the allocation
      _size j = 0;
      m_map_size_to_heap_index[0] = -1;//This element should not be used
      for (_size i=1; i <= MAX_UNIT_SIZE; i++)
      {
        if (i <= m_unit_sizes[j])
        {
          m_map_size_to_heap_index[i] = j;
        }
        else
        {
          j++;
          m_map_size_to_heap_index[i] = j;
        }
      }

      //is_map_size_to_head_index_initialized = true;
    }
  }

  pool_allocator::~pool_allocator()
  {
    //Release the memory allocated for each block
    for(_size i= 0; i< m_N_current_memory_blocks; i++) { allocator::_default_delete_arr_<byte>((byte*)m_memory_blocks[i].memory_units, BLOCK_SIZE); /*BLOCK_SIZE*/ }
    allocator::_default_delete_arr_(m_memory_blocks, m_N_allocated_memory_blocks);//* sizeof(memory_block)

  #ifdef ENV_MODE_DEBUG
    //Check that the allocate() and release() methods have been called the same number of times to avoid memory leaks.
    ASSERT(m_N_times_allocate_method_called == 0);
  #endif

    if(m_free_memory_units != NULL)
    {
      allocator::_default_delete_arr_<memory_unit*>(m_free_memory_units, NB_HEAPS);
      m_free_memory_units= NULL;
    }
    if(m_unit_sizes != NULL)
    {
      allocator::_default_delete_arr_<_size>(m_unit_sizes, NB_HEAPS);
      m_unit_sizes= NULL;
    }
    if(m_map_size_to_heap_index != NULL)
    {
      allocator::_default_delete_arr_<int>(m_map_size_to_heap_index, MAX_UNIT_SIZE+1);
      m_map_size_to_heap_index= NULL;
    }
  }

  bool pool_allocator::allow_allocate(void* pointer, _size size)
  {
    return size > 0 && size <= MAX_UNIT_SIZE;
  }
  //allocate memory of a given size (in bytes) and return a pointer to the allocated memory.
  void pool_allocator::on_allocate(void*& pointer, _size size)
  {
    ASSERT(size > 0);

  #ifdef ENV_MODE_DEBUG
    m_N_times_allocate_method_called++;
  #endif

    //we cannot allocate zero bytes
    if(size == 0 || size > MAX_UNIT_SIZE) { pointer= NULL; return; }

    //get the index of the heap that will take care of the allocation request
    int indexHeap = m_map_size_to_heap_index[size];
    ASSERT(indexHeap >= 0 && indexHeap < NB_HEAPS);

    if (m_free_memory_units[indexHeap] != NULL) //If there still are free memory units in the corresponding heap
    {
      //Return a pointer to the memory unit
      memory_unit* unit = m_free_memory_units[indexHeap];
      m_free_memory_units[indexHeap]= unit->next_unit;
      pointer= unit;
      return;
    }

    //If we need to allocate more memory to contains the blocks
    if(m_N_current_memory_blocks == m_N_allocated_memory_blocks)
    {
      //Allocate more memory to contain the blocks
      memory_block* currentMemoryBlocks = m_memory_blocks;
      m_N_allocated_memory_blocks += 64;
      m_memory_blocks= allocator::_default_new_arr_<memory_block>(m_N_allocated_memory_blocks);
      //(memory_block*)m_base_allocator.allocate(m_N_allocated_memory_blocks * sizeof(memory_block));
      //platf::memcpy(m_memory_blocks, currentMemoryBlocks, m_N_current_memory_blocks * sizeof(memory_block));
      for(int mi= 0; mi< m_N_current_memory_blocks+64; ++mi)
      {
        //m_memory_blocks[mi]= memory_block();
        if(mi< m_N_current_memory_blocks)
        {
          //m_memory_blocks[mi]= memory_block();
          m_memory_blocks[mi].memory_units= currentMemoryBlocks[mi].memory_units;
          m_memory_blocks[mi].units_size= currentMemoryBlocks[mi].units_size;
          //currentMemoryBlocks[mi];
        }
      }
      //platf::memset(m_memory_blocks + m_N_current_memory_blocks, 0, 64 * sizeof(memory_block));
      allocator::_default_delete_arr_<memory_block>(currentMemoryBlocks, m_N_current_memory_blocks);
      //m_base_allocator.release((byte*)currentMemoryBlocks, m_N_current_memory_blocks * sizeof(memory_block));
    }

    //allocate a new memory blocks for the corresponding heap and divide it in many memory units
    memory_block* newBlock= &m_memory_blocks[m_N_current_memory_blocks];

    _size unitSize = m_unit_sizes[indexHeap];
    _size nbUnits = BLOCK_SIZE/unitSize;
    newBlock->units_size= nbUnits;
    ASSERT(newBlock->units_size >0);

    newBlock->memory_units = (memory_unit*)allocator::_default_new_arr_<byte>(BLOCK_SIZE);//BLOCK_SIZE
    ASSERT(newBlock->memory_units != NULL);

    memory_unit* unit = &newBlock->memory_units[0];
    byte* memoryUnitsStartChar= (byte*)newBlock->memory_units;
    for(_size i= 0; i< newBlock->units_size - 1; i++)
    {
      void* unitPointer= (void*)(memoryUnitsStartChar + unitSize * i);
      void* nextUnitPointer= (void*)(memoryUnitsStartChar + unitSize * (i+1));
      memory_unit* unit = mSTAT_CAST(memory_unit*, unitPointer);
      memory_unit* nextUnit = mSTAT_CAST(memory_unit*, nextUnitPointer);

      unit->next_unit = nextUnit;//allocator::_default_new_<memory_unit>();//nextUnit;
      unit= nextUnit;
    }
    //void* lastUnitPointer = mSTAT_CAST(void*, memoryUnitsStartChar + unitSize*(nbUnits-1));
    //memory_unit* lastUnit = mSTAT_CAST(memory_unit*, lastUnitPointer);
    unit->next_unit = NULL;

    //add the new allocated block into the list of free memory units in the heap
    m_free_memory_units[indexHeap]= newBlock->memory_units[0].next_unit;//newBlock->memory_units->next_unit;
    m_N_current_memory_blocks++;

    //return the pointer to the first memory unit of the new allocated block
    pointer= &newBlock->memory_units[0];
  }

  bool pool_allocator::allow_release(void* pointer, _size size)
  {
    return size > 0 && size <= MAX_UNIT_SIZE;
  }
  //release previously allocated memory.
  void pool_allocator::on_release(void*& pointer, _size size)
  {
    //cannot release a 0-byte allocated memory
    ASSERT(size > 0);
    if(size == 0 || size > MAX_UNIT_SIZE) { return; }

    #ifdef ENV_MODE_DEBUG
      m_N_times_allocate_method_called--;
    #endif

    //Get the index of the heap that has handled the corresponding allocation request
    int indexHeap = m_map_size_to_heap_index[size];
    ASSERT(indexHeap >= 0 && indexHeap < NB_HEAPS);

    //Insert the released memory unit into the list of free memory units of the corresponding heap
    memory_unit* releasedUnit= (memory_unit*)pointer;
    //ASSERT(releasedUnit > m_memory_blocks[mi].);
    *releasedUnit= memory_unit();
    //memory_unit* releasedUnit= mDYN_CAST(memory_unit*, pointer);
    //ASSERT(releasedUnit != NULL);
    releasedUnit->next_unit= m_free_memory_units[indexHeap];
    m_free_memory_units[indexHeap]= releasedUnit;
    pointer= NULL;
  }

}