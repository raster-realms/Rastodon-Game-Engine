#ifndef ENGINE_DATA_LOAD_STEPS_H_
#define ENGINE_DATA_LOAD_STEPS_H_

#include "../structs/list.h"
#include "../structs/string.h"

namespace data {

class load_steps;

// Something that is loaded one thing at a time, a file for example.
class load_task
{
public:
  load_task()
    : ok(true)
  {
  }
  virtual ~load_task() {}

  // Does the next thing. False when there is nothing left, `ok` says then how
  // it went. A task can push another one: that one is done first, and its
  // result is in load_steps::last_ok when this one goes on.
  virtual bool step(load_steps& steps) = 0;

  bool ok;
  structs::string og_path; // only set by the tasks that read an og
};

// The tasks in progress, the last one is worked on. The same steps are used to
// load in one go (run) and to spread the work over frames (next).
class load_steps
{
public:
  load_steps()
    : last_ok(true)
  {
  }
  ~load_steps()
  {
    for (_size ti = m_tasks.size(); ti > 0; --ti) {
      delete m_tasks[ti - 1];
    }
  }

  void push(load_task* task) { m_tasks.push_back(task); }

  // Does one thing. False when everything is done.
  bool next()
  {
    while (m_tasks.size() > 0) {
      load_task* task = m_tasks.peek_back();
      if (task->step(*this)) {
        return true;
      }
      last_ok = task->ok;
      m_tasks.pop_back();
      delete task;
    }
    return false;
  }

  // Does all that is left. Returns how the first task ended.
  bool run()
  {
    while (next()) {
    }
    return last_ok;
  }

  bool is_loading_og(const structs::string& path) const
  {
    for (_size ti = 0; ti < m_tasks.size(); ++ti) {
      if (m_tasks[ti]->og_path == path) {
        return true;
      }
    }
    return false;
  }

  bool last_ok;

private:
  load_steps(const load_steps&);
  load_steps& operator=(const load_steps&);

  structs::list<load_task*> m_tasks;
};

} // namespace data

#endif
