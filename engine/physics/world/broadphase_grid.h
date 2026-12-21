#ifndef ENGINE_PHYSICS_WORLD_BROADPHASE_GRID_H_
#define ENGINE_PHYSICS_WORLD_BROADPHASE_GRID_H_

#include "../../math.h"
#include "../../structs/list.h"
#include "../objects/body.h"

namespace physics {

static const _size kBroadphaseMaxBodies = 256;
static const int kBroadphaseMaxAxis = 32;
static const _size kBroadphaseMaxCells =
  (_size)(kBroadphaseMaxAxis * kBroadphaseMaxAxis * kBroadphaseMaxAxis);
static const _size kBroadphaseMaxSlots = 65536;

inline bool
bodyEligibleForBroadphase(const body* body)
{
  return body != NULL && body->type != body::GHOST && body->collisionResponse;
}

inline bool
bodyPassiveForBroadphase(const body* body)
{
  return body != NULL && body->type == body::DYNAMIC && body->allowSleep &&
         body->sleepState == body::ZZZ_SLEEPING;
}

inline bool
bodyActiveForBroadphase(const body* body)
{
  return bodyEligibleForBroadphase(body) && !bodyPassiveForBroadphase(body);
}

class broadphase_grid
{
public:
  math::vec3 origin;
  float cellSize;
  int nx;
  int ny;
  int nz;

  bool build(const structs::list<body*>& bodies);

  _size numCells() const { return numCells_; }
  _size numOccupiedCells() const { return numOccupiedCells_; }
  _size occupiedCell(const _size index) const { return occupiedCells_[index]; }
  _size cellBegin(const _size cell) const { return cellOffsets_[cell]; }
  _size cellEnd(const _size cell) const { return cellOffsets_[cell + 1]; }
  const _size* cellIndices() const { return cellIndices_; }
  bool isCellOccupied(const _size cell) const;
  _size cellIndexAt(const int cx, const int cy, const int cz) const;
  void cellDecompose(const _size cell, int& cx, int& cy, int& cz) const;

private:
  int cellCoordToIndex(const int cx, const int cy, const int cz) const;
  bool bodyCellRange(body* body,
                     int& minCx,
                     int& minCy,
                     int& minCz,
                     int& maxCx,
                     int& maxCy,
                     int& maxCz) const;

  _size cellOffsets_[kBroadphaseMaxCells + 1];
  _size cellIndices_[kBroadphaseMaxSlots];
  _size occupiedCells_[kBroadphaseMaxCells];
  _size writeCursors_[kBroadphaseMaxCells + 1];
  bool cellOccupied_[kBroadphaseMaxCells];
  _size numCells_;
  _size numCellSlots_;
  _size numOccupiedCells_;
};

}

#endif
