#ifndef ENGINE_STRUCTS_LIST_H_
#define ENGINE_STRUCTS_LIST_H_

#include "../ext.h"
#include "../macros.h"
#include "../math.h"
#include "../memory/allocators.h"

#define cLIST_INIT_CAP 32

namespace structs {

memory::allocator*
default_list_alloc();

template<typename T>
class list
{
public:
  // itterator
  class itt
  {
  public:
    friend class list; // frienship

    itt()
      : m_buffer(NULL)
      , m_index(cNPOS)
      , m_size(0)
    {
    }
    itt(T* buff, _size i, _size siz)
      : m_buffer(buff)
      , m_index(i)
      , m_size(siz)
    {
    }
    itt(const itt& oth)
      : m_buffer(oth.m_buffer)
      , m_index(oth.m_index)
      , m_size(oth.m_size)
    {
    }

    inline T& operator*() const
    {
      ASSERT(m_index < m_size);
      return m_buffer[m_index];
    }

    inline T* operator->() const
    {
      ASSERT(m_index < m_size);
      return &(m_buffer[m_index]);
    }

    // post increment
    inline itt& operator++()
    {
      ASSERT(m_index < m_size);
      m_index++;
      return *this;
    }

    // pre increment
    inline itt operator++(int number)
    {
      ASSERT(m_index < m_size);
      ++m_index;
      return *this;
    }

    // post decrement
    inline itt& operator--()
    {
      ASSERT(m_index > 0);
      m_index--;
      return *this;
    }

    // pre decrement
    inline itt operator--(int number)
    {
      ASSERT(m_index > 0);
      --m_index;
      return *this;
    }
    inline itt operator+(int number)
    {
      ASSERT(m_index > 0);
      itt tmp = *this;
      tmp.m_index += number;
      return tmp;
    }

    inline bool operator==(const itt& oth) const
    {
      ASSERT(m_index <= m_size);

      // if both iterators points to the end of the list
      if (m_index == m_size && oth.m_index == oth.m_size)
        return true;

      return &(m_buffer[m_index]) == &(oth.m_buffer[oth.m_index]);
    }

    inline const _size index() const { return m_index; }

    inline bool operator!=(const itt& oth) const { return !(*this == oth); }

  private:
    _size m_index;
    T* m_buffer;
    _size m_size;
  };

  inline list(memory::allocator* memalloc = default_list_alloc())
    : m_data(NULL)
    , m_size(0)
    , m_capacity(0)
    , m_allocator(memalloc)
    , last_data_size(0)
  {
    ASSERT(m_allocator != NULL);
    clear();
  }
  inline list(const _size init_size,
              memory::allocator* memalloc = default_list_alloc())
    : m_data(NULL)
    , m_size(0)
    , m_capacity(0)
    , m_allocator(memalloc)
    , last_data_size(0)
  {
    ASSERT(m_allocator != NULL);
    clear();
    reserve(init_size);
  }
  template<_size N>
  inline list(const T (&arr)[N],
              memory::allocator* memalloc = default_list_alloc())
    : m_data(NULL)
    , m_size(0)
    , m_capacity(0)
    , m_allocator(memalloc)
  {
    ASSERT(m_allocator != NULL);
    clear();
    reserve(N);
    for (_size ei = 0; ei < N; ei++)
      push_back(arr[ei]);
  }
  inline list(const T* arr,
              const _size size,
              memory::allocator* memalloc = default_list_alloc())
    : m_data(NULL)
    , m_size(0)
    , m_capacity(0)
    , m_allocator(memalloc)
    , last_data_size(0)
  {
    ASSERT(m_allocator != NULL);
    clear();
    reserve(size);
    for (_size ei = 0; ei < size; ei++)
      push_back(arr[ei]);
  }
  inline list(const list<T>& orig)
    : m_data(NULL)
    , m_size(0)
    , m_capacity(0)
    , m_allocator(orig.m_allocator)
    , last_data_size(0)
  {
    (*this) = orig;
  }

  inline list<T>& operator=(const list<T>& orig)
  {
    clear();
    reserve(orig.size());
    m_allocator = orig.m_allocator;
    ASSERT(m_allocator != NULL);
    for (_size ei = 0; ei < orig.size(); ei++)
      push_back(orig.data()[ei]);

    return (*this);
  }

  inline virtual ~list() { clear(); }


  inline bool is_empty() const { return (m_size == 0); }
  inline _size size() const { return m_size; }
  inline _size capacity() const { return m_capacity; }
  inline T& operator[](const _size i) const
  {
    ASSERT(i < m_size);
    return m_data[i];
  }
  inline T* data() const { return m_data; }

  inline void reserve(const _size cpto)
  {
    T def = T();
    reserve(cpto, def);
  }

  inline void reserve(const _size cpto, const T& init_val)
  {
    if (cpto <= m_capacity)
      return;
    m_capacity = cpto;
    // if(m_capacity< cpto) m_capacity= cpto;
    // if(m_capacity == 0) return;
    expand(cpto, init_val);
  }
  inline void resize(const _size to)
  {
    T def = T();
    resize(to, def);
  }
  inline void resize(const _size to, const T& init_val)
  {
    if (m_capacity < to)
      m_capacity = to;
    if (m_capacity == 0)
      return;
    expand(to, init_val);
    m_size = to;
  }

