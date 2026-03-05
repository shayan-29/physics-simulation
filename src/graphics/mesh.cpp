#include "graphics/mesh.hpp"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>
#include <unordered_map>

#include "TinyObjLoader.hpp"
#include "utils/exception.hpp"

// The hashing algorithm that's needed in order to hash a Vertex as keys for unordered_maps
// Follows cpp's recommendataion: https://en.cppreference.com/w/cpp/utility/hash
namespace std {
template <>
struct hash<Vertex> {
  size_t operator()(Vertex const& vertex) const { return Vertex::hash(vertex); }
};
}  // namespace std

Mesh::Mesh(const std::filesystem::path& path) {
  // See
  // https://docs.vulkan.org/tutorial/latest/08_Loading_models.html#_loading_vertices_and_indices
  tinyobj::attrib_t attrib;
  std::vector<tinyobj::shape_t> shapes;
  std::vector<tinyobj::material_t> materials;
  std::string warn, err;

  if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, path.c_str()))
    throw_exception(warn + err);

  // Maps each unique vertex to its corresponding
  std::unordered_map<Vertex, uint32_t> uniqueVertices;

  for (const auto& shape : shapes) {
    for (const auto& index : shape.mesh.indices) {
      Vertex vertex{};

      vertex.pos = {attrib.vertices[3 * index.vertex_index + 0],
                    attrib.vertices[3 * index.vertex_index + 1],
                    attrib.vertices[3 * index.vertex_index + 2]};

      // Flipping the y-axis since obj files have y=0 at the bottom of the image but vulkan has y=0
      // at the top of the image
      vertex.texCoord = {attrib.texcoords[2 * index.texcoord_index + 0],
                         1.0f - attrib.texcoords[2 * index.texcoord_index + 1]};

      vertex.color = {1.0f, 1.0f, 1.0f};

      vertex.normal = {attrib.normals[3 * index.normal_index + 0],
                       attrib.normals[3 * index.normal_index + 1],
                       attrib.normals[3 * index.normal_index + 3]};

      if (uniqueVertices.count(vertex) == 0) {
        // Only storing unique vertices that haven't been detected before
        uniqueVertices[vertex] = (uint32_t)(vertices.size());
        vertices.push_back(vertex);
      }

      // Fetching the index of the original vertex
      indices.push_back(uniqueVertices[vertex]);
    }
  }
}
