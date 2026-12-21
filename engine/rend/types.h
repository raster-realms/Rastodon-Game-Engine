#ifndef REND_TYPES_H_
#define REND_TYPES_H_

#include "engine/ext.h"

namespace rend {

typedef uint32 BufferHandle;
typedef uint32 VertexLayoutHandle;
typedef uint32 TextureHandle;
typedef uint32 RenderTargetHandle;
typedef uint32 ShaderModuleHandle;
typedef uint32 PipelineHandle;

static const BufferHandle INVALID_BUFFER = 0;
static const VertexLayoutHandle INVALID_VERTEX_LAYOUT = 0;
static const TextureHandle INVALID_TEXTURE = 0;
static const RenderTargetHandle INVALID_RENDER_TARGET = 0;
static const ShaderModuleHandle INVALID_SHADER_MODULE = 0;
static const PipelineHandle INVALID_PIPELINE = 0;

enum class buffer_target : uint32
{
  BUFTARGET_VERTEX = 0,
  BUFTARGET_INDEX = 1,
};

enum class buffer_usage : uint32
{
  BUFUSAGE_STATIC = 0,
  BUFUSAGE_STREAM = 1,
  BUFUSAGE_DYNAMIC = 2,
};

enum class shader_stage : uint32
{
  SHADERSTAGE_VERTEX = 0,
  SHADERSTAGE_FRAGMENT = 1,
};

enum class primitive_type : uint32
{
  PRIM_TRIANGLES = 0,
  PRIM_TRIANGLE_STRIP = 1,
  PRIM_LINES = 2,
  PRIM_POINTS = 3,
};

enum class index_type : uint32
{
  INDEXTYPE_UINT16 = 0,
  INDEXTYPE_UINT32 = 1,
};

enum class texture_format : uint32
{
  TEXFMT_RGBA8 = 0,
  TEXFMT_RGB8 = 1,
  TEXFMT_R8 = 2,
  TEXFMT_DEPTH16 = 3,
  TEXFMT_DEPTH24 = 4,
  TEXFMT_DEPTH32F = 5,
};

enum class depth_func : uint32
{
  DEPTHFUNC_NEVER = 0,
  DEPTHFUNC_LESS = 1,
  DEPTHFUNC_LEQUAL = 2,
  DEPTHFUNC_EQUAL = 3,
  DEPTHFUNC_GREATER = 4,
  DEPTHFUNC_ALWAYS = 5,
};

enum class blend_factor : uint32
{
  BLEND_ZERO = 0,
  BLEND_ONE = 1,
  BLEND_SRC_ALPHA = 2,
  BLEND_ONE_MINUS_SRC_ALPHA = 3,
  BLEND_CONSTANT_COLOR = 4,
};

enum class cull_mode : uint32
{
  CULL_NONE = 0,
  CULL_BACK = 1,
  CULL_FRONT = 2,
};

enum class attribute_type : uint32
{
  ATTRTYPE_FLOAT = 0,
};

struct viewport
{
  int32 x, y, width, height;
};

struct texture_sampler_desc
{
  int32 wrapS;
  int32 wrapT;
  int32 minFilter;
  int32 magFilter;
};

struct vertex_attribute_desc
{
  uint32 location;
  uint32 componentCount;
  attribute_type type;
  uint32 stride;
  uint32 offset;
  bool normalized;
  uint32 divisor;
};

}

#endif
