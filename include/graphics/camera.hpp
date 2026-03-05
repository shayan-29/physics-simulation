#ifndef CAMERA_HPP
#define CAMERA_HPP

#define _USE_MATH_DEFINES
#include <cmath>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <optional>

#include "window.hpp"

class Camera {
 public:
  /**
   * @brief Construct a new Camera object
   *
   * @param window
   * @param position The camera's initial position
   * @param horizontalAngle The horizontal angle (in radians) of where the camera is facing; 0 => +x
   * direction; PI/2 => +z direction; PI => -x direction
   * @param verticalAngle The vertical angle (in radians) of where the camera is facing; 0 => camera
   * is facing the horizon and PI/2 => camera is looking "up"
   * @param fov The camera's field of view in degrees
   * @param movementSpeed The speed at which the camera should move in world-coords-unit per sec.
   * @param zoomRate The rate at which the fov should change in degrees per single-mouse-scroll
   * (e.g., if zoomRate=5 and you scroll your mouse wheel once, the fov will change by +-5 degrees)
   * @param panFactor The rate at which the camera's position changes as the user pans around. This
   * is used as a factor for the approximation that the conversion from pixel coords to world coords
   * is linear (it's not). I'm too lazy to code the actual change in pixel coords to world coords so
   * this'll do for now. Recommended to keep this value in range of (0, 0.1]
   * @param cursorDepth Since pixel coords are 2D, when converting back to world coords, we can give
   * the converted world coords any depth we like. This value can then be used to control the speed
   * at which the camera looks around. Recommended to keep this value around 1000.
   */
  Camera(const Window& window,
         glm::vec3 position = glm::vec3(30.0f, 0.0f, 0.0f),
         double horizontalAngle = M_PI,
         double verticalAngle = 0,
         float fov = 45.0f,
         float movementSpeed = 30.0f,
         float zoomRate = 2.0f,
         float panFactor = 0.04f,
         float cursorDepth = 1000.0f)
      : window(window),
        position(position),
        horizontalAngle(horizontalAngle),
        verticalAngle(verticalAngle),
        fov(fov),
        movementSpeed(movementSpeed),
        zoomRate(zoomRate),
        panFactor(panFactor),
        cursorDepth(cursorDepth),
        cameraSpace(CameraSpace(horizontalAngle, verticalAngle)){};

  /**
   * @brief Handles key press events by polling the GLFW API
   *
   * @param dt deltatime; the amount of time that has elapsed since the previous frame
   */
  void handleKeyPress(float dt);

  /** @brief Handles mouse motion events and mouse press events */
  void handleMouse();

  /**
   * @brief Handles scroll wheel events
   *
   * @param xOffset Scroll offset in the "horizontal" direction. Should be 0 if using a mouse
   * @param yOffset Scroll offset in the "vertical" direction. If using a mouse, should be 1 when
   * scrolling from down to up and -1 when scrolling from up to down
   */
  void handleScroll(double xOffset, double yOffset);

  glm::mat4 getViewMatrix();
  glm::mat4 getProjectionMatrix(uint32_t width, uint32_t height);

 private:
  const Window& window;

  // Camera position in world coords
  glm::vec3 position;
  // horizontal angle (in radians) of where the camera is facing; 0 => +x direction; PI/2 =>
  // +z direction; PI => -x direction
  double horizontalAngle;
  // vertical angle (in radians) of where the camera is facing; 0 => camera is facing the horizon
  // and PI/2 => camera is looking "up"
  double verticalAngle;
  // Initial Field of View
  float fov;

  // The speed at which the camera should move in world-coords-unit per sec
  float movementSpeed;

  // The rate at which the fov should change in degrees per single-mouse-scroll
  // (e.g., if zoomRate=5 and you scroll your mouse wheel once, the fov will change by +-5 degrees)
  float zoomRate;

  // The rate at which the camera's position changes as the user pans around. This
  // is used as a factor for the approximation that the conversion from pixel coords to world coords
  // is linear (it's not). I'm too lazy to code the actual change in pixel coords to world coords so
  // this'll do for now. Keep this value fairly low (0 < panFactor < 1)
  float panFactor;

  // Since pixel coords are 2D, when converting back to world coords, we can give
  // the converted world coords any depth we like. This value can then be used to control the rate
  // at which the camera looks around
  float cursorDepth;

  struct PrevCursorPos {
    std::optional<double> x;
    std::optional<double> y;
  } prevCursPos;

  // Contains some important vectors relating to the camera in camera space (i.e., relative to the
  // camera's position)
  struct CameraSpace {
    glm::vec3 up;
    glm::vec3 right;

    // The direction the camera is "facing" in camera space
    glm::vec3 camDir;

    CameraSpace(double horizontalAngle, double verticalAngle) {
      update(horizontalAngle, verticalAngle);
    }

    void update(double horizontalAngle, double verticalAngle) {
      // Converting spherical coords to cartesian coords. However, since our vertical angle equals
      // 90 - gamma in spherical coords, we must adjust our conversions a bit
      camDir = glm::vec3(cos(verticalAngle) * cos(horizontalAngle), sin(verticalAngle),
                         cos(verticalAngle) * sin(horizontalAngle));
      right = glm::vec3(cos(horizontalAngle + M_PI_2), 0, sin(horizontalAngle + M_PI_2));
      up = glm::cross(right, camDir);
    }
  } cameraSpace;
};

#endif
