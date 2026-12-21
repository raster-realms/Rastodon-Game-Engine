#ifndef ENGINE_GL_BITMAPTEXTURE_H_
#define ENGINE_GL_BITMAPTEXTURE_H_

#include <GL/glew.h>

#include "engine/macros.h"
#include "engine/platf.h"
#include "engine/res.h"

#include "engine/math.h"

#include "./texture.h"

namespace gl {

  class bitmap:
    public texture
  {
  public:
    //static unsigned int MAX_TEXTURE_UNITS;
    bitmap(const char* name, uint32 width, uint32 height, uint32 numComp, const tex_params& tparams= tex_params());
    virtual ~bitmap();    

    inline unsigned char* bitmap_data() { return m_imageData; }

    void clear(const unsigned char* color= NULL, const uint32 numComp= 1);

    virtual void bind(unsigned int unit);

    void set(const _size x, const _size y, const float& color);
    void set(const _size x, const _size y, const math::vec3& color);
    void set(const _size x, const _size y, const math::vec4& color);

    void mod(const _size _x, const _size _y, const _size x_, const _size y_);

    static unsigned char intensityToChar(const float intensity);
    static float charToIntensity(const char color);

  protected:
    math::vec4 changed_bounds;
    bool has_changed;
  };

}

#endif