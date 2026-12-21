#include "./drawlist.h"

#include <engine/rend/rend.h>

namespace scene {
namespace visual {

namespace {

// A soft deleted object must never sit in the drawn range, no matter which of
// the many culling paths asked for it to be shown.
bool
instance_may_be_visible(::scene::visual::drawable_instance* inst)
{
  if (inst == NULL || !inst->is_visible()) {
    return false;
  }
  return inst->ctx == NULL || inst->ctx->is_alive();
}

} // namespace

void
drawlist::add_instances_buffer()
{
  ASSERT(m_is_hw_instanced == true);
  if (!m_is_hw_instanced)
    return;

  // add buffer entry
  drawable_instances_buffer* buff_ = m_instances_buffers.push_back(
    drawable_instances_buffer(rend::INVALID_BUFFER, true));

  // ASSERT(m_instances.capacity()> 0);
  const _size num_instances = m_max_instance_per_buffer;
  const _size siz_drawable_inst = sizeof(drawable_instance::datactx);
  // bind buffer array object
  // glBindVertexArray(m_vertexArrayObject);

  // create and init instances attributes buffer
  rend::context_ifc* ctx = rend::context();
  buff_->first = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STREAM,
    num_instances * siz_drawable_inst,
    &(m_instances_data_buffer
        .data()[m_max_instance_per_buffer * (m_instances_buffers.size() - 1)]));

  // unbind VAO
  // glBindVertexArray(0);
}

void
drawlist::try_resize()
{
  // enough whole buffers for every slot (add_instance may have appended
  // slots past the last buffer), and room for one more visible instance;
  // the gpu buffers kept in step, or the instances past them never draw
  const _size per = m_max_instance_per_buffer;
  _size need = m_drawable_instances.size();
  if (m_invisible_ptr >= need) {
    need = m_invisible_ptr + 1;
  }
  const _size buffers = (need + per - 1) / per;
  const _size cap = buffers * per;
  if (m_drawable_instances.size() < cap) {
    m_drawable_instances.resize(cap, NULL);
  }
  if (m_instances_data_buffer.size() < cap) {
    m_instances_data_buffer.resize(cap, drawable_instance::datactx());
  }
  if (m_is_hw_instanced) {
    while (m_instances_buffers.size() < buffers) {
      add_instances_buffer();
    }
  }
}

void
drawlist::add_instance(::scene::visual::drawable_instance* inst,
                       const drawable_instance::datactx& data)
{
  // fix instanced buffer length
  try_resize();

  ASSERT(inst != NULL);
  inst->drawlist()->ref = this;

  _size slot = cNPOS;
  for (_size si = m_invisible_ptr; si < m_drawable_instances.size(); si++) {
    if (m_drawable_instances[si] == NULL) {
      slot = si;
      break;
    }
  }
  if (slot == cNPOS) {
    slot = m_drawable_instances.size();
    m_drawable_instances.push_back(NULL);
    m_instances_data_buffer.push_back(drawable_instance::datactx());
  }

  inst->drawlist()->drawlist_index = slot;
  m_drawable_instances[slot] = inst;

  fix_instance_visibility(slot);
  if (m_is_hw_instanced) {
    update_instances_data(m_drawable_instances[slot]);
  }
  try_resize();
}

void
drawlist::fix_instance_visibility(_size i)
{
  if (i == cNPOS || i >= m_drawable_instances.size()) {
    return;
  }

  bool visible_ = false;

  ::scene::visual::drawable_instance* drwinst = m_drawable_instances[i];
  if (drwinst != NULL) {
    if (drwinst->drawlist()->ref != this ||
        drwinst->drawlist()->drawlist_index != i) {
      if (drwinst->drawlist()->drawlist_index == i) {
        drwinst->drawlist()->ref = NULL;
        drwinst->drawlist()->drawlist_index = cNPOS;
      }
      m_drawable_instances[i] = NULL;
      drwinst = NULL;
    } else {
      visible_ = instance_may_be_visible(drwinst);
    }
  }

  if (visible_) {
    if (i < m_invisible_ptr && m_invisible_ptr > 0) {
      return;
    }
    // if(i < m_invisible_ptr)
    swap_instances(i, m_invisible_ptr);    // append to end of visible list
    m_invisible_ptr = m_invisible_ptr + 1; //: m_drawable_instances.size();
    try_resize();
    // ASSERT(m_invisible_ptr < m_drawable_instances.size());
  } else // not visible
  {
    if (i >= m_invisible_ptr) {
      return;
    }
    ASSERT(m_invisible_ptr > 0);
    m_invisible_ptr = m_invisible_ptr - 1; // decrease first non-visible ptr
    swap_instances(i, m_invisible_ptr);    // swap with the last visible one
  }
}

void
drawlist::swap_instances(_size a, _size b)
{
  ASSERT(a < m_drawable_instances.size() && b < m_drawable_instances.size());
  ASSERT(a >= 0 && b >= 0);
  if (a == b) {
    if (m_is_hw_instanced) {
      update_instances_data(m_drawable_instances[a]);
    }
    return;
  }
  drawable_instance* A = m_drawable_instances[a];
  drawable_instance* B = m_drawable_instances[b];

  // ASSERT(false);//double check this method. It could cause trouble;

  // swap drawable instance refs
  if (A != NULL) {
    A->drawlist()->drawlist_index = b;
  }
  if (B != NULL) {
    B->drawlist()->drawlist_index = a;
  }

  m_drawable_instances[a] = B;
  m_drawable_instances[b] = A;

  // swap data
  drawable_instance::datactx tmp_ = m_instances_data_buffer[a];
  m_instances_data_buffer[a] = m_instances_data_buffer[b];
  m_instances_data_buffer[b] = tmp_;

  // if(A != NULL) { A->m_datactx= &m_instances_data_buffer[b]; }
  // if(B != NULL) { B->m_datactx= &m_instances_data_buffer[a]; }

  if (m_is_hw_instanced) {
    update_instances_data(m_drawable_instances[a]);
    update_instances_data(m_drawable_instances[b]);
  }
}

void
drawlist::remove_instance(::scene::visual::drawable_instance* inst)
{
  // auto pos_= m_drawable_instances.find(inst);
  _size pos_ = inst->drawlist->drawlist_index;
  if (pos_ == cNPOS)
    return;
  ASSERT(pos_ < m_drawable_instances.size())

  // nullify instance

  inst->drawlist()->ref = NULL;
  inst->drawlist()->drawlist_index = cNPOS;
  // inst->drawlist()->set_requirements(new drawlist_ref::requirements(this));

  m_instances_data_buffer[pos_] =
    drawable_instance::datactx();    // delete from data buffer
  m_drawable_instances[pos_] = NULL; // delete from instances

  swap_instances(pos_, m_drawable_instances.size() - 1);

  // remove instance from list
  // m_drawable_instances.pop_back();

  if (m_drawable_instances.size() == 0)
    return;

  // fix @ pos
  fix_instance_visibility(pos_);
  if (m_is_hw_instanced) {
    update_instances_data(m_drawable_instances[pos_]);
    update_instances_data(
      m_drawable_instances[m_drawable_instances.size() - 1]);
  }
}

} // namespace visual
} // namespace scene