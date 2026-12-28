#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/ext.hpp>
#include <iostream>
#include <charconv>
#include <string_view>
#include <loguru.hpp>

#include <GLFW/glfw3.h>

#include "window/window.h"
#include "window/events.h"
#include "world/world.h"
#include "world/WorldManager.h"
#include "ui/gui.h"

int main(int argc, char *argv[]) {

  loguru::init(argc, argv);
  int maxRenderDistance = 16;
  for (int i = 1; i < argc; ++i) {
    if (std::string_view(argv[i]) != "--max-render-distance") continue;
    if (++i < argc) {
      std::string_view value(argv[i]);
      auto end = value.data() + value.size();
      auto result = std::from_chars(value.data(), end, maxRenderDistance);
      if (result.ec == std::errc{} && result.ptr == end &&
          maxRenderDistance >= 16 && maxRenderDistance <= 32) continue;
    }
    std::cerr << "--max-render-distance expects an integer between 16 and 32\n";
    return 1;
  }
  loguru::add_file("logs/debug.log", loguru::Truncate, loguru::Verbosity_MAX);
  loguru::add_file("logs/info.log", loguru::Truncate, loguru::Verbosity_INFO);
  loguru::add_file("logs/error.log", loguru::Truncate, loguru::Verbosity_ERROR);

  LOG_F(INFO, "Starting program");

  Window window = Window();
  Events events(Window::window);
  imgui gui(Window::window);

  auto& worldManager = WorldManager::instance();
  worldManager.createWorld<World>(maxRenderDistance);
  
  glClearColor(0.6f,0.62f,0.65f,1);
  glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  
  LOG_F(INFO, "Starting world draw cycle");
  float lastTime = glfwGetTime();
  while (!window.isShouldClose()) {
    float currentTime = glfwGetTime();
    float delta = currentTime - lastTime;
    lastTime = currentTime;

    window.render();
    
    gui.new_frame();
    gui.loop();
    World* world = worldManager.getActiveWorld();
    if (world)
    {
      world->update(delta,!gui.blocksGameInput());
      world->draw();
    }

    gui.render();
    window.swapBuffers();
    events.pullEvents();
  }
  LOG_F(INFO, "Detected app closing");
  worldManager.gracefulShutdown();
  return 0;
}
