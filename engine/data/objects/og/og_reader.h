#ifndef ENGINE_DATA_OBJECTS_OG_OG_READER_H_
#define ENGINE_DATA_OBJECTS_OG_OG_READER_H_

#include "../../load_steps.h"
#include "./og_definition.h"

namespace data {

// Reads an og a few things at a time, so a game can spread it over frames: its
// assets, its objects and links, then a copy of every object for one instance.
// Nothing gets into a scene before create_instance.
class og_reader
{
public:
  og_reader(const structs::string& ogPath);
  ~og_reader();

  // Reads the next `count` things. Returns how many were read, 0 when there is
  // nothing left or the file can't be loaded.
  int read(int count);
  bool failed() const { return m_failed; }

  // Reads what is left, then puts the instance on the object.
  bool create_instance(data::game_object* rootObj);

private:
  og_reader(const og_reader&);
  og_reader& operator=(const og_reader&);

  void start();
  void start_over_if_changed();
  bool read_next();
  void drop_objects();

  structs::string m_path;
  load_steps m_steps;
  bool m_failed;
  og_definition* m_definition; // set once the file is read
  int64 m_definition_mtime;
  structs::list<data::game_object*> m_objects;
};

} // namespace data

#endif
