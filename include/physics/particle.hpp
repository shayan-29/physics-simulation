#pragma once
#ifndef PHYSICS_PARTICLE_HPP
#define PHYSICS_PARTICLE_HPP

#include <math.h>
#include <vulkan/vulkan_core.h>
#include <array>
#include <cstdint>
#include <ctime>
#include <glm/glm.hpp>
#include <random>
#include <vector>

const uint32_t PARTICLE_COUNT = 65536;

struct Particle {
  glm::vec2 position;
  glm::vec2 velocity;
  glm::vec4 color;

  static VkVertexInputBindingDescription getBindingDescription() {
    VkVertexInputBindingDescription bindingDescription{};
    bindingDescription.binding = 0;
    bindingDescription.stride = sizeof(Particle);
    bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    return bindingDescription;
  }

  static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};

    attributeDescriptions[0].binding = 0;
    attributeDescriptions[0].location = 0;
    attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
    attributeDescriptions[0].offset = offsetof(Particle, position);

    attributeDescriptions[1].binding = 0;
    attributeDescriptions[1].location = 1;
    attributeDescriptions[1].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributeDescriptions[1].offset = offsetof(Particle, color);

    return attributeDescriptions;
  }

  /**
   * @brief Generates particles in a random position
   *
   * @param screenWidth
   * @param screenHeight
   * @param count (optional)
   * @return std::vector<Particle>
   */
  static std::vector<Particle> generateRandomParticles(uint32_t screenWidth,
                                                       uint32_t screenHeight,
                                                       uint32_t count = PARTICLE_COUNT) {
    // Initialize particles
    std::default_random_engine rndEngine((unsigned)time(nullptr));
    std::uniform_real_distribution<float> rndDist(0.0f, 1.0f);

    // Initial particle positions on a circle
    std::vector<Particle> particles(count);
    for (auto& particle : particles) {
      float r = 0.25f * sqrt(rndDist(rndEngine));
      float theta = rndDist(rndEngine) * M_PI * 2;
      float x = r * cos(theta) * screenHeight / screenWidth;
      float y = r * sin(theta);
      particle.position = glm::vec2(x, y);
      particle.velocity = glm::normalize(glm::vec2(x, y)) * 0.00025f;
      particle.color = glm::vec4(rndDist(rndEngine), rndDist(rndEngine), rndDist(rndEngine), 1.0f);
    }

    return particles;
  }
};
#endif