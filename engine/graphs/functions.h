#ifndef ENGINE_GRAPHS_FUNCTIONS_H_
#define ENGINE_GRAPHS_FUNCTIONS_H_

#include "./node.h"

namespace graphs {

// A* distance functions
double
dist_manhattan(const math::vec3& a, const math::vec3& b);

void
compute_path(graphs::node* start,
             graphs::node* end,
             structs::list<graphs::node*>& path,
             double (*dist)(graphs::node* a, graphs::node* b),
             bool (*allow)(graphs::node* a, graphs::edge* to_a));
}

#endif