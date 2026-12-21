#include "./alloc_overrides.h"

/*
//new overrides
void* operator new(_size size)
{
  //TRACE("new called");
  return NULL;
}

void* operator new(_size size, const std::nothrow_t& noth) noexcept
{
  //TRACE("new no throw called");
  return NULL;
}

void* operator new[](_size size)
{
  //TRACE("new[] called");
  return NULL;
}

void* operator new[](_size size, const std::nothrow_t& noth) noexcept
{
  //TRACE("new[] no throw called");
  return NULL;
}

//delete overrides
void operator delete(void* p)
{
  //TRACE("delete called");
}

void operator delete(void* p, const std::nothrow_t& noth) noexcept
{
  //TRACE("delete no throw called");
}

void operator delete[](void* p)
{
  //TRACE("delete[] called");
}

void operator delete[](void* p, const std::nothrow_t& noth) noexcept
{
  //TRACE("delete[] no throw called");
}

void* operator new(_size size, int32 poolid)
{

}
*/