#include "./diligent_device.h"
#include "./diligent_glsl_shader.h"

#include <engine/rend/context.h>

#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <RefCntAutoPtr.hpp>

#if VULKAN_SUPPORTED
#include <EngineFactoryVk.h>
#endif
#if D3D12_SUPPORTED
#include <EngineFactoryD3D12.h>
#endif
#if D3D11_SUPPORTED
#include <EngineFactoryD3D11.h>
#endif
#if GL_SUPPORTED || GLES_SUPPORTED
#include <EngineFactoryOpenGL.h>
#endif

#include <RenderDevice.h>
#include <DeviceContext.h>
#include <SwapChain.h>
#include <GraphicsTypes.h>
#include <PipelineState.h>
#include <Shader.h>
#include <Buffer.h>
#include <Texture.h>

using namespace Diligent;

namespace rend {
namespace diligent_backend {

class diligent_context : public context_ifc
{
public:
  BufferHandle create_buffer(buffer_target, buffer_usage, _size, const void*) override
  {
    return INVALID_BUFFER;
  }
  void delete_buffers(uint32, BufferHandle*) override {}
  void bind_buffer(buffer_target, BufferHandle) override {}
  void buffer_data(buffer_target, _size, const void*, buffer_usage) override {}
  void buffer_sub_data(buffer_target, _size, _size, const void*) override {}
  VertexLayoutHandle create_vertex_layout() override { return INVALID_VERTEX_LAYOUT; }
  void delete_vertex_layouts(uint32, VertexLayoutHandle*) override {}
  void bind_vertex_layout(VertexLayoutHandle) override {}
  void vertex_attrib_pointer(uint32, uint32, attribute_type, bool, uint32, _size) override {}
  void enable_vertex_attrib_array(uint32) override {}
  void vertex_attrib_divisor(uint32, uint32) override {}
  void draw_arrays(primitive_type, int32, int32) override {}
  void draw_elements(primitive_type, int32, index_type, const void*) override {}
  void draw_arrays_instanced(primitive_type, int32, int32, int32) override {}
  void draw_elements_instanced(primitive_type, int32, index_type, const void*, int32) override {}
  void disable_vertex_attrib_array(uint32) override {}
  void set_viewport(const viewport&) override {}
  void set_depth_test(bool) override {}
  void set_depth_func(depth_func) override {}
  void set_depth_mask(bool) override {}
  void set_blend(bool) override {}
  void set_blend_func(blend_factor, blend_factor) override {}
  void set_blend_color(float, float, float, float) override {}
  void set_cull_face(bool) override {}
  void set_cull_mode(cull_mode) override {}
  void set_clear_color(float, float, float, float) override {}
  void set_clear_depth(float) override {}
  void set_color_mask(bool, bool, bool, bool) override {}
  void set_color_mask_draw_buffer(uint32, bool, bool, bool, bool) override {}
  void set_polygon_offset(bool, float, float) override {}
  void clear_depth() override {}
  void clear_color_buffer() override {}
  void clear_color_draw_buffer(uint32, float, float, float, float) override {}
  void clear_color_and_depth() override {}
  void get_viewport(int[4]) override {}
  bool depth_test_enabled() override { return false; }
  bool blend_enabled() override { return false; }
  void active_texture(uint32) override {}
  void bind_texture_2d(TextureHandle) override {}
  void set_line_width(float) override {}
  void set_point_size(float) override {}
};

struct diligent_device_state
{
  RefCntAutoPtr<IRenderDevice> render_device;
  RefCntAutoPtr<IDeviceContext> immediate_ctx;
  RefCntAutoPtr<ISwapChain> swap_chain;
  RefCntAutoPtr<IPipelineState> screen_pso;
  RefCntAutoPtr<IBuffer> screen_vertex_buffer;
  RefCntAutoPtr<ITexture> screen_color_texture;
  RefCntAutoPtr<IShaderResourceBinding> screen_srb;
  bool initialized;
  bool uses_glsl_backend;
};

struct diligent_device::impl : diligent_device_state
{
};

static diligent_device* s_device = NULL;

static bool
create_engine(const NativeWindow& native_window, diligent_device_state* impl)
{
  SwapChainDesc swap_chain_desc;

#if GL_SUPPORTED || GLES_SUPPORTED
  {
    auto* factory = GetEngineFactoryOpenGL();
    if (factory != NULL) {
      EngineGLCreateInfo engine_ci;
      engine_ci.Window = native_window;
      IDeviceContext* immediate_ctx = nullptr;
      factory->CreateDeviceAndSwapChainGL(engine_ci,
                                          &impl->render_device,
                                          &immediate_ctx,
                                          swap_chain_desc,
                                          &impl->swap_chain);
      if (impl->render_device && impl->swap_chain && immediate_ctx != nullptr) {
        impl->immediate_ctx.Attach(immediate_ctx);
        impl->uses_glsl_backend = true;
        return true;
      }
    }
  }
#endif

#if VULKAN_SUPPORTED
  {
    auto* factory = GetEngineFactoryVk();
    if (factory != NULL) {
      EngineVkCreateInfo engine_ci;
      IDeviceContext* contexts[1] = {};
      factory->CreateDeviceAndContextsVk(engine_ci, &impl->render_device, contexts);
      if (impl->render_device) {
        factory->CreateSwapChainVk(impl->render_device,
                                   contexts[0],
                                   swap_chain_desc,
                                   native_window,
                                   &impl->swap_chain);
        if (impl->swap_chain) {
          impl->immediate_ctx.Attach(contexts[0]);
          impl->uses_glsl_backend = true;
          return true;
        }
      }
    }
  }
#endif

#if D3D12_SUPPORTED
  {
    auto* factory = GetEngineFactoryD3D12();
    if (factory != NULL && factory->LoadD3D12()) {
      EngineD3D12CreateInfo engine_ci;
      IDeviceContext* contexts[1] = {};
      factory->CreateDeviceAndContextsD3D12(
        engine_ci, &impl->render_device, contexts);
      if (impl->render_device) {
        factory->CreateSwapChainD3D12(impl->render_device,
                                      contexts[0],
                                      swap_chain_desc,
                                      FullScreenModeDesc{},
                                      native_window,
                                      &impl->swap_chain);
        if (impl->swap_chain) {
          impl->immediate_ctx.Attach(contexts[0]);
          impl->uses_glsl_backend = false;
          return true;
        }
      }
    }
  }
#endif

#if D3D11_SUPPORTED
  {
    auto* factory = GetEngineFactoryD3D11();
    if (factory != NULL) {
      EngineD3D11CreateInfo engine_ci;
      IDeviceContext* contexts[1] = {};
      factory->CreateDeviceAndContextsD3D11(
        engine_ci, &impl->render_device, contexts);
      if (impl->render_device) {
        factory->CreateSwapChainD3D11(impl->render_device,
                                      contexts[0],
                                      swap_chain_desc,
                                      FullScreenModeDesc{},
                                      native_window,
                                      &impl->swap_chain);
        if (impl->swap_chain) {
          impl->immediate_ctx.Attach(contexts[0]);
          impl->uses_glsl_backend = false;
          return true;
        }
      }
    }
  }
#endif

  return false;
}

static bool
create_white_texture(IRenderDevice* device, RefCntAutoPtr<ITexture>& out_texture)
{
  TextureDesc tex_desc;
  tex_desc.Type = RESOURCE_DIM_TEX_2D;
  tex_desc.Width = 1;
  tex_desc.Height = 1;
  tex_desc.Format = TEX_FORMAT_RGBA8_UNORM;
  tex_desc.BindFlags = BIND_SHADER_RESOURCE;
  tex_desc.Name = "diligent spike screen_color";

  TextureSubResData subres;
  const uint32 white_pixel = 0xFFFFFFFFu;
  subres.pData = &white_pixel;
  subres.Stride = sizeof(uint32);

  TextureData tex_data;
  tex_data.pSubResources = &subres;
  tex_data.NumSubresources = 1;

  device->CreateTexture(tex_desc, &tex_data, &out_texture);
  return out_texture != NULL;
}

static bool
create_screen_vertex_buffer(IRenderDevice* device, RefCntAutoPtr<IBuffer>& out_buffer)
{
  const float vertices[] = {
    -1.0f, -1.0f,
    3.0f, -1.0f,
    -1.0f, 3.0f,
  };

  BufferDesc buffer_desc;
  buffer_desc.Usage = USAGE_IMMUTABLE;
  buffer_desc.BindFlags = BIND_VERTEX_BUFFER;
  buffer_desc.CPUAccessFlags = CPU_ACCESS_NONE;
  buffer_desc.Size = sizeof(vertices);
  buffer_desc.Name = "diligent spike fullscreen tri";

  BufferData init_data;
  init_data.pData = vertices;
  init_data.DataSize = sizeof(vertices);
  device->CreateBuffer(buffer_desc, &init_data, &out_buffer);
  return out_buffer != NULL;
}

static bool
create_screen_glsl_pipeline(diligent_device_state* impl)
{
  if (!impl->render_device || !impl->swap_chain) {
    return false;
  }

  RefCntAutoPtr<IShader> vs =
    create_glsl_shader_from_file(
      impl->render_device, "shaders/common/screen/screen.vert", SHADER_TYPE_VERTEX);
  RefCntAutoPtr<IShader> ps =
    create_glsl_shader_from_file(
      impl->render_device, "shaders/common/screen/screen.frag", SHADER_TYPE_PIXEL);
  if (!vs || !ps) {
    return false;
  }

  if (!create_white_texture(impl->render_device, impl->screen_color_texture)) {
    return false;
  }
  if (!create_screen_vertex_buffer(impl->render_device, impl->screen_vertex_buffer)) {
    return false;
  }

  LayoutElement layout_elements[] = {
    LayoutElement{ 0, 0, 2, VT_FLOAT32, False },
  };

  GraphicsPipelineStateCreateInfo pso_ci;
  PipelineStateDesc& psod = pso_ci.PSODesc;
  psod.Name = "rend diligent glsl screen";
  psod.PipelineType = PIPELINE_TYPE_GRAPHICS;
  psod.ResourceLayout.DefaultVariableType = SHADER_RESOURCE_VARIABLE_TYPE_STATIC;

  GraphicsPipelineDesc& gp = pso_ci.GraphicsPipeline;
  gp.NumRenderTargets = 1;
  gp.RTVFormats[0] = impl->swap_chain->GetDesc().ColorBufferFormat;
  gp.DSVFormat = impl->swap_chain->GetDesc().DepthBufferFormat;
  gp.PrimitiveTopology = PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  gp.RasterizerDesc.CullMode = CULL_MODE_NONE;
  gp.DepthStencilDesc.DepthEnable = False;
  gp.InputLayout.LayoutElements = layout_elements;
  gp.InputLayout.NumElements = 1;

  pso_ci.pVS = vs;
  pso_ci.pPS = ps;

  impl->render_device->CreateGraphicsPipelineState(pso_ci, &impl->screen_pso);
  if (!impl->screen_pso) {
    return false;
  }

  auto* screen_color_srv =
    impl->screen_color_texture->GetDefaultView(TEXTURE_VIEW_SHADER_RESOURCE);
  auto* static_var =
    impl->screen_pso->GetStaticVariableByName(SHADER_TYPE_PIXEL, "screen_color");
  if (static_var == NULL || screen_color_srv == NULL) {
    return false;
  }
  static_var->Set(screen_color_srv);

  impl->screen_pso->CreateShaderResourceBinding(&impl->screen_srb, true);
  if (!impl->screen_srb) {
    return false;
  }

  return true;
}

static bool
create_spike_pipeline(diligent_device_state* impl)
{
  if (!impl->uses_glsl_backend) {
    return false;
  }
  return create_screen_glsl_pipeline(impl);
}

diligent_device::diligent_device()
  : m_context(new diligent_context())
  , m_impl(new impl())
{
  m_impl->initialized = false;
  m_impl->uses_glsl_backend = false;
  device_ifc::set_instance(this);
}

diligent_device::~diligent_device()
{
  if (device_ifc::instance() == this) {
    device_ifc::set_instance(NULL);
  }
  delete m_context;
  m_context = NULL;
  delete m_impl;
  m_impl = NULL;
}

bool
diligent_device::initialize(void* native_window, uint32 width, uint32 height)
{
  if (m_impl->initialized) {
    return true;
  }

  if (native_window == NULL) {
    return false;
  }

  NativeWindow window;
#if defined(_WIN32)
  window.hWnd = native_window;
#else
  window.pDisplay = NULL;
  window.WindowId = reinterpret_cast<size_t>(native_window);
#endif

  if (!create_engine(window, m_impl)) {
    return false;
  }

  if (width > 0 && height > 0) {
    m_impl->swap_chain->Resize(width, height);
  }

  if (!create_spike_pipeline(m_impl)) {
    return false;
  }

  m_impl->initialized = true;
  return true;
}

void
diligent_device::resize(uint32 width, uint32 height)
{
  if (!m_impl->initialized || !m_impl->swap_chain || width == 0 || height == 0) {
    return;
  }
  m_impl->swap_chain->Resize(width, height);
}

void
diligent_device::finish()
{
  if (m_impl->immediate_ctx) {
    m_impl->immediate_ctx->Flush();
  }
}

const char*
diligent_device::info(device_info what)
{
  switch (what) {
    case device_info::VENDOR: return "Diligent Engine";
    case device_info::RENDERER: return "Diligent";
    default: return "n/a";
  }
}

context_ifc*
diligent_device::immediate_context()
{
  return m_context;
}

texture_3d_ifc*
diligent_device::create_texture_3d()
{
  return NULL; // not written yet
}

bool
diligent_device::render_fullscreen_spike()
{
  if (!m_impl->initialized || !m_impl->immediate_ctx || !m_impl->swap_chain ||
      !m_impl->screen_pso || !m_impl->screen_vertex_buffer) {
    return false;
  }

  auto* rtv = m_impl->swap_chain->GetCurrentBackBufferRTV();
  auto* dsv = m_impl->swap_chain->GetDepthBufferDSV();
  m_impl->immediate_ctx->SetRenderTargets(1, &rtv, dsv, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);

  const float clear_color[] = { 0.15f, 0.15f, 0.18f, 1.0f };
  m_impl->immediate_ctx->ClearRenderTarget(rtv, clear_color, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  if (dsv) {
    m_impl->immediate_ctx->ClearDepthStencil(
      dsv, CLEAR_DEPTH_FLAG, 1.f, 0, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  }

  m_impl->immediate_ctx->SetPipelineState(m_impl->screen_pso);
  if (m_impl->screen_srb) {
    m_impl->immediate_ctx->CommitShaderResources(
      m_impl->screen_srb, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
  }

  IBuffer* buffers[] = { m_impl->screen_vertex_buffer };
  m_impl->immediate_ctx->SetVertexBuffers(
    0, 1, buffers, nullptr, RESOURCE_STATE_TRANSITION_MODE_TRANSITION, SET_VERTEX_BUFFERS_FLAG_RESET);

  DrawAttribs draw_attrs;
  draw_attrs.NumVertices = 3;
  m_impl->immediate_ctx->Draw(draw_attrs);
  return true;
}

void
diligent_device::present()
{
  if (m_impl->swap_chain) {
    m_impl->swap_chain->Present();
  }
}

bool
init_device(void* native_window, uint32 width, uint32 height)
{
  if (s_device == NULL) {
    s_device = new diligent_device();
  }
  return s_device->initialize(native_window, width, height);
}

}
}
