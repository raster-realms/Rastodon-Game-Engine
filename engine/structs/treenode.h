#ifndef ENGINE_STRUCTS_TREENODE_H_
#define ENGINE_STRUCTS_TREENODE_H_

#include "./list.h"

namespace structs {

  template<typename T> class treenode
  {
  public:
    inline treenode() : nodevalue(T()), m_parent_node(NULL) {}
    inline treenode(const T& val): nodevalue(val), m_parent_node(NULL) {}
    inline treenode(const treenode<T>& oth): nodevalue(oth.nodevalue), m_parent_node(oth.m_parent_node)
    {
      clear_children();
      for(int i= 0; i< oth.m_child_nodes.size(); i++) { add_child_node(treenode(oth.m_child_nodes[i])); }
    }
    inline virtual ~treenode()
    {
      //ASSERT(false);
      clear_children(); remove_from_parent(); 
    }

    T nodevalue;

    inline treenode<T>* parent_node() { return m_parent_node; }
    inline structs::list<treenode<T>>& child_nodes() { return m_child_nodes; }

    inline treenode<T>* add_child_node(const treenode<T>& nod)
    {
      treenode<T>* retval_= m_child_nodes.push_back(nod);
      retval_->m_parent_node= this;
      retval_->on_post_node_added();
      return retval_;
    }

    inline void remove_from_parent()
    {
      if(m_parent_node == NULL) { return; }
      m_parent_node->remove_child_node(*this);
    }

    inline void remove_child_node(treenode<T>& node)
    {
      remove_child_node_at(m_child_nodes.find(node).index());
    }

    inline void clear_children()
    {
      for (_size chi = m_child_nodes.size(); chi> 0;)
      {
        chi--;
        remove_child_node_at(chi);
      }
      m_child_nodes.clear();
    }

    virtual void on_post_node_added() {}
    virtual void on_pre_node_removed() {}

    inline bool operator == (const treenode& oth) const { return nodevalue == oth.nodevalue; }
    inline bool operator != (const treenode& oth) const { return !((*this) == oth); }

  protected:
    treenode<T>* m_parent_node;
    structs::list<treenode<T>> m_child_nodes;

    inline void remove_child_node_at(const _size ind)
    {
      ASSERT(ind < m_child_nodes.size());
      if(ind >= m_child_nodes.size()) { return; }
      m_child_nodes[ind].on_pre_node_removed();

      m_child_nodes[ind].m_parent_node= NULL;
      m_child_nodes.removeAt(ind);
    }
  };

}
#endif