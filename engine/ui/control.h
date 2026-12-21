#ifndef ENGINE_UI_CONTROL_H_
#define ENGINE_UI_CONTROL_H_

#include "../platf.h"

#include "./ui.h"
#include "./vertex.h"

namespace ui {

  class control
  {
  protected:
    struct compute_ctx 
    {
      math::vec2 staticChildSize;
      math::vec2 autoNeighCount;
      math::vec2 accumNeighbourSize;
    };
  public:
    
    control();
    control(const ::ui::pos& p, const ::ui::size& s);
    virtual ~control();

    virtual void update(::ui::ui* uiI, float dt, float t);
    virtual void draw(::ui::ui* uiI, float dt, float t);

    void addChild(::ui::control* ctrl);
    void clear_children();

    ::ui::control* parent;

    ::ui::pos pos;
    ::ui::size size;

    structs::string name;

  protected:
    virtual void draw_element(::ui::ui* uiI, float dt, float t); //=0;

    structs::hashmap<structs::string, ::ui::control*> m_children;
    compute_ctx computeContext;
  };


  //screen control
  class screen:
    public control
  {
  public:
    screen();
  };

}

#endif