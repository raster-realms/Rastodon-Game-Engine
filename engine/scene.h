#ifndef ENGINE_SCENE_H_
#define ENGINE_SCENE_H_

#include "./scene/animations/animation.h"
#include "./scene/armature/armature_ctl.h"
#include "./scene/armature/armature_ctl_instance.h"
#include "./scene/scenenode.h"
#include "./scene/visual/core/drawable.h"
#include "./scene/visual/core/drawable_instance.h"
#include "./scene/visual/core/drawlist.h"
#include "./scene/visual/core/material.h"

#ifdef ENV_MODE_DEBUG
#include "./scene/visual/debug/debugbox.h"
#include "./scene/visual/debug/debugdrawable.h"
#include "./scene/visual/debug/debugempty.h"
#include "./scene/visual/debug/debugfrustrum.h"
#include "./scene/visual/debug/debuginstance.h"
#include "./scene/visual/debug/debugline.h"
#include "./scene/visual/debug/debugpoint.h"
#include "./scene/visual/debug/debugtriangle.h"
#include "./scene/visual/debug/functions.h"

#endif

#include "./scene/camera/camballctl.h"
#include "./scene/camera/camera.h"
#include "./scene/camera/cameractl.h"
#include "./scene/camera/camfpsctl.h"
#include "./scene/camera/camturntablectl.h"
#include "./scene/camera/fixedviewctl.h"
#include "./scene/lights/light.h"
#include "./scene/lights/lightctl.h"
#include "./scene/scene.h"
#include "./scene/visual/meshes/billboard.h"
#include "./scene/visual/meshes/box.h"
#include "./scene/visual/meshes/enums.h"
#include "./scene/visual/meshes/mesh.h"
#include "./scene/visual/meshes/meshinstance.h"
#include "./scene/visual/meshes/plane.h"
#include "./scene/visual/meshes/uvsphere.h"

#endif