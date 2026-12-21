#include "./tasks.h"

#include "../game.h"


namespace tasks {

task::task(task_type tasktype)
  : m_task_type(tasktype)
  , m_weight(0)
  , m_chain(NULL)
{}
task::task(const task& oth)
  : m_task_type(oth.m_task_type)
  , m_weight(oth.m_weight)
  , m_chain(oth.m_chain)
{}

task::~task() {}
memory::allocator* task_runner::m_tasks_allocator =
  new memory::heap_allocator(); // memory::allocator::default_allocator();

// task chain

task_chain::task_chain(task_runner* runner)
  : m_current_task_index(0)
  , m_runner(runner)
{}
task_chain::task_chain(const task_chain& oth)
  : m_tasks_queue(oth.m_tasks_queue)
  , m_current_task_index(oth.m_current_task_index)
  , m_runner(oth.m_runner)
{}
task_chain::~task_chain() {}

// needs to be done using a continue method.

void
task_chain::next()
{
  ASSERT(m_runner != NULL);
  if (m_current_task_index >= m_tasks_queue.size()) {
    return;
  }
  m_runner->m_tasks_queue.push_back(m_tasks_queue[m_current_task_index]);
  m_runner->add_to_estimate_num_tasks(1);
  m_current_task_index++;
}

// task runner

task_runner::task_runner()
  : m_tasks_queue(structs::list<tasks::task*>(m_tasks_allocator))
  , m_estimate_num_tasks(0)
  , m_done_tasks(0)
{}

#ifdef ENV_ALLOW_PRECISE_TIMMING

void
task_runner::process_tasks(const double total_dt)
{
  float t_total = total_dt;
  float dt_task = 0;

  ASSERT(false); // not implemented
}

#endif

void
task_runner::process_tasks_by_count(_size numtasks)
{
  if (m_done_tasks >= m_estimate_num_tasks || m_estimate_num_tasks == 0) {
    m_done_tasks = 0;
    m_estimate_num_tasks = 0;
  }

  static _size pnt_ = 0;
  _size proctasksnum = math::fmin(m_tasks_queue.size(), pnt_ + numtasks);
  for (_size k_ = pnt_; k_ < proctasksnum; k_++) {
    tasks::task* tsk_ = m_tasks_queue[k_];
    ASSERT(tsk_ != NULL);
    tsk_->exec();
    if (tsk_->m_chain != NULL) {
      if (tsk_->m_chain->m_current_task_index ==
          tsk_->m_chain->m_tasks_queue.size()) {
        m_tasks_allocator->delete_<tasks::task_chain>(tsk_->m_chain);
        tsk_->m_chain = NULL;
      }
      if (tsk_->m_chain != NULL) {
        tsk_->m_chain->next();
      }
    }
    m_tasks_allocator->delete_<tasks::task>(tsk_);
    // m_tasks_queue.removeAt(0);
    m_done_tasks++;
    // if(chi.index() == numtasks) { break; }
  }
  pnt_ = proctasksnum;

  /*
    TODO: really refactor the next bit of code. The clear queue code.
    Splice on a fewer occasions - have a pointer to which task we have reached
    , and when the pointer has passed half of the entire array, then splice!
  */
  if (pnt_ == m_tasks_queue.size()) {
    m_tasks_queue.clear();
    // m_tasks_queue.splice(0, proctasksnum);
  }
  // m_tasks_allocator.reset();
}

}