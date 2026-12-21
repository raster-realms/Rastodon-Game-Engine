#ifndef ENGINE_STRUCTS_MAP_H_
#define ENGINE_STRUCTS_MAP_H_

#include "../math.h"
#include "./list.h"
#include "./string.h"

#include "../algo/hashing.h"
#include "../ext.h"
#include "./tuples.h"

namespace structs {

memory::allocator*
default_hashmap_alloc();

typedef structs::pair<int64, int64> keyval_pair; // index, next

template<typename S, typename T>
class hashmap
{
public:
  typedef _size (*_hashfunc)(const S& key);

  inline hashmap(const _size nbuckets = 128,
                 memory::allocator* memalloc = default_hashmap_alloc())
    : m_hashfunc(algo::hashing::naive_hash)
    , m_memalloc(memalloc)
  {
    ASSERT(m_memalloc != NULL);
    common_init(nbuckets);
  };

  inline hashmap(const _size nbuckets,
                 _hashfunc hashfunc,
                 memory::allocator* memalloc = default_hashmap_alloc())
    : m_hashfunc(hashfunc)
    , m_memalloc(memalloc)
  {
    ASSERT(m_memalloc != NULL);
    common_init(nbuckets);
  }

  inline hashmap(const hashmap<S, T>& orig)
    : m_hashfunc(orig.m_hashfunc)
    , m_memalloc(orig.m_memalloc)
  {
    (*this) = orig;
  };

  inline virtual ~hashmap() { clear_internal(); }

  inline const _size nbuckets() const { return m_buckets.size(); }
  inline const _size size() const { return m_keys.size(); }

  inline hashmap<S, T>& operator=(const hashmap<S, T>& orig)
  {
    ASSERT(orig.nbuckets() > 0);
    clear_internal();
    m_hashfunc = orig.m_hashfunc;
    m_memalloc = orig.m_memalloc;
    ASSERT(m_memalloc != NULL);
    common_init(orig.nbuckets());

    // copy pairs
    for (_size bi = 0; bi < orig.size(); bi++) {
      set(orig.m_keys[bi], orig.m_values[bi]);
    }
    return (*this);
  };

  // inline _size size() const { return m_size; }

  /*inline bool remove(const S& key)
  {
    return remove(key.cstr());
  }*/

  inline void clear()
  {
    _size oldbuc_ = nbuckets();
    clear_internal();
    common_init(oldbuc_);
  }

  inline bool remove(const S& key)
  {
    int nbuck_ = nbuckets();
    ASSERT(size() == 0 || nbuck_ > 0);
    if (nbuck_ == 0) {
      return false;
    }
    _size bucketi = m_hashfunc(key) % nbuck_;

    int64* tmpPrev__ = &(m_buckets[bucketi]);
    int64* tmp__ = &(m_buckets[bucketi]);

    while ((*tmp__) != -1) {
      keyval_pair& tmppair_ = m_keyvals[*tmp__];
      if (key == m_keys[*tmp__]) {
        // stich the bucket chain
        keyval_pair& tmpPrevPair_ = m_keyvals[*tmpPrev__];
        if (tmpPrev__ != tmp__) {
          tmpPrevPair_.second = tmppair_.second;
        } else {
          m_buckets[bucketi] = tmppair_.second;
        }

        deallocate_keyval(&tmppair_);
        // tmp__= -1;
        return true;
      }
      tmpPrev__ = tmp__;
      tmp__ = &tmppair_.second;
    }
    return false;
  }

  // the entry under another key, at its index still; false: no such entry, or
  // the other key is taken
  inline bool rename(const S& from, const S& to)
  {
    const _size at = find_index(from);
    if (at == cNPOS || find_index(to) != cNPOS) {
      return false;
    }
    int64* link = &(m_buckets[m_hashfunc(from) % nbuckets()]);
    while (*link != (int64)at) {
      link = &(m_keyvals[*link].second);
    }
    *link = m_keyvals[at].second;
    m_keys[at] = to;
    int64& head = m_buckets[m_hashfunc(to) % nbuckets()];
    m_keyvals[at].second = head;
    head = (int64)at;
    return true;
  }

