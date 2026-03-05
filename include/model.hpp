#ifndef MODEL_HPP
#define MODEL_HPP

#include <filesystem>
#include <memory>

#include "graphics/mesh.hpp"
#include "graphics/texture.hpp"

class Model {
 public:
  /**
   * @brief Construct a new graphics Model
   *
   * @param mesh The mesh representing the model
   * @param texture The texture to apply onto the model
   */
  Model(std::unique_ptr<Mesh>& mesh, std::unique_ptr<Texture>& texture)
      : mesh(std::move(mesh)), texture(std::move(texture)) {}

  /**
   * @brief Construct a new graphics Model
   *
   * @param device
   * @param graphicsCommandPool
   * @param meshPath The path to the mesh to apply onto this model
   * @param texturePath The path to the texture to apply onto this model
   */
  Model(const Device& device,
        const CommandPool& graphicsCommandPool,
        const std::filesystem::path& meshPath,
        const std::filesystem::path& texturePath)
      : mesh(std::make_unique<Mesh>(meshPath)),
        texture(std::make_unique<Texture>(device, graphicsCommandPool, texturePath)){};

  ~Model();

  void destroy();

  std::unique_ptr<Mesh> mesh;
  std::unique_ptr<Texture> texture;
};

#endif
