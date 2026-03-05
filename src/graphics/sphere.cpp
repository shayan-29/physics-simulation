#include "graphics/sphere.hpp"

#include <cmath>

// The hashing algorithm that's needed in order to hash a Vertex as keys for unordered_maps
// Follows cpp's recommendataion: https://en.cppreference.com/w/cpp/utility/hash
namespace std {
template <>
struct hash<Vertex> {
  size_t operator()(Vertex const& vertex) const { return Vertex::hash(vertex); }
};
}  // namespace std

Sphere::Sphere(float radius, float sectorCount, float stackCount) {
  float x, y, z, xy;                            // vertex position
  float nx, ny, nz, lengthInv = 1.0f / radius;  // vertex normal
  float cx, cy, cz = 1.0f;                      // vertex color
  float s, t;                                   // vertex texCoord

  float sectorStep = 2 * M_PI / sectorCount;
  float stackStep = M_PI / stackCount;
  float sectorAngle, stackAngle;

  for (int i = 0; i <= stackCount; ++i) {
    stackAngle = M_PI / 2 - i * stackStep;  // starting from pi/2 to -pi/2
    xy = radius * cosf(stackAngle);         // r * cos(u)
    z = radius * sinf(stackAngle);          // r * sin(u)

    // add (sectorCount+1) vertices per stack
    // first and last vertices have same position and normal, but different tex coords
    for (int j = 0; j <= sectorCount; ++j) {
      Vertex vertex{};
      sectorAngle = j * sectorStep;  // starting from 0 to 2pi

      // vertex position (x, y, z)
      x = xy * cosf(sectorAngle);  // r * cos(u) * cos(v)
      y = xy * sinf(sectorAngle);  // r * cos(u) * sin(v)
      vertex.pos = {x, y, z};

      // normalized vertex normal (nx, ny, nz)
      nx = x * lengthInv;
      ny = y * lengthInv;
      nz = z * lengthInv;
      vertex.normal = {nx, ny, nz};

      // vertex tex coord (s, t) range between [0, 1]
      s = (float)j / sectorCount;
      t = (float)i / stackCount;
      vertex.texCoord = {0, 0};

      vertex.color = {cx, cy, cz};

      vertices.push_back(vertex);
    }
  }

  // generate CCW index list of sphere triangles
  // k1--k1+1
  // |  / |
  // | /  |
  // k2--k2+1
  int k1, k2;
  for (int i = 0; i < stackCount; ++i) {
    k1 = i * (sectorCount + 1);  // beginning of current stack
    k2 = k1 + sectorCount + 1;   // beginning of next stack

    for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
      // 2 triangles per sector excluding first and last stacks
      // k1 => k2 => k1+1
      if (i != 0) {
        indices.push_back(k1);
        indices.push_back(k2);
        indices.push_back(k1 + 1);
      }

      // k1+1 => k2 => k2+1
      if (i != (stackCount - 1)) {
        indices.push_back(k1 + 1);
        indices.push_back(k2);
        indices.push_back(k2 + 1);
      }

      // store indices for lines
      // vertical lines for all stacks, k1 => k2
      lineIndices.push_back(k1);
      lineIndices.push_back(k2);
      if (i != 0)  // horizontal lines except 1st stack, k1 => k+1
      {
        lineIndices.push_back(k1);
        lineIndices.push_back(k1 + 1);
      }
    }
  }
}
