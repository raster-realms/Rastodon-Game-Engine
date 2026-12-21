// Adapted from ReactPhysics3D (zlib licence, see engine/memory/LICENSE.txt), and changed.
#ifndef ENGINE_MEMORY_ALLOCATORS_H_
#define ENGINE_MEMORY_ALLOCATORS_H_

#include "../dll.h"
#include <new>

#include "../ext.h"
#include "../macros.h"

namespace memory {

class pool_allocator;

class allocator
{
public:
  inline allocator() {}
  inline virtual ~allocator() {}

  static allocator* default_allocator();
  static ENGINE_DATA pool_allocator default_pool_allocator;

  template<typename T>
  inline T* new_()
  {
    void* alloc_ptr = NULL;
    bool allow_alloc_ = allow_allocate(alloc_ptr, 1 * sizeof(T));
    ASSERT(allow_alloc_);

    if (!allow_alloc_) {
      return new T();
    }
    on_allocate(alloc_ptr, sizeof(T));
    if (alloc_ptr == NULL) {
      return new T();
    }
    T* addr_ = new (alloc_ptr) T();
    return addr_;
  }

  template<typename T>
  inline void delete_(T* pointer)
  {
    ASSERT(pointer != NULL);
    if (pointer == NULL) {
      return;
    }

    bool allow_release_ = allow_release(pointer, 1 * sizeof(T));
    if (!allow_release_) {
      mSAFE_DELETE(pointer);
      return;
    }

    void* hh = pointer;
    on_release(hh, sizeof(T));
    if (hh == NULL) {
      return;
    }
    mSAFE_DELETE(pointer);
    // mSAFE_DELETE(pointer);
  }

  // the following methods can always be exchanged with others using malloc/free
  template<typename T>
  inline T* new_arr_(_size size)
  {
    void* alloc_ptr = NULL;
    bool allow_alloc_ = allow_allocate(alloc_ptr, size * sizeof(T));
    // ASSERT(allow_alloc_);
    if (!allow_alloc_) {
      return new T[size];
    }
    on_allocate(alloc_ptr, size * sizeof(T));
    if (alloc_ptr == NULL) {
      return new T[size];
    }

    return new (alloc_ptr) T[size];
    /*
    return std::malloc(size);
    for(_size i= 0; i< arrsize; i++) { new(&pointer[i]) T(); }
    */
  }

  template<typename T>
  inline void delete_arr_(T*& pointer, _size size)
  {
    ASSERT(pointer != NULL);
    if (pointer == NULL) {
      return;
    }

    bool allow_release_ = allow_release(pointer, size * sizeof(T));
    if (!allow_release_) {
      mSAFE_DELETE_ARR(pointer);
      return;
    }

    void* hh = pointer;

    on_release(hh, size * sizeof(T));
    if (hh == NULL) {
      return;
    }
    mSAFE_DELETE_ARR(pointer);
    pointer = NULL;
    /*
    std::free(pointer);
    for(_size i= 0; i< arrsize; i++) { (&pointer[i])->~T(); }
    */
  }

protected:
  virtual bool allow_allocate(void* pointer, _size size);
  virtual void on_allocate(void*& pointer, _size size);

  virtual bool allow_release(void* pointer, _size size);
  virtual void on_release(void*& pointer, _size size);

  template<typename T>
  static inline T* _default_new_()
  {
    return new T();
  }
  template<typename T>
  static inline void _default_delete_(T* pointer)
  {
    mSAFE_DELETE(pointer);
  }

  template<typename T>
  static inline T* _default_new_arr_(_size size)
  {
    return new T[size];
  }
  template<typename T>
  static inline void _default_delete_arr_(T* pointer, _size size)
  {
    mSAFE_DELETE_ARR(pointer);
  }
};

// heap allocator
class heap_allocator : public allocator
{
private:
  struct memory_unit_header
  {
  public:
    _size chunksize;   // size in bytes of the allocated memory unit
    bool is_allocated; // true if the memory unit is currently allocated

    memory_unit_header* previous_unit; // pointer to the previous memory unit
    memory_unit_header* next_unit;     // pointer to the next memory unit

    bool is_next_contiguous_memory; // true if the next memory unit has been
                                    // allocated with the same call to malloc()

    memory_unit_header(_size chnksize,
                       memory_unit_header* previousUnit,
                       memory_unit_header* nextUnit,
                       bool isNextContiguousMemory);
  };

  static ENGINE_DATA _size INIT_ALLOCATED_SIZE;

  // std::mutex mMutex;//Mutex

  // memory_allocator& mBaseAllocator;//base memory allocator
  _size m_allocated_memory; // allocated memory (in bytes)

  memory_unit_header*
    m_memory_units; // pointer to the first memory unit of the linked-list
  memory_unit_header*
    m_cached_free_unit; // pointer to a cached free memory unit

#ifdef ENV_MODE_DEBUG
  int m_N_times_allocate_method_called;
#endif

