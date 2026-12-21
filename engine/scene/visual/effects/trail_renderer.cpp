#include "./trail_renderer.h"

#include "../../../data/objects/object.h"
#include "../../../geom/transform.h"
#include "../../../math/functions.h"
#include "../../../physics/clock.h"
#include "../../scene.h"
#include "../meshes/meshinstance.h"
#include "./effects.h"
#include "./effects_util.h"
#include "./trail_instance.h"
#include "./trail_visual.h"

namespace scene {
namespace visual {
namespace effects {

trail_renderer::trail_renderer()
  : data::component((uint32)data::component_type::COMP_TRAIL_RENDERER)
  , enabled(true)
  , follow_object(true)
  , width(7.0f)
  , length(4.0f)
  , sections(2)
  , min_segment_len(0.05f)
  , m_trail_inst(NULL)
  , m_hist_start(0)
  , m_hist_count(0)
  , m_last_sample_pos(cVEC_ZERO)
  , m_has_sample(false)
{
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    m_history[i] = cVEC_ZERO;
  }
  for (int i = 0; i < HIST_CAP; i++) {
    m_samples[i] = cVEC_ZERO;
  }
}

trail_renderer::trail_renderer(const trail_renderer& orig)
  : data::component(orig)
  , enabled(orig.enabled)
  , follow_object(orig.follow_object)
  , width(orig.width)
  , length(orig.length)
  , sections(orig.sections)
  , min_segment_len(orig.min_segment_len)
  , m_trail_inst(NULL)
  , m_hist_start(orig.m_hist_start)
  , m_hist_count(orig.m_hist_count)
  , m_last_sample_pos(orig.m_last_sample_pos)
  , m_has_sample(orig.m_has_sample)
{
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    m_history[i] = orig.m_history[i];
  }
  for (int i = 0; i < HIST_CAP; i++) {
    m_samples[i] = orig.m_samples[i];
  }
  ctx = NULL;
}

trail_renderer::~trail_renderer()
{
  uninit();
}

bool
trail_renderer::is_empty_object() const
{
  if (ctx == NULL || ctx->drawable_inst().ref() == NULL) {
    return true;
  }
  return mDYN_CAST(::scene::visual::mesh_instance*, ctx->drawable_inst().ref()) ==
         NULL;
}

math::vec3
trail_renderer::sample_world_pos() const
{
  if (ctx == NULL || ctx->transform().ref() == NULL) {
    return cVEC_ZERO;
  }
  return ctx->transform()->world().pos();
}

void
trail_renderer::reset_history(const math::vec3& pos)
{
  m_hist_start = 0;
  m_hist_count = 1;
  m_samples[0] = pos;
  m_last_sample_pos = pos;
  m_has_sample = true;
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    m_history[i] = pos;
  }
}

void
trail_renderer::push_sample(const math::vec3& pos)
{
  if (m_hist_count < HIST_CAP) {
    m_samples[(m_hist_start + m_hist_count) % HIST_CAP] = pos;
    m_hist_count++;
  } else {
    m_samples[m_hist_start] = pos;
    m_hist_start = (m_hist_start + 1) % HIST_CAP;
  }
  m_last_sample_pos = pos;
}

math::vec3
trail_renderer::hist_at(int i) const
{
  return m_samples[(m_hist_start + i) % HIST_CAP];
}

math::vec3
trail_renderer::sample_back(const math::vec3& head, float dist) const
{
  if (dist <= 0.0f || m_hist_count <= 0) {
    return head;
  }

  math::vec3 a = head;
  float remain = dist;
  for (int i = m_hist_count - 1; i >= 0; i--) {
    const math::vec3 b = hist_at(i);
    const float seg = (a - b).length();
    if (seg < 1e-8f) {
      a = b;
      continue;
    }
    if (seg >= remain) {
      return a + (b - a) * (remain / seg);
    }
    remain -= seg;
    a = b;
  }
  return a;
}

void
trail_renderer::ensure_trail_instance()
{
  if (m_trail_inst != NULL || !enabled || !are_effects_visuals_ready()) {
    return;
  }
  if (!follow_object && !is_empty_object()) {
    return;
  }

  ::scene::scene* scn = scene_for_object(ctx);
  if (scn == NULL) {
    return;
  }

  ::scene::visual::drawlist* drawlist = scn->get_drawlist(
    trail_visual::instance(), 64);
  if (drawlist == NULL) {
    return;
  }
  drawlist->call_on_instance_draw = true;

  m_trail_inst = new trail_instance(*drawlist);
  m_trail_inst->width = width;
  m_trail_inst->hide();

  reset_history(sample_world_pos());
}

int
trail_renderer::clamped_sections() const
{
  int nsec = sections;
  if (nsec < 1) {
    nsec = 1;
  }
  if (nsec > TRAIL_NPNTS - 1) {
    nsec = TRAIL_NPNTS - 1;
  }
  return nsec;
}

