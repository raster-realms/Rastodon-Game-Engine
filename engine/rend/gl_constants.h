#ifndef REND_GL_CONSTANTS_H_
#define REND_GL_CONSTANTS_H_

namespace rend {
namespace consts {

static const int WRAP_REPEAT = 0x2901;
static const int WRAP_CLAMP_TO_EDGE = 0x812F;
static const int FILTER_LINEAR = 0x2601;
static const int FILTER_NEAREST = 0x2600;
static const int RGBA = 0x1908;
static const int RGBA16F = 0x881A;
static const int RGBA32F = 0x8814;
static const int UNSIGNED_BYTE = 0x1401;
static const int UNSIGNED_SHORT = 0x1403;
static const int FLOAT = 0x1406;
static const int HALF_FLOAT = 0x140B;
static const int DEPTH_COMPONENT = 0x1902;
static const int DEPTH_COMPONENT16 = 0x81A5;
static const int WRAP_CLAMP_TO_BORDER = 0x812D;
static const int TEXTURE0 = 0x84C0;
static const int TEXTURE_2D = 0x0DE1;
static const int WRAP_MIRRORED_REPEAT = 0x8370;
static const int FILTER_LINEAR_MIPMAP_LINEAR = 0x2703;
static const int RED = 0x1903;
static const int R8 = 0x8229;
static const int RG = 0x8227;
static const int RG8 = 0x822B;
static const int RGB = 0x1907;
static const int RGB8 = 0x8051;
static const int RGBA8 = 0x8058;
static const int INT = 0x1404;
static const int DEPTH_COMPONENT32F = 0x8CAC;
static const int FRAGMENT_SHADER = 0x8B30;
static const int VERTEX_SHADER = 0x8B31;
static const int NONE = 0;
// a uniform or block that the program does not have
static const unsigned int INVALID_INDEX = 0xFFFFFFFFu;

}
}

#endif