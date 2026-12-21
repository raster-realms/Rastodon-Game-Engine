#include "./camfpsctl.h"

#include "../../physics.h"
#include "../scene.h"
#include "../scenenode.h"

namespace scene {

float cam_fps_ctl::CAMERA_ACC = 30.0f;
float cam_fps_ctl::CAMERA_ROTATION_SPEED = 4.3f;

cam_fps_ctl::cam_fps_ctl(const structs::string& ctlname,
                         ::scene::camera* targetCamera)
  : ::scene::camera_ctl(ctlname, targetCamera)
  , updated_static(false)
  , freemouse(false)
{
  if (m_camera != NULL) {
    math::vec3 pos__ = math::vec3(0.0f, 0.0f, 0.0f);
    float distance = 30.0f;
    math::vec3 dir = math::vec3(0.0f, 0.2f, -0.5f);

    m_camera->set_look_at(pos__);
    m_camera->set_pos(pos__ - (dir.normal() * distance));
  }
}

cam_fps_ctl::~cam_fps_ctl() {}

void
cam_fps_ctl::handle_mouseMoveEvent(const float dt)
{
  if (is_active == false) {
    return;
  }
  ASSERT(ctx != NULL);
  ::scene::scene_node* snode_ = ctx->scene_node().ref();
  if (&ctx->scene_node() == NULL || snode_->m_active_scene == NULL) {
    return;
  }

  ASSERT(m_camera != NULL);
  platf::display* displ_ = snode_->m_active_scene->display;

  ASSERT(displ_ != NULL);

  float ox = math::floor((displ_->width() / 2.0f) + 1);
  float oy = math::floor((displ_->height() / 2.0f) + 1);

  float dx = (float)(input::mouse::mx - ox);
  float dy = (float)(input::mouse::my - oy);

  double circrad = 10; // in pixels

  // mouse move dir
  math::vec2 mdirn_ = math::vec2(dx, dy);
  if (mdirn_.length2() < 1e-10f) {
    // return;
  }
  // if (mdirn_.length2() > circrad * circrad) {
  float len = mdirn_.length();
  if (len == 0.0f) {
    return;
  }

  float speedMult = math::fmin(len, CAMERA_ROTATION_SPEED);
  mdirn_ = mdirn_ / len * speedMult;

  // }

  // change m_camera orientation
  const math::vec3& campos = m_camera->pos();
  const math::vec3& cright = m_camera->right(); // m_camera->m_basright;
  const math::vec3& cup = m_camera->up();       // m_camera->m_basup;
  math::vec3 cdir = m_camera->dir();            // m_camera->m_basdir;
                                                //= 0.015;
  const float speedFactor = (1.2f - math::fabsf(cdir.dot(cGLOBAL_VEC_UP)));
  // glm::vec3 nLookAt= m_camera.GetLookAt();
  cdir += (cright * mdirn_.x) * math::fmin(1.0f, speedFactor) * dt;
  cdir += (-cup * mdirn_.y) * math::fmin(1.0f, speedFactor) * dt;

  const double cos5deg = 0.94619;
  // cdir*= 1;
  if (cdir.dot(cGLOBAL_VEC_UP) > cos5deg) {
    cdir += cGLOBAL_VEC_UP * (-cdir.dot(cGLOBAL_VEC_UP) + cos5deg * 0.99);
  } else if (cdir.dot(cGLOBAL_VEC_UP) < -cos5deg) {
    cdir += cGLOBAL_VEC_UP * (-cdir.dot(cGLOBAL_VEC_UP) - cos5deg * 0.99);
  }
  m_camera->set_look_at(campos + cdir * 1.4f);
  m_camera->recompute_basis_vectors();
  displ_->setCursorPos(ox, oy);
}

void
cam_fps_ctl::paused_update()
{
  if (!is_active || updated_static) {
    data::component::paused_update();
    return;
  }
  const math::vec3& campos = m_camera->pos();
  const math::vec3& cdir = m_camera->dir(); // m_camera->m_basdir;

  m_camera->set_pos(campos);
  m_camera->set_look_at(m_camera->pos() + cdir * 1.4f);
  m_camera->recompute_basis_vectors();

  data::component::paused_update();
  updated_static = true;
}

void
cam_fps_ctl::handle_keyboardEvent(const float dt)
{
  const float dt_ = physics::clock::global.dt;

  const math::vec3& campos = m_camera->pos();
  const math::vec3& cright = m_camera->right(); // m_camera->m_basright;
  const math::vec3& cup = m_camera->up();       // m_camera->m_basup;
  const math::vec3 cdir = m_camera->dir();      // m_camera->m_basdir;

  math::vec3 velInp = math::vec3(0.0f);

  if (input::keyboard::key_pressed[input::keyboard::KEY_UP] ||
      input::keyboard::key_pressed[input::keyboard::KEY_W]) {
    velInp += cdir;
    // sm_camera->setPos(m_camera->basis().pos()+m_camera->basis().dir()*0.3);
  }
  if (input::keyboard::key_pressed[input::keyboard::KEY_DOWN] ||
      input::keyboard::key_pressed[input::keyboard::KEY_S]) {
    velInp += -cdir;
    // m_camera->setPos(m_camera->basis().pos()-m_camera->basis().dir()*0.3);
  }
  if (input::keyboard::key_pressed[input::keyboard::KEY_LEFT] ||
      input::keyboard::key_pressed[input::keyboard::KEY_A]) {
    velInp += -cright;
    // m_camera->setPos(m_camera->basis().pos()+m_camera->basis().right()*0.3);
  }
  if (input::keyboard::key_pressed[input::keyboard::KEY_RIGHT] ||
      input::keyboard::key_pressed[input::keyboard::KEY_D]) {
    velInp += cright;
  }

  vel += velInp.normal() * CAMERA_ACC * dt_;
}

void
cam_fps_ctl::update(const float dt)
{
  if (!is_active) {
    data::component::update(dt);
    return;
  }

  updated_static = false;
  const float dt_ = physics::clock::global.dt;

  if (!freemouse) {
    handle_mouseMoveEvent(dt_);
  }

  handle_keyboardEvent(dt_);

  const math::vec3& campos = m_camera->pos();
  m_camera->set_pos(campos + vel * dt_);
  m_camera->set_look_at(m_camera->look_at() + vel * dt_);
  // m_camera->recompute_view_mat4();
  vel *= 0.97f;
  m_camera->recompute_basis_vectors();

  // platf::display* displ_= ::scene::scene::active_scene->display;
  // ASSERT(displ_ != NULL);
  // glViewport(0,0, displ_->width(), displ_->height());

  data::component::update(dt);
}

void
cam_fps_ctl::reset()
{
  camera_ctl::reset();
  freemouse = false;
}

} // namespace scene