void
trail_renderer::rebuild_trail_transforms()
{
  if (m_trail_inst == NULL) {
    return;
  }

  const int nsec = clamped_sections();
  const int np = nsec + 1;
  for (int i = 0; i < TRAIL_NPNTS; i++) {
    math::vec3 dir;
    if (i + 1 < np) {
      dir = m_history[i + 1] - m_history[i];
    } else if (np > 1) {
      dir = m_history[np - 1] - m_history[np - 2];
    } else {
      dir = math::vec3(0.0f, 0.0f, 1.0f);
    }
    pack_trail_transform(m_trail_inst->transf[i], m_history[i], dir);
  }

  m_trail_inst->n_points = (uint32)nsec;
  m_trail_inst->width = width;
}

void
trail_renderer::init()
{
}

void
trail_renderer::uninit()
{
  mSAFE_DELETE(m_trail_inst);
  m_has_sample = false;
  m_hist_count = 0;
  m_hist_start = 0;
}

void
trail_renderer::update(const float dt)
{
  const bool canSample = follow_object || is_empty_object();
  if (!enabled || !canSample) {
    if (m_trail_inst != NULL) {
      m_trail_inst->hide();
    }
    return;
  }

  ::scene::scene* scn = scene_for_object(ctx);
  if (scn != NULL) {
    register_with_scene(scn);
  }

  ensure_trail_instance();
  if (m_trail_inst == NULL) {
    return;
  }

  const math::vec3 pos = sample_world_pos();
  float step = min_segment_len;
  if (length > 0.0f) {
    step = math::fmax(step, length / (float)(HIST_CAP - 1));
  }
  if (step < 1e-4f) {
    step = 1e-4f;
  }

  if (!m_has_sample) {
    reset_history(pos);
  } else if ((pos - m_last_sample_pos).length() >= step) {
    push_sample(pos);
  }

  const int nsec = clamped_sections();
  const int np = nsec + 1;
  m_history[0] = pos;
  for (int i = 1; i < np; i++) {
    const float t = (float)i / (float)nsec;
    m_history[i] = sample_back(pos, length * t);
  }
  for (int i = np; i < TRAIL_NPNTS; i++) {
    m_history[i] = m_history[np - 1];
  }

  const bool hasSpan = (m_history[0] - m_history[nsec]).length2() > 1e-8f;
  if (hasSpan) {
    m_trail_inst->alpha = 1.0f;
    m_trail_inst->show();
    rebuild_trail_transforms();
  }

  m_trail_inst->update(dt);
  if (hasSpan) {
    m_trail_inst->alpha = 1.0f;
    m_trail_inst->show();
  }
}

void
trail_renderer::paused_update()
{
  const bool canSample = follow_object || is_empty_object();
  if (!enabled || !canSample || m_trail_inst == NULL) {
    return;
  }

  ::scene::scene* scn = scene_for_object(ctx);
  if (scn != NULL) {
    register_with_scene(scn);
  }
}

void
trail_renderer::to_json(data::json::object* changes_obj)
{
  if (!enabled) {
    (*changes_obj)["enabled"] = data::json::value(false);
  }
  if (!follow_object) {
    (*changes_obj)["follow_object"] = data::json::value(false);
  }
  if (width != 7.0f) {
    (*changes_obj)["width"] = data::json::value(width);
  }
  if (length != 4.0f) {
    (*changes_obj)["length"] = data::json::value(length);
  }
  if (sections != 2) {
    (*changes_obj)["sections"] = data::json::value(sections);
  }
  if (min_segment_len != 0.05f) {
    (*changes_obj)["min_segment_len"] = data::json::value(min_segment_len);
  }
}

void
trail_renderer::from_json(data::json::object* changes_obj)
{
  if ((*changes_obj)["enabled"].type() == data::json::value::TYPE_BOOLEAN) {
    enabled = (*changes_obj)["enabled"].unwrap<bool>();
  }
  if ((*changes_obj)["follow_object"].type() ==
      data::json::value::TYPE_BOOLEAN) {
    follow_object = (*changes_obj)["follow_object"].unwrap<bool>();
  }
  if ((*changes_obj)["width"].type() == data::json::value::TYPE_NUMBER) {
    width = (float)(*changes_obj)["width"].unwrap<double>();
  }
  if ((*changes_obj)["length"].type() == data::json::value::TYPE_NUMBER) {
    length = (float)(*changes_obj)["length"].unwrap<double>();
  }
  if ((*changes_obj)["sections"].type() == data::json::value::TYPE_NUMBER) {
    sections = (int)(*changes_obj)["sections"].unwrap<double>();
  }
  if ((*changes_obj)["min_segment_len"].type() ==
      data::json::value::TYPE_NUMBER) {
    min_segment_len = (float)(*changes_obj)["min_segment_len"].unwrap<double>();
  }
}

} // namespace effects
} // namespace visual
} // namespace scene
