#ifndef ENGINE_MEMORY_POINTERS_H_
#define ENGINE_MEMORY_POINTERS_H_

#include "../dll.h"
#include "../ext.h"

#ifdef ENV_HAS_DEBUG
// how many shared objects are alive (an sp's copies are one)
extern ENGINE_DATA _size m_count_SP;
#endif

template<typename T>
class sp
{
private:
  class rc
  {
  public:
    // friend class sp;
    int count;

    inline void add_ref() { count++; }
    inline int release() { return --count; }
  };

  T* pData;      // pointer
  rc* reference; // reference count

public:
  inline sp()
    : pData(NULL)
    , reference(NULL)
  {
#ifdef ENV_HAS_DEBUG
    m_count_SP++;
#endif
    reference = new rc();
    reference->add_ref();
  }

  inline sp(T* pValue)
    : pData(pValue)
    , reference(NULL)
  {
#ifdef ENV_HAS_DEBUG
    m_count_SP++;
#endif
    reference = new rc();
    reference->add_ref();
  }

  inline sp(const sp<T>& other)
    : pData(other.pData)
    , reference(other.reference)
  {
    reference->add_ref();
  }

  inline ~sp()
  {
    ASSERT(reference != NULL);
    if (reference->release() <= 0) {
#ifdef ENV_HAS_DEBUG
      m_count_SP--;
#endif
      mSAFE_DELETE(reference);
      mSAFE_DELETE(pData);
    }
  }

  inline T& operator*() { return *pData; }

  /*inline sp<T>* operator&() {
    // ASSERT(false);// Catch improper == calls on the sp with this assert.
    return this;
  }*/

  const inline sp<T>* operator()() const { return this; }

  inline T* ref() const { return pData; }
  inline T* operator->() const { return pData; }

  inline sp<T>& operator=(const sp<T>& other)
  {
    // Assignment operator
    sp<T>* a = this;
    sp<T>* b = (sp<T>*)other();
    if (a != b) // Avoid self assignment
    {
      int releas_ = reference->release();
      ASSERT(releas_ >= 0);
      if (releas_ <= 0) {
#ifdef ENV_HAS_DEBUG
        m_count_SP--;
#endif
        mSAFE_DELETE(reference);
        mSAFE_DELETE(pData);
      }

      pData = other.pData;
      reference = other.reference;
      reference->add_ref(); 
    }
    return *this;
  }

  /*inline sp<T>& operator = (const T* spval)
  {
    return *this= sp<T>(spval);
  }*/
};

#endif