  inline void reverse()
  {
    ASSERT(m_allocator != NULL);
    T* r_arr = m_allocator->new_arr_<T>(m_capacity); // new T[m_capacity];

    if (m_data != NULL) {
      for (_size i = 0; i < m_size; i++)
        r_arr[i] = m_data[(m_size - 1) - i];
      for (_size ii = m_size; ii < m_capacity; ii++)
        r_arr[ii] = m_data[ii];

      m_allocator->delete_arr_(m_data, last_data_size); // delete[] m_data;
    }
    m_data = r_arr;
    last_data_size = m_capacity;
  }

  inline T* push_back(const T& item)
  {
    if (m_size >= m_capacity)
      reserve((m_capacity == 0) ? cLIST_INIT_CAP : m_size * 2);
    m_data[m_size] = item;
    m_size++;
    return &m_data[m_size - 1];
  }

  inline T& peek_back() { return m_data[m_size - 1]; }
  inline T& peek_front() { return m_data[0]; }

  // inline void empty() { m_size= 0; }
  inline void clear()
  {
    if (m_data != NULL) {
      ASSERT(m_allocator != NULL);
      m_allocator->delete_arr_(m_data, last_data_size);
    }

    last_data_size = 0;
    m_capacity = 0;
    m_size = 0;
    m_data = NULL;
  }

  inline void clear_size()
  {
    last_data_size = 0;
    m_size = 0;
  }

  // itterator operations interface
  inline itt begin() const { return itt(m_data, 0, m_size); }
  inline itt end() const { return itt(m_data, m_size, m_size); }

  inline itt find(const T& element) const
  {
    for (_size ei = 0; ei < m_size; ei++) {
      if (element == m_data[ei])
        return itt(m_data, ei, m_size);
    }

    return end();
  }

  inline void pop_back()
  {
    if (m_size == 0) {
      return;
    }

    m_size--;
    T res = m_data[m_size];
    m_data[m_size] = T();
  }

  inline itt remove(const itt& itt)
  {
    if (itt == end())
      return end();
    ASSERT(itt.m_buffer == m_data);
    return removeAt(itt.m_index);
  }

  inline itt removeAt(_size index)
  {
    ASSERT(index < m_size);

    // call the destructor
    m_data[index] = T(); // TDDO: not sure about this, maybe change

    for (_size i = index; i < m_size - 1; i++)
      m_data[i] = m_data[i + 1];
    m_data[m_size - 1] = T(); // TDDO: not sure about this, maybe change

    // update size
    m_size--;

    // return an iterator pointing to the element after the removed one
    return itt(m_data, index, m_size);
  }

  inline itt splice(_size index, _size count)
  {
    if (m_size == 0) {
      return end();
    }
    ASSERT(index < m_size);

    // call the destructor
    //_size on_right_= math::fmin(index + count, m_size);
    //_size cnt_= on_right_- index;
    // for(int ri= index; ri< on_right_; ri++) { m_data[ri]= T(); }

    // if(on_right_ < m_size)
    //{
    //_size k_ = 0;
    _size r_ = index + count;
    _size done_ = 0;
    for (_size k_ = 0; k_ < count; k_++) {
      if (r_ + k_ >= m_size) {
        break;
      }
      m_data[index + k_] = T();
      m_data[index + k_] = m_data[r_ + k_];
      done_++;
    }
    // platf::memcpy(&m_data[index], &m_data[on_right_], m_size - on_right_);
    // for(int ri= on_right_; ri< m_size; ri++) { m_data[ri]= T(); }
    //}
    // update size

    for (int ri = m_size - done_; ri < m_size; ri++) {
      m_data[ri] = T();
    }
    m_size -= done_;

    // return an iterator pointing to the element after the removed one
    return itt(m_data, index, m_size);
  }

  inline bool has_equal_elements_with(const structs::list<T>& oth) const
  {
    if (oth.size() != size()) {
      return false;
    }
    for (int i = 0; i < size(); ++i) {
      if ((*this)[i] != oth[i]) {
        return false;
      }
    }
    return true;
  }

private:
  inline void expand(const _size to, const T& init_val)
  {
    ASSERT(m_allocator != NULL);
    T* resize_arr = m_allocator->new_arr_<T>(m_capacity);

    //_size maxS= to> m_size? to: m_size;
    _size minS = to > m_size ? m_size : to;
    if (m_data != NULL) {
      for (_size i = 0; i < minS; i++) {
        resize_arr[i] = m_data[i];
      }

      m_allocator->delete_arr_(m_data, last_data_size);
    }
    for (_size ii = minS; ii < to; ii++) {
      resize_arr[ii] = init_val;
    }
    m_data = resize_arr;
    m_size = minS;

    last_data_size = m_capacity;
  }

  _size m_size;
  _size m_capacity;
  T* m_data;

  memory::allocator* m_allocator;
  _size last_data_size;
};

} // namespace structs
#endif
