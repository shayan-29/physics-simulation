#include "model.hpp"

Model::~Model() {
  destroy();
}

void Model::destroy() {
  texture.reset();
}
