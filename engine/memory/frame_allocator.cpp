// Adapted from ReactPhysics3D (zlib licence, see engine/memory/LICENSE.txt), and changed.
#include "./allocators.h"

namespace memory {

frame_allocator::frame_allocator(_size initMB)
  : allocator()
  , m_total_size_bytes(INIT_SINGLE_FRAME_ALLOCATOR_NB_BYTES * initMB)
  , m_current_offset(0)
  , m_N_frames_too_much_allocated(0)
  , m_need_to_allocate_more(false)
{
  // Allocate a whole block of memory at the beginning
  m_memory_buffer_start =
    allocator::_default_new_arr_<byte>(m_total_size_bytes);
  ASSERT(m_memory_buffer_start != NULL);
}

frame_allocator::~frame_allocator()
{
  // Release the memory allocated at the beginning
  allocator::_default_delete_arr_<byte>(m_memory_buffer_start,
                                        m_total_size_bytes);
}

bool
frame_allocator::allow_allocate(void* pointer, _size size)
{
  return !(m_current_offset + size > m_total_size_bytes);
}

void
frame_allocator::on_allocate(void*& pointer, _size size)
{
  if (m_current_offset + size > m_total_size_bytes) {
    m_need_to_allocate_more =
      true; // we need to allocate more memory next time reset() is called
    pointer = NULL;
    ASSERT(false);
    return;
  }

  // Next available memory location
  byte* nextAvailableMemory = m_memory_buffer_start + m_current_offset;
  pointer = nextAvailableMemory;

  // Increment the offset
  m_current_offset += size;

  // Return the next available memory location
  return;
}

bool
frame_allocator::allow_release(void* pointer, _size size)
{
  if (pointer < m_memory_buffer_start ||
      pointer > m_memory_buffer_start + m_total_size_bytes) {
    return false; // not for the frame mem block
  }
  return true;
}

void
frame_allocator::on_release(void*& pointer, _size size)
{
  pointer = NULL;
}

void
frame_allocator::reset()
{
  // If too much memory is allocated
  if (m_current_offset < m_total_size_bytes / 2) {
    m_N_frames_too_much_allocated++;

    if (m_N_frames_too_much_allocated > NB_FRAMES_UNTIL_SHRINK) {
      // Release the memory allocated at the beginning
      allocator::_default_delete_arr_<byte>(m_memory_buffer_start,
                                            m_total_size_bytes);

      // Divide the total memory to allocate by two
      m_total_size_bytes /= 2;
      if (m_total_size_bytes == 0)
        m_total_size_bytes = 1;

      // Allocate a whole block of memory at the beginning
      m_memory_buffer_start =
        allocator::_default_new_arr_<byte>(m_total_size_bytes);
      ASSERT(m_memory_buffer_start != NULL);

      m_N_frames_too_much_allocated = 0;
    }
  } else {
    m_N_frames_too_much_allocated = 0;
  }

  // If we need to allocate more memory
  if (m_need_to_allocate_more) {
    // Release the memory allocated at the beginning
    allocator::_default_delete_arr_<byte>(m_memory_buffer_start,
                                          m_total_size_bytes);

    // Multiply the total memory to allocate by two
    m_total_size_bytes *= 2;

    // Allocate a whole block of memory at the beginning
    m_memory_buffer_start =
      allocator::_default_new_arr_<byte>(m_total_size_bytes);
    ASSERT(m_memory_buffer_start != NULL);

    m_need_to_allocate_more = false;
    m_N_frames_too_much_allocated = 0;
  }

  m_current_offset = 0; // Reset the current offset at the beginning of the
                        // block
}

}