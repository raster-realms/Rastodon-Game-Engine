#include "./control.h"

namespace ui {

  control::control():
    pos(::ui::pos(math::vec3(0.0f), ::ui::pivot(::ui::pivot::HLEFT, ::ui::pivot::VTOP)))
    , size(::ui::size(math::vec3(0.0f)))
    , parent(NULL)
  {}
  control::control(const ::ui::pos& p, const ::ui::size& s):
    pos(p)
    , size(s)
    , parent(NULL)
  {}
  control::~control()
  {
    auto& childctrls= m_children.values();
    for(_size chi= 0; chi< childctrls.size(); chi++)
    {
      ::ui::control* childCtl= childctrls[chi];
      mSAFE_DELETE(childCtl);
    }
  }

  void control::addChild(::ui::control* ctrl)
  {
    ASSERT(ctrl != NULL);
    ASSERT(m_children[ctrl->name] == NULL);
    m_children.set(ctrl->name, ctrl);
    ctrl->parent= this;
  }

  void control::clear_children()
  {
    auto& childctrls = m_children.values();
    for (_size chi = 0; chi < childctrls.size(); chi++) {
      mSAFE_DELETE(childctrls[chi]);
    }
    m_children.clear();
  }

  void control::update(::ui::ui* uiI, float dt, float t)
  {
    ASSERT(uiI != NULL);

    //reset context
    computeContext.staticChildSize= math::vec2(0.0f, 0.0f);
    computeContext.autoNeighCount= math::vec2(0.0f, 0.0f);
    computeContext.accumNeighbourSize= math::vec2(0.0f, 0.0f);

    //update each dim separately
    for(uint32 dim_= 0 ; dim_< 2; dim_++) {

      //compute size and if needed
      if(parent == NULL)//root element
      {
        size.compute(dim_, uiI->getScreenDim(dim_), 0.0f, 0.0f);
      }
      else if(!::ui::size::isStaticFunc(size.func[dim_]))
      {
        size.compute(
          dim_
        , parent->size.computedVert[dim_]
        , parent->computeContext.staticChildSize[dim_]
        , parent->computeContext.autoNeighCount[dim_]
        );
      }

      //compute pos, if needed
      if(parent == NULL)//root element
      {
        pos.compute(dim_, size.computedVert[dim_], 0.0f, uiI->getScreenDim(dim_), 0.0f);
      }
      else
      {
        pos.compute(
          dim_
          , size.computedVert[dim_]
          , parent->pos.computedVert[dim_]
          , parent->size.computedVert[dim_]
          , parent->computeContext.accumNeighbourSize[dim_]
        );
        parent->computeContext.accumNeighbourSize[dim_]+= size.computedVert[dim_];
      }

      //get child controls list
      auto& childCtrls= m_children.values();

      for(_size chi= 0; chi< childCtrls.size(); chi++)
      {
        ::ui::control* child_= childCtrls[chi];
        ASSERT(child_ != NULL);
        if(::ui::size::isStaticFunc(child_->size.func[dim_]))
        {
          child_->size.compute(dim_, size.computedVert[dim_]);
          computeContext.staticChildSize[dim_]+= child_->size.computedVert[dim_];
        }
        else
        {
          computeContext.autoNeighCount[dim_]+= 1.0f;
        }
      }
    }
  }

  void control::draw(::ui::ui* uiI, float dt, float t)
  {
    update(uiI, dt, t);
    ASSERT(uiI != NULL);

    //draw element
    draw_element(uiI, dt, t);

    //draw children
    auto& childCtrls= m_children.values();
    for(_size chi= 0; chi< childCtrls.size(); chi++)
    {
      ::ui::control* child_= childCtrls[chi];
      ASSERT(child_ != NULL);
      child_->draw(uiI, dt, t);
    }

    //make pos and size invalid on post draw
    size.computed= false;
    pos.computed= false;
  }

  void control::draw_element(::ui::ui* uiI, float dt, float t)
  {
    uiI->resetStyle();
    uiI->setBackgroundColor(math::vec4(0.1f, 0.1f, 0.1f, 0.5f));
    uiI->setStrokeColor(math::vec4(0.0f, 1.0f, 0.0f, 1.0f));
    uiI->setStrokeWidth(3.0f);
    if(parent != NULL)
    {
      uiI->setDrawAbsoluteBounds(
        math::vec4(
          parent->pos.computedVert.x
          , parent->pos.computedVert.y
          , parent->pos.computedVert.x+ parent->size.computedVert.x
          , parent->pos.computedVert.y+ parent->size.computedVert.y
        )
      );
    }
    uiI->drawQuad(
      size.computedVert.xy()
      , pos.computedVert.xy()
      , math::vec3(0.0f)
      , ::ui::ui::DRAWMODE_SOLIDBOX
    );
  }

  //screen control
  screen::screen():
    ::ui::control(
      ::ui::pos(math::vec3(0.0f), ::ui::pivot(::ui::pivot::HLEFT, ::ui::pivot::VTOP))
      , ::ui::size(math::vec3(100.0f))
    )
  {
    pos.func[0]= pos.func[1]= ::ui::pos::FUNC_PIXEL;
    size.func[0]= size.func[1]= ::ui::size::FUNC_PERCENT;
  }
}