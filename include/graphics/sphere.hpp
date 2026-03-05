#ifndef GRAPHICS_SPHERE_HPP
#define GRAPHICS_SPHERE_HPP

#include <vector>

#include "graphics/mesh.hpp"

class Sphere {
 public:
  Sphere(float radius = 1.0f, float sectorCount = 72, float stackCount = 24);

  vps::vertices vertices;
  vps::indices indices;
  vps::indices lineIndices;
};

#endif
