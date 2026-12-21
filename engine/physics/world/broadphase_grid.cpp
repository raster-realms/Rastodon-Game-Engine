#include "./broadphase_grid.h"

namespace physics {

namespace {

static const float kWorldCellsPerAxis = 10.0f;
static const float kMinCellSize = 0.25f;

inline int
clampInt(const int v, const int lo, const int hi)
{
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

inline float
bodyMaxExtent(const body* body)
{
  const float ex = body->aabb.upperBound.x - body->aabb.lowerBound.x;
  const float ey = body->aabb.upperBound.y - body->aabb.lowerBound.y;
  const float ez = body->aabb.upperBound.z - body->aabb.lowerBound.z;
  return math::fmax(ex, math::fmax(ey, ez));
}

} // namespace

int
broadphase_grid::cellCoordToIndex(const int cx, const int cy, const int cz) const
{
  return cx + nx * (cy + ny * cz);
}

bool
broadphase_grid::isCellOccupied(const _size cell) const
{
  return cell < numCells_ && cellOccupied_[cell];
}

_size
broadphase_grid::cellIndexAt(const int cx, const int cy, const int cz) const
{
  return (_size)cellCoordToIndex(cx, cy, cz);
}

void
broadphase_grid::cellDecompose(const _size cell, int& cx, int& cy, int& cz) const
{
  cx = (int)(cell % (_size)nx);
  cy = (int)((cell / (_size)nx) % (_size)ny);
  cz = (int)(cell / (_size)((_size)nx * (_size)ny));
}

bool
broadphase_grid::bodyCellRange(body* body,
                              int& minCx,
                              int& minCy,
                              int& minCz,
                              int& maxCx,
                              int& maxCy,
                              int& maxCz) const
{
  if (!bodyEligibleForBroadphase(body) || cellSize <= 1e-8f) {
    return false;
  }

  const float invCell = 1.0f / cellSize;
  minCx = (int)math::floor((body->aabb.lowerBound.x - origin.x) * invCell);
  minCy = (int)math::floor((body->aabb.lowerBound.y - origin.y) * invCell);
  minCz = (int)math::floor((body->aabb.lowerBound.z - origin.z) * invCell);
  maxCx = (int)math::floor((body->aabb.upperBound.x - origin.x) * invCell);
  maxCy = (int)math::floor((body->aabb.upperBound.y - origin.y) * invCell);
  maxCz = (int)math::floor((body->aabb.upperBound.z - origin.z) * invCell);

  minCx = clampInt(minCx, 0, nx - 1);
  minCy = clampInt(minCy, 0, ny - 1);
  minCz = clampInt(minCz, 0, nz - 1);
  maxCx = clampInt(maxCx, 0, nx - 1);
  maxCy = clampInt(maxCy, 0, ny - 1);
  maxCz = clampInt(maxCz, 0, nz - 1);
  if (maxCx < minCx) {
    maxCx = minCx;
  }
  if (maxCy < minCy) {
    maxCy = minCy;
  }
  if (maxCz < minCz) {
    maxCz = minCz;
  }
  return true;
}

bool
broadphase_grid::build(const structs::list<body*>& bodies)
{
  origin = cVEC_ZERO;
  cellSize = kMinCellSize;
  nx = 0;
  ny = 0;
  nz = 0;
  numCells_ = 0;
  numCellSlots_ = 0;
  numOccupiedCells_ = 0;

  const _size n = bodies.size();
  if (n < 2 || n > kBroadphaseMaxBodies) {
    return false;
  }

  math::vec3 boundsMin(cFLOAT_LARGEST, cFLOAT_LARGEST, cFLOAT_LARGEST);
  math::vec3 boundsMax(-cFLOAT_LARGEST, -cFLOAT_LARGEST, -cFLOAT_LARGEST);
  float maxDynamicExtent = kMinCellSize;
  bool haveBounds = false;

  for (_size i = 0; i < n; ++i) {
    body* body = bodies[i];
    if (!bodyEligibleForBroadphase(body)) {
      continue;
    }

    boundsMin.x = math::fmin(boundsMin.x, body->aabb.lowerBound.x);
    boundsMin.y = math::fmin(boundsMin.y, body->aabb.lowerBound.y);
    boundsMin.z = math::fmin(boundsMin.z, body->aabb.lowerBound.z);
    boundsMax.x = math::fmax(boundsMax.x, body->aabb.upperBound.x);
    boundsMax.y = math::fmax(boundsMax.y, body->aabb.upperBound.y);
    boundsMax.z = math::fmax(boundsMax.z, body->aabb.upperBound.z);

    if (body->type == body::DYNAMIC) {
      maxDynamicExtent = math::fmax(maxDynamicExtent, bodyMaxExtent(body));
    }
    haveBounds = true;
  }

  if (!haveBounds) {
    return false;
  }

  const float pad = maxDynamicExtent * 0.5f;
  boundsMin = boundsMin - math::vec3(pad, pad, pad);
  boundsMax = boundsMax + math::vec3(pad, pad, pad);
  origin = boundsMin;

  const float extentX = boundsMax.x - boundsMin.x;
  const float extentY = boundsMax.y - boundsMin.y;
  const float extentZ = boundsMax.z - boundsMin.z;
  const float worldExtent =
    math::fmax(extentX, math::fmax(extentY, extentZ));

  cellSize = math::fmax(worldExtent / kWorldCellsPerAxis, kMinCellSize);

  nx = (int)math::fmax(1, (int)math::ceil(extentX / cellSize));
  ny = (int)math::fmax(1, (int)math::ceil(extentY / cellSize));
  nz = (int)math::fmax(1, (int)math::ceil(extentZ / cellSize));
  if (nx > kBroadphaseMaxAxis || ny > kBroadphaseMaxAxis ||
      nz > kBroadphaseMaxAxis) {
    cellSize = math::fmax(
      math::fmax(extentX, math::fmax(extentY, extentZ)) /
        (float)kBroadphaseMaxAxis,
      kMinCellSize);
    nx = (int)math::fmax(1, (int)math::ceil(extentX / cellSize));
    ny = (int)math::fmax(1, (int)math::ceil(extentY / cellSize));
    nz = (int)math::fmax(1, (int)math::ceil(extentZ / cellSize));
  }

  numCells_ = (_size)(nx * ny * nz);
  if (numCells_ == 0 || numCells_ > kBroadphaseMaxCells) {
    return false;
  }

  platf::memset(cellOffsets_, 0, (numCells_ + 1) * sizeof(_size));
  platf::memset(cellOccupied_, 0, numCells_ * sizeof(bool));

  _size slotCount = 0;
  for (_size i = 0; i < n; ++i) {
    body* body = bodies[i];
    if (!bodyEligibleForBroadphase(body)) {
      continue;
    }

    int minCx = 0;
    int minCy = 0;
    int minCz = 0;
    int maxCx = 0;
    int maxCy = 0;
    int maxCz = 0;
    if (!bodyCellRange(body, minCx, minCy, minCz, maxCx, maxCy, maxCz)) {
      continue;
    }
    for (int cz = minCz; cz <= maxCz; ++cz) {
      for (int cy = minCy; cy <= maxCy; ++cy) {
        for (int cx = minCx; cx <= maxCx; ++cx) {
          const int cell = cellCoordToIndex(cx, cy, cz);
          cellOffsets_[cell + 1]++;
          slotCount++;
        }
      }
    }
  }

  if (slotCount > kBroadphaseMaxSlots) {
    return false;
  }

  for (_size cell = 0; cell < numCells_; ++cell) {
    cellOffsets_[cell + 1] += cellOffsets_[cell];
    if (cellOffsets_[cell + 1] > cellOffsets_[cell] + 1) {
      cellOccupied_[cell] = true;
      occupiedCells_[numOccupiedCells_++] = cell;
    }
  }

  numCellSlots_ = cellOffsets_[numCells_];
  for (_size c = 0; c <= numCells_; ++c) {
    writeCursors_[c] = cellOffsets_[c];
  }

  for (_size i = 0; i < n; ++i) {
    body* body = bodies[i];
    if (!bodyEligibleForBroadphase(body)) {
      continue;
    }

    int minCx = 0;
    int minCy = 0;
    int minCz = 0;
    int maxCx = 0;
    int maxCy = 0;
    int maxCz = 0;
    if (!bodyCellRange(body, minCx, minCy, minCz, maxCx, maxCy, maxCz)) {
      continue;
    }
    for (int cz = minCz; cz <= maxCz; ++cz) {
      for (int cy = minCy; cy <= maxCy; ++cy) {
        for (int cx = minCx; cx <= maxCx; ++cx) {
          const int cell = cellCoordToIndex(cx, cy, cz);
          const _size slot = writeCursors_[cell];
          cellIndices_[slot] = i;
          writeCursors_[cell] = slot + 1;
        }
      }
    }
  }

  return numOccupiedCells_ > 0;
}

}
