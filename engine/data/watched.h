#ifndef ENGINE_DATA_WATCHED_H_
#define ENGINE_DATA_WATCHED_H_

namespace data {

// A value its owner wants to know about: set to another value, it calls the
// owner's value_changed().
template<typename T, typename O>
class watched
{
public:
  inline watched(const T& initval, O* owner)
    : m_val(initval)
    , m_owner(owner)
  {}

  inline T& set(const T& newval)
  {
    if (newval != m_val) {
      m_val = newval;
      m_owner->value_changed();
    }
    return m_val;
  }

  inline T& operator=(const T& newval) { return set(newval); }
  inline const T& operator*() const { return m_val; }
  inline const T* operator->() const { return &m_val; }
  // to change it in place, without the owner knowing
  inline T* operator()() { return &m_val; }

private:
  // (a copy belongs to another owner: it is made with that owner)
  watched(const watched&);
  watched& operator=(const watched&);

  T m_val;
  O* const m_owner;
};

} // namespace data
#endif