  // split a memory unit in two units. One of size "size" and the second with
  // left over space. The second unit is put into the free memory units
  void split_memory_unit(memory_unit_header* unit, _size size);

  // merge two contiguous memory units that are not allocated.
  void merge_units(memory_unit_header* unit1, memory_unit_header* unit2);

  // reserve more memory for the allocator
  void reserve(_size sizeToAllocate);

public:
  heap_allocator(_size initallocatedmemory = 0);
  virtual ~heap_allocator();

  heap_allocator& operator=(heap_allocator& allocator) = delete;

  virtual bool allow_allocate(void* pointer, _size size);
  virtual void on_allocate(void*& pointer, _size size);

  virtual bool allow_release(void* pointer, _size size);
  virtual void on_release(void*& pointer, _size size);
  // virtual byte* allocate(_size size);
  // virtual void release(byte* pointer);//, _size size);
};

// pool allocator
class pool_allocator : public allocator
{
private:
  // small memory piece.
  class memory_unit
  {
  public:
    inline memory_unit()
      : next_unit(NULL)
    {
    }
    // inline ~memory_unit() { if(next_unit != NULL) { delete next_unit; } }
    memory_unit* next_unit;
  };

  // a memory block is a large piece of memory that is allocated once and that
  // will contain multiple memory unity.
  class memory_block
  {
  public:
    inline memory_block()
      : units_size(0)
      , memory_units(NULL)
    {
    }
    // inline ~memory_block() {
    // allocator::_default_delete_arr_<memory_unit>(memory_units); units_size=
    // 0; }
    _size units_size;
    memory_unit* memory_units; // Pointer to the first element of a linked-list
                               // of memory unity.
  };

  /*
    Maximum memory unit size. An allocation request of a size smaller or equal
    to this size will be handled using the small block allocator. However, for
    an allocation request larger than the maximum block size, the standard
    malloc() will be used.
  */

  const _size MAX_UNIT_SIZE;

  // Number of heaps
  const _size NB_HEAPS; // = MAX_UNIT_SIZE/8;//128;

  // size a memory chunk
  const _size BLOCK_SIZE; // = 16 * MAX_UNIT_SIZE;

  // size of the memory units that each heap is responsible to allocate
  // static _size m_unit_sizes[NB_HEAPS];

  // lookup table that map the size to allocate to the index of the
  // corresponding heap we will use for the allocation. static int
  // m_map_size_to_heap_index[MAX_UNIT_SIZE + 1];

  // true if the mMapSizeToHeapIndex array has already been initialized
  // static bool is_map_size_to_head_index_initialized;

  // memory_allocator& m_base_allocator;//base memory allocator
  memory_unit** m_free_memory_units; // pointers to the first free memory unit
                                     // for each heap
  _size* m_unit_sizes;
  int* m_map_size_to_heap_index;

  memory_block* m_memory_blocks;     // all the allocated memory blocks
  _size m_N_allocated_memory_blocks; // number of allocated memory blocks
  _size m_N_current_memory_blocks;   // current number of used memory blocks

#ifdef ENV_MODE_DEBUG
  /*
    This variable is incremented by one when the allocate() method has been
    called and decreased by one when the release() method has been called. This
    variable is used in debug mode to check that the allocate() and release()
    methods are called the same number of times.
  */
  int m_N_times_allocate_method_called;
#endif

public:
  pool_allocator(const _size max_unit_size = 1024);
  virtual ~pool_allocator();
  pool_allocator& operator=(pool_allocator& allocator) = delete;

  virtual bool allow_allocate(void* pointer, _size size);
  virtual void on_allocate(void*& pointer, _size size);

  virtual bool allow_release(void* pointer, _size size);
  virtual void on_release(void*& pointer, _size size);
};

// single frame allocator
class frame_allocator : public allocator
{
private:
  static const int NB_FRAMES_UNTIL_SHRINK = 120;
  _size INIT_SINGLE_FRAME_ALLOCATOR_NB_BYTES = 1048576; // 1Mb

  _size m_current_offset; // pointer to the next available memory location in
                          // the buffer

  // memory_allocator& m_base_allocator;//reference to the base memory allocator

  _size m_total_size_bytes; // total size (in bytes) of memory of the allocator
  byte* m_memory_buffer_start; // pointer to the beginning of the allocated
                               // memory block

  _size m_N_frames_too_much_allocated; // current number of frames since we
                                       // detected too much memory is allocated

  bool m_need_to_allocate_more; // true if we need to allocate more memory in
                                // the next reset() call

public:
  frame_allocator(_size initMB = 1);
  virtual ~frame_allocator();
  frame_allocator& operator=(frame_allocator& allocator) = delete;

  // virtual byte* allocate(_size size);
  // virtual void release(byte* pointer, _size size);

  virtual bool allow_allocate(void* pointer, _size size);
  virtual void on_allocate(void*& pointer, _size size);

  virtual bool allow_release(void* pointer, _size size);
  virtual void on_release(void*& pointer, _size size);

  virtual void reset();
};

} // namespace memory
#endif