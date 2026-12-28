#pragma once
#include <GLFW/glfw3.h>

class imgui {
private:
  GLFWwindow *window;
  bool inventory = false;
  bool restoreCursor = false;
  bool captureInput = false;
  float wheel = 0;
  void drawInventory();
  bool showLighting = false;
  void drawLighting();

public:
  imgui(GLFWwindow *window);
  ~imgui();

  void init();
  void new_frame();

  void draw_frame();
  void show_debug_shaders(const char *vshader, const char *fshader);

  void main_bar();

  void ShowPerlinNoisePopup(const char *popupName);

  void DrawAtlasPopup(const char* popupName);

  void render();
  void cleanup();

  bool blocksGameInput() const { return captureInput; }
  void loop();
};