  T& set(const S& key, const T& val)
  {
    ASSERT(nbuckets() > 0);
    _size bucketi = m_hashfunc(key) % nbuckets();

    int64 pnt_ = m_buckets[bucketi];
    if (pnt_ != -1) {
      while (pnt_ != -1) {
        keyval_pair& pntpair_ = m_keyvals[pnt_];
        if (key == m_keys[pnt_]) {
          m_values[pnt_] = val;
          break;
        }

        if (pntpair_.second == -1) {
          keyval_pair* new__ = allocate_keyval(key, val);
          keyval_pair& pntpairNew_ = m_keyvals[pnt_];
          pntpairNew_.second = new__->first;
          pnt_ = pntpairNew_.second;
          break;
        }
        pnt_ = pntpair_.second;
      }
    } else {
      keyval_pair* new__ = allocate_keyval(key, val);
      m_buckets[bucketi] = new__->first;
      pnt_ = m_buckets[bucketi];
    }
    return m_values[pnt_];
  }

  inline structs::pair<S&, T&> keyval(_size i) const
  {
    ASSERT(i < size());
    return structs::pair<S&, T&>(m_keys[i], m_values[i]);
  }

  inline T* get(const S& key) const
  {
    int nbuck_ = nbuckets();
    // if(nbuck_ == 0) { return NULL; }
    _size bucketi = m_hashfunc(key) % nbuckets();

    _size pnt_ = m_buckets[bucketi];
    while (pnt_ != -1) {
      keyval_pair& pntpair = m_keyvals[pnt_];
      if (key == m_keys[pnt_]) {
        return &m_values[pnt_];
      }
      pnt_ = pntpair.second;
    }
    return NULL;
  }

  inline _size find_index(const S& key) const
  {
    int nbuck_ = nbuckets();
    // if(nbuck_ == 0) { return NULL; }
    _size bucketi = m_hashfunc(key) % nbuckets();

    _size pnt_ = m_buckets[bucketi];
    while (pnt_ != -1) {
      keyval_pair& pntpair = m_keyvals[pnt_];
      if (key == m_keys[pnt_]) {
        return pnt_;
      }
      pnt_ = pntpair.second;
    }
    return cNPOS;
  }

  /*T& set(const S& key, const T& val) {
    return set(key, val);
  }*/

  T* operator[](const S& key) const { return get(key); }

  // get flattened lists
  const inline structs::list<T>& values() const { return m_values; }
  const inline structs::list<S>& keys() const { return m_keys; }

private:
  inline void clear_internal()
  {
    m_buckets.clear();
    m_keyvals.clear();
    m_keys.clear();
    m_values.clear();
  }

  inline void common_init(const _size nbuckets)
  {
    ASSERT(m_memalloc != NULL);
    m_buckets = structs::list<int64>(m_memalloc);
    m_keyvals = structs::list<keyval_pair>(m_memalloc);
    m_values = structs::list<T>(m_memalloc);
    m_keys = structs::list<S>(m_memalloc);

    for (int bi = 0; bi < nbuckets; bi++) {
      m_buckets.push_back(-1);
    }
  }

  inline keyval_pair* allocate_keyval(const S& key, const T& val)
  {
    keyval_pair* new__ = m_keyvals.push_back(keyval_pair(m_keyvals.size(), -1));

    m_keys.push_back(key);
    m_values.push_back(val);
    return new__;
  }

  inline bool deallocate_keyval(keyval_pair* target)
  {
    ASSERT(target->first != -1);

    int ind__ = target->first;
    int next__ = target->second;

    m_keys.removeAt(ind__);
    m_values.removeAt(ind__);
    m_keyvals.removeAt(ind__);

    // the caller has already linked the chain past the removed entry, so no
    // link points at it: only the indices after it move down one. (Cutting
    // links equal to ind__ here, after the shift, cut the links to the entry
    // that took its place, and those keys could no longer be found.)
    for (int ti = 0; ti < m_keyvals.size(); ti++) {
      if (m_keyvals[ti].first > ind__) {
        m_keyvals[ti].first--;
      }
      if (m_keyvals[ti].second > ind__) {
        m_keyvals[ti].second--;
      }
    }
    for (int bi = 0; bi < m_buckets.size(); bi++) {
      if (m_buckets[bi] > ind__)
        m_buckets[bi]--;
    }

    return true;
  }

  structs::list<int64> m_buckets;
  structs::list<keyval_pair> m_keyvals; // index, next
  structs::list<T> m_values;
  structs::list<S> m_keys;
  //_hashfunc m_hashfunc;

  _hashfunc m_hashfunc;
  memory::allocator* m_memalloc;
};

}
#endif
