#include "./og_reader.h"

#include "./og_instance.h"

namespace data {

og_reader::og_reader(const structs::string& ogPath)
  : m_path(og_definition::resolve_storage_path(ogPath))
  , m_failed(m_path.is_empty())
  , m_definition(NULL)
  , m_definition_mtime(0)
{
  start();
}

og_reader::~og_reader()
{
  drop_objects();
}

void
og_reader::start()
{
  load_task* task = og_definition::new_load_task(m_path, true, m_steps);
  if (task != NULL) {
    m_steps.push(task);
  }
}

void
og_reader::drop_objects()
{
  for (int i = 0; i < (int)m_objects.size(); ++i) {
    delete m_objects[i];
  }
  m_objects.clear();
}

bool
og_reader::read_next()
{
  if (m_failed) {
    return false;
  }
  if (m_definition == NULL) {
    if (m_steps.next()) {
      return true;
    }
    m_definition = m_steps.last_ok ? og_definition::find_loaded(m_path) : NULL;
    if (m_definition == NULL) {
      m_failed = true;
      return false;
    }
    m_definition_mtime = m_definition->file_mtime;
  }
  if (m_objects.size() >= m_definition->objects().size()) {
    return false;
  }
  m_objects.push_back(
    og_instance::new_object_from(m_definition, (int)m_objects.size()));
  return true;
}

// The file can have changed, or have been loaded again, since it was read.
void
og_reader::start_over_if_changed()
{
  if (m_definition == NULL) {
    return;
  }
  const og_definition* def = og_definition::find_loaded(m_path);
  if (def == m_definition && def->file_mtime == m_definition_mtime) {
    return;
  }
  drop_objects();
  m_definition = NULL;
  start();
}

int
og_reader::read(int count)
{
  start_over_if_changed();
  int done = 0;
  while (done < count && read_next()) {
    done++;
  }
  return done;
}

bool
og_reader::create_instance(data::game_object* rootObj)
{
  start_over_if_changed();
  while (read_next()) {
  }
  if (m_failed || rootObj == NULL) {
    return false;
  }
  m_definition->create_instance(rootObj, &m_objects);
  return true;
}

} // namespace data
