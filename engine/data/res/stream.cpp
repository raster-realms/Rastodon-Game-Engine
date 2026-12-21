#include "./stream.h"

namespace res {

stream::stream(void* data, const _size size)
  : m_file(NULL)
  , m_data((char*)data)
  , m_size(size)
  , m_pos(0)
{
}

stream::stream(platf::file_ifc* file)
  : m_file(file)
  , m_data(NULL)
  , m_size(0)
  , m_pos(0)
{
  ASSERT(file != NULL);
  m_file = file;
  m_size = m_file->totalSize();
}

stream::~stream()
{
  if (m_data != NULL) {
    delete[] m_data;
    m_data = NULL;
  }
}

void
stream::set_pos(const _size pos)
{
  m_pos = pos;
  if (m_file) {
    m_file->seek(m_pos, platf::seek_origin::SET);
  }
}

void
stream::seek(const _size offset)
{
  if (!offset) {
    return;
  }
  if (m_file) {
    m_file->seek(offset, platf::seek_origin::CUR);
  }
  m_pos += offset;
}

void
stream::read_raw(void* data, const _size count)
{
  if (!count) {
    return;
  }
  if (m_file) {
    m_file->read(data, 1, count);
  } else {
    platf::memcpy(data, m_data + m_pos, count);
  }
  m_pos += count;
}

}
