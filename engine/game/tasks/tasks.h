#ifndef ENGINE_TASKS_H_
#define ENGINE_TASKS_H_

#include "../../dll.h"
#include "../../memory/allocators.h"
#include "../../structs.h"

namespace tasks {

enum class task_type
{
  DONT_CARE
};

/*
  - we will use the timing task executor inside the editor,
  and gather how much time does one task take on average.
  - once we have gathered the statistic, we will set task weights for the budget
  execution;
*/

class task_chain;
class task
{
public:
  task(task_type tasktype);
  task(const task& oth);
  virtual ~task();

  virtual void exec() = 0;

  float m_weight;
  task_type m_task_type;

  task_chain* m_chain;

  /*
  void* m_caller;
  void* m_argobj;
  */
};

class task_runner;

class task_chain
{
public:
  task_chain(task_runner* runner = NULL);
  task_chain(const task_chain& oth);
  virtual ~task_chain();

  virtual void next();

  inline void push_back(task* taskToAdd)
  {
    if (taskToAdd == NULL) {
      return;
    }
    m_tasks_queue.push_back(taskToAdd);
    taskToAdd->m_chain = this;
  }

  structs::list<task*> m_tasks_queue;
  _size m_current_task_index;
  task_runner* m_runner;
};

/* NOTE: The task runner will be perfect to test the frame allocator,
  as there will need to be rapid deletion of tasks. */
class task_runner
{
public:
  task_runner();

  void process_tasks_by_count(_size numtasks);
  // void process_tasks(const double budget);//this will run with the computed
  // task weights

#ifdef ENV_ALLOW_PRECISE_TIMMING
  void process_tasks(const double total_dt);

  structs::list<double> m_task_average_dt_by_type;
#endif

  structs::list<task*> m_tasks_queue;

  // tasks allocators
  static ENGINE_DATA memory::allocator* m_tasks_allocator;

  template<typename T>
  inline T* allocate()
  {
    return m_tasks_allocator->new_<T>();
  }

  inline void add_to_estimate_num_tasks(_size newtasks)
  {
    m_estimate_num_tasks += newtasks;
  }
  _size m_done_tasks;

protected:
  _size m_estimate_num_tasks;

  // memory::heap_allocator m_tasks_heap;
  // memory::allocator* m_tasks_allocator;
};

}
#endif