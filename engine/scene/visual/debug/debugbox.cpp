#include "../../../geom.h"

#include "./debugdrawable.h"
#include "./debugbox.h"

namespace scene { namespace visual { namespace debug {

  debug_box* debug_box::m_instance = NULL;
  debug_drawable* debug_box::instance()
  {
    if(debug_box::m_instance == NULL) debug_box::m_instance= new debug_box();
    return debug_box::m_instance;
  }

  debug_box::debug_box():
    debug_drawable()
  {
    m_drawCount= 24;
    m_posCount= 8;
    m_indexCount= 24;

    const math::vec3 min= math::vec3(-1.0f);
    const math::vec3 max= math::vec3(1.0f);

    m_positions[0]= min;
    m_positions[1]= max;
    m_positions[2]= math::vec3(min.x, max.y, max.z);
    m_positions[3]= math::vec3(max.x, min.y, max.z);
    m_positions[4]= math::vec3(min.x, min.y, max.z);
    m_positions[5]= math::vec3(max.x, max.y, min.z);
    m_positions[6]= math::vec3(min.x, max.y, min.z);
    m_positions[7]= math::vec3(max.x, min.y, min.z);

    m_transformAssoc[0]= 
      m_transformAssoc[1]= 
      m_transformAssoc[2]=
      m_transformAssoc[3]=
      m_transformAssoc[4]=
      m_transformAssoc[5]=
      m_transformAssoc[6]=
      m_transformAssoc[7]=
      -1;

    m_indices[0]= 0; m_indices[1]= 6; m_indices[2]= 0; m_indices[3]= 7;
    m_indices[4]= 6; m_indices[5]= 5; m_indices[6]= 7; m_indices[7]= 5;
    m_indices[8]= 4; m_indices[9]= 3; m_indices[10]= 4; m_indices[11]= 2;
    m_indices[12]= 2; m_indices[13]= 1; m_indices[14]= 3; m_indices[15]= 1;
    m_indices[16]= 0; m_indices[17]= 4; m_indices[18]= 7; m_indices[19]= 3;
    m_indices[20]= 6; m_indices[21]= 2; m_indices[22]= 5; m_indices[23]= 1;
  }

  const math::vec3* debug_box::positions() const { return &m_positions[0]; }
  const float* debug_box::transformAssoc() const { return &m_transformAssoc[0]; }
  const uint32* debug_box::indices() const { return &m_indices[0]; }

} } }