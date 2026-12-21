#ifndef ENGINE_STRUCTS_BINHEAP_H_
#define ENGINE_STRUCTS_BINHEAP_H_

#include "../ext.h"
// #include "../math.h"

#include "./list.h"
#include "./string.h"

namespace structs {

template<class T>
class binheap
{
public:
  // typedef int (*_comparator_func)(const T& A, const T& B);

  enum ordering_type
  {
    TYPE_MIN,
    TYPE_MAX
  };

  inline binheap(ordering_type type,
                 memory::allocator* memalloc = default_list_alloc())
    : m_orderingType(type)
    , m_memalloc(memalloc)
    , m_heap(memalloc)
  //, m_cached_sorted_arr(memalloc)
  //, m_cache_valid(false)
  {
    ASSERT(m_memalloc != NULL);
    clear();
    // m_heap.reserve(300);
  }

  inline binheap(const binheap& oth)
    : m_orderingType(oth.m_orderingType)
    , m_memalloc(oth.m_memalloc)
    , m_heap(oth.m_memalloc)
  //, m_cached_sorted_arr(oth.m_memalloc)
  //, m_cache_valid(false)
  {
    ASSERT(m_memalloc != NULL);
    clear();
    m_heap = oth.m_heap;
  }

  virtual ~binheap() {}

  inline void clear()
  {
    m_heap.clear();
    // m_heap.reserve(300);
  }

  inline const structs::list<T>& flat_heap() const { return m_heap; }
  /*inline const structs::list<T> sorted_arr()
  {
    update_cache();
    return m_cached_sorted_arr;
  }

  inline void update_cache()
  {
    structs::binheap<T> temp_ = *this;
    structs::list<T>& res_= m_cached_sorted_arr;
    if(!m_cache_valid)
    {
      res_.reserve(m_heap.size());
      _size k=0;
      while(temp_.m_heap.size()>0)
      {
        res_.push_back(temp_.peek_front());
        temp_.pop_front();
        k++;
      }
      res_.reverse();
      m_cache_valid= true;
    }
  }*/

  inline const _size size() const { return m_heap.size(); }

  inline T* find(const T& targ, _size* index = NULL)
  {
    // find the target element
    _size fi = cNPOS;
    for (_size ei = 0; ei < size(); ei++) {
      if (m_heap[ei] == targ) {
        fi = ei;
        break;
      }
    }

    if (index != NULL) {
      *index = fi;
    }
    if (fi == cNPOS) {
      return NULL;
    }

    return &m_heap[fi];
  }

  inline void insert(const T& ctx)
  {
    ASSERT(find(ctx) == NULL);
    _size posit = m_heap.size();
    m_heap.push_back(ctx); // extend heap arr

    bubble_up(posit);

    // m_heap[posit].priority = prior;
    // m_heap[posit].context = ctx;

    // m_cache_valid = false;
  }

  inline T& peek_back() { return m_heap.peek_back(); }
  inline T& peek_front() { return m_heap.peek_front(); }

  inline void pop_front()
  {
    if (m_heap.size() == 0) {
      return;
    }

    swapel(0, m_heap.size() - 1);
    pop_back();
    sink_down(0);
    // m_cache_valid = false;
  }

  inline void pop_back()
  {
    if (m_heap.size() == 0) {
      return;
    }
    m_heap.pop_back();

    // m_cache_valid = false;
  }

  inline void reinsert(const T& targ)
  {
    remove(targ);
    insert(targ);

    // m_cache_valid = false;
  }

  inline void remove(const T& targ)
  {
    _size fi = cNPOS;
    if (find(targ, &fi) != NULL) {
      swapel(fi, m_heap.size() - 1);
    } else {
      return;
    }
    pop_back();
    sink_down(fi);

    // m_cache_valid = false;
  }

protected:
  structs::list<T> m_heap;

  // structs::list<T> m_cached_sorted_arr; // cache
  // bool m_cache_valid;

  memory::allocator* m_memalloc;

  ordering_type m_orderingType;

  inline void swapel(_size ia, _size ib)
  {
    T temp = m_heap[ia];
    m_heap[ia] = m_heap[ib];
    m_heap[ib] = temp;
  }

  inline _size parent_index(_size i) { return (i - 1) / 2; }

  inline void bubble_up(_size i, _size* fi = NULL)
  {
    if (m_heap.size() == 0) {
      return;
    }

    _size posit = i;
    while (posit > 0 &&
           comparator_(m_heap[posit], m_heap[parent_index(posit)])) {
      _size pind_ = parent_index(posit);
      swapel(posit, pind_);
      posit = pind_;
    }

    // return back final position
    if (fi != NULL) {
      *fi = posit;
    }
  }

  inline void sink_down(_size i, _size* fi = NULL)
  {
    if (m_heap.size() == 0) {
      return;
    }

    _size posit = i;
    while (true) {
      _size chi1i = 2 * posit + 1;
      _size chi2i = 2 * posit + 2;
      _size smchi = cNPOS;

      if (chi1i >= m_heap.size())
        break;

      if (chi2i >= m_heap.size()) {
        smchi = chi1i;
      } else {
        smchi =
          (comparator_(m_heap[chi1i], m_heap[chi2i], true)) ? chi1i : chi2i;
      }

      if (comparator_(m_heap[posit], m_heap[smchi], true))
        break;

      swapel(posit, smchi);
      posit = smchi;
    }

    // return back final position
    if (fi != NULL) {
      *fi = posit;
    }
  }

  inline bool comparator_(const T& a, const T& b, bool witheq = false)
  {
    if (m_orderingType == TYPE_MIN)
      return (witheq ? (a <= b) : (a < b));
    if (m_orderingType == TYPE_MAX)
      return (witheq ? (a >= b) : (a > b));
    return false;
  }
};

}

#endif