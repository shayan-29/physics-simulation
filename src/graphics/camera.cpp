#include "graphics/camera.hpp"

void Camera::handleKeyPress(float dt) {
  // Move forward
  if (glfwGetKey(window.window, GLFW_KEY_W) == GLFW_PRESS)
    position += cameraSpace.camDir * dt * movementSpeed;
  // Move backward
  if (glfwGetKey(window.window, GLFW_KEY_S) == GLFW_PRESS)
    position -= cameraSpace.camDir * dt * movementSpeed;
  // Strafe right
  if (glfwGetKey(window.window, GLFW_KEY_D) == GLFW_PRESS)
    position += cameraSpace.right * dt * movementSpeed;
  // Strafe left
  if (glfwGetKey(window.window, GLFW_KEY_A) == GLFW_PRESS)
    position -= cameraSpace.right * dt * movementSpeed;
  // Fly up
  if (glfwGetKey(window.window, GLFW_KEY_E) == GLFW_PRESS)
    position += cameraSpace.up * dt * movementSpeed;
  // Fly down
  if (glfwGetKey(window.window, GLFW_KEY_Q) == GLFW_PRESS)
    position -= cameraSpace.up * dt * movementSpeed;
}

void Camera::handleMouse() {
  // Fetching the mouse mouse click states
  int rightClickState = glfwGetMouseButton(window.window, GLFW_MOUSE_BUTTON_RIGHT);
  int middleClickState = glfwGetMouseButton(window.window, GLFW_MOUSE_BUTTON_MIDDLE);

  if (rightClickState == GLFW_PRESS || middleClickState == GLFW_PRESS) {
    // Right mouse button has been pressed, so fetch the cursor's position
    double xpos, ypos;
    glfwGetCursorPos(window.window, &xpos, &ypos);

    if (prevCursPos.x.has_value() && prevCursPos.y.has_value()) {
      // In vulkan, the "origin" of the window in pixel space is the top left of the window,
      // positive x faces "right", but positive y faces "down". Because of this, we need to flip
      // dPixelY since our camera expects a positive y to face "up" like a regular cartesian system
      double dPixelX = xpos - prevCursPos.x.value();
      double dPixelY = -1.0 * (ypos - prevCursPos.y.value());

      if (rightClickState == GLFW_PRESS) {
        // Using the law of cosines to make the camera look around
        // NOTE: casting from a float to double should be safe
        double dThetaY = acos(1.0 - pow(dPixelY, 2.0) / (2.0 * pow((double)cursorDepth, 2.0)));
        double dThetaX = acos(1.0 - pow(dPixelX, 2.0) / (2.0 * pow((double)cursorDepth, 2.0)));

        if (dPixelY > 0.0)
          verticalAngle += dThetaY;
        else
          verticalAngle -= dThetaY;
        if (dPixelX > 0.0)
          horizontalAngle += dThetaX;
        else
          horizontalAngle -= dThetaX;
      } else if (middleClickState == GLFW_PRESS) {
        // This some risky behavior (casting double to float), but the values for the delta should
        // fall within both double and float ranges, and any precision loss should be fine for this
        // purpose
        position -= cameraSpace.right * (float)dPixelX * panFactor;
        position -= cameraSpace.up * (float)dPixelY * panFactor;
      }
    }

    // Updating the previous cursor position
    prevCursPos.x = xpos;
    prevCursPos.y = ypos;
  } else {
    // Right mouse button has been released, so we reset the previous cursor position
    prevCursPos.x.reset();
    prevCursPos.y.reset();
  }
}

void Camera::handleScroll(double xOffset, double yOffset) {
  // We want it where when the user zooms out, the camera pans out, and vice versa. So here we -=
  // instead of += because yOffset is +1 when you zoom in and -1 when you zoom out (i.e., fov should
  // get smaller as you zoom in and larger as you zoom out)
  fov -= yOffset * zoomRate;
}

glm::mat4 Camera::getViewMatrix() {
  // Updating the camera space based on any changes that have occurred with the horizontal or
  // vertical angles
  cameraSpace.update(horizontalAngle, verticalAngle);

  // The first arg is the camera's position in world coords. The 2nd arg is the coordinate (in world
  // coords) that the camera should look at. The 3rd arg is the unit vector representing the
  // direction that the "top" of the camera is facing
  return glm::lookAt(position, position + cameraSpace.camDir, cameraSpace.up);
}

glm::mat4 Camera::getProjectionMatrix(uint32_t width, uint32_t height) {
  auto proj = glm::perspective(glm::radians(fov), width / (float)height, 0.1f, 1000.0f);

  // GLM was originally designed for OpenGL, where the Y coordinate of the clip coordinates is
  // inverted. The easiest way to compensate for that is to flip the sign on the scaling factor of
  // the Y axis in the projection matrix. If you don’t do this, then the image will be rendered
  // upside down.
  proj[1][1] *= -1;

  return proj;
}