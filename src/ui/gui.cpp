#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <imgui.h>
#include <iterator>
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "glad/glad.h"
#include "gui.h"
#include <vector>
#include "world/generation.h"
#include "graphics/atlas.h"
#include "world/WorldManager.h"
#include "window/events.h"
#include "engine/resources/resource.h"

imgui::imgui(GLFWwindow *window) { this->window = window; init();}

imgui::~imgui() { this->cleanup(); }

void imgui::init() {
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForOpenGL(this->window, true);
  ImGui_ImplOpenGL3_Init();
}

void imgui::new_frame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

void imgui::render() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void imgui::cleanup() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
}

void imgui::loop()
{
  main_bar();
  if (showLighting) drawLighting();
  drawInventory();
}

float red = 0.1f;
float green = 0.0f;
ImVec2 button_size = ImVec2(100, 100);

void imgui::draw_frame() {
  ImGui::SetWindowPos(ImVec2(0, 0));
  ImGui::SetWindowSize(ImVec2(400, 400));

  ImGui::Begin("Demo window");

  ImGui::Text("FPS: %f", ImGui::GetIO().Framerate);

  ImGui::ColorEdit4("Test Color", &red);
  ImGui::Text("RED: %f", red);

  if (ImGui::Button("Add"))
    green += 0.1f;
  ImGui::SliderFloat("Test Slider", &green, 0.0f, 1.0f);
  ImGui::Text("Green: %f", green);

  ImGui::Text("Time: %f", ImGui::GetTime());

  if (ImGui::Button("Exit"))
    glfwSetWindowShouldClose(window, GLFW_TRUE);

  ImGui::End();
}

void imgui::show_debug_shaders(const char *vshader, const char *fshader) {
  ImGui::Text("Vertex:");
  ImGui::Separator();
  ImGui::Text("%s", vshader);

  for (int i = 0; i < 10; i++)
    ImGui::Spacing();

  ImGui::Text("Fragment:");
  ImGui::Separator();
  ImGui::Text("%s", fshader);
}

void imgui::main_bar() {
  ImGui::BeginMainMenuBar();
  if (ImGui::BeginMenu("File", true)) {
    if (ImGui::MenuItem("Open")) {
    }
    if (ImGui::MenuItem("Save")) {
    }
    ImGui::EndMenu();
  }

  if (ImGui::BeginMenu("Debug", true)) {
    ImGui::MenuItem("Lighting",nullptr,&showLighting);
    if (ImGui::Button("Show shader")) {
      ImGui::OpenPopup("Debug shader");
    }
    if (ImGui::Button("Show Metrics")) {
      ImGui::OpenPopup("Debug metrics");
    }
    if (ImGui::Button("Test File Save-Loading")) {
      ImGui::OpenPopup("Test File Save");
    }
    if (ImGui::Button("Noise visualization")) {
      ImGui::OpenPopup("Visualize Perlin noise");
    }
    if (ImGui::Button("Show Texture Atlas"))
      ImGui::OpenPopup("Texture Atlas");
    

    ImGui::Bullet();
    ImGui::Text("FPS: %f", ImGui::GetIO().Framerate);
    if (auto world = WorldManager::instance().getActiveWorld()) {
      const auto* player = world->getPlayer();
      ImGui::Text("Player speed: %.2f blocks/s", player->currentSpeed());
      ImGui::Text("Creative speed (+/-): %.0f blocks/s", player->creativeSpeed());
    }
    
    ShowPerlinNoisePopup("Visualize Perlin noise");
    DrawAtlasPopup("Texture Atlas");
    if (ImGui::BeginPopup("Debug metrics")) {
      ImGui::ShowMetricsWindow();
      ImGui::EndPopup();
    }
    if (ImGui::BeginPopup("Test File Save")) {
      struct Funcs {
        static int MyResizeCallback(ImGuiInputTextCallbackData *data) {
          if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
            ImVector<char> *my_str = (ImVector<char> *)data->UserData;
            IM_ASSERT(my_str->begin() == data->Buf);
            my_str->resize(
                data->BufSize); // NB: On resizing calls, generally
                                // data->BufSize == data->BufTextLen + 1
            data->Buf = my_str->begin();
          }
          return 0;
        }
        static bool MyInputTextMultiline(const char *label,
                                         ImVector<char> *my_str,
                                         const ImVec2 &size = ImVec2(0, 0),
                                         ImGuiInputTextFlags flags = 0) {
          IM_ASSERT((flags & ImGuiInputTextFlags_CallbackResize) == 0);
          return ImGui::InputTextMultiline(
              label, my_str->begin(), (size_t)my_str->size(), size,
              flags | ImGuiInputTextFlags_CallbackResize,
              Funcs::MyResizeCallback, (void *)my_str);
        }

        static void SaveTextToFile(ImVector<char> *data) {
          std::ofstream output_file("./example.txt");
          std::ostream_iterator<char> output_iterator(output_file);
          std::copy(std::begin(*data), std::end(*data), output_iterator);
        }
      };

      static ImVector<char> str;
      if (str.empty())
        str.push_back(0);
      Funcs::MyInputTextMultiline(
          "##Save text to File", &str,
          ImVec2(-FLT_MIN, ImGui::GetTextLineHeight() * 16));
      ImGui::Text("Data: %p\nSize: %d\nCapacity: %d", (void *)str.begin(),
                  str.size(), str.capacity());
      if (ImGui::Button("Save"))
        Funcs::SaveTextToFile(&str);
      ImGui::EndPopup();
    }

    ImGui::EndMenu();
  }

  // Move button to the right
  ImGuiStyle &style = ImGui::GetStyle();
  float buttonWidth1 =
      ImGui::CalcTextSize("Exit").x + style.FramePadding.x * 2.f;
  float widthNeeded = buttonWidth1 + style.ItemSpacing.x;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
                       ImGui::GetContentRegionAvail().x - widthNeeded);
  if (ImGui::Button("Exit"))
    glfwSetWindowShouldClose(window, GLFW_TRUE);

  ImGui::EndMainMenuBar();
}


void imgui::ShowPerlinNoisePopup(const char* popupName = "Perlin Noise") {
    static bool firstOpen = true;
    static GLuint glTextureID = 0;
    static int width = 256, height = 256;
    
    
    if (ImGui::BeginPopup(popupName)) {
        ImGui::SetNextWindowSize(ImVec2(512, 512), ImGuiCond_FirstUseEver);
        // Генерация/регенерация текстуры
        if (firstOpen) {
            // Освобождаем старую текстуру если была
            if (glTextureID != 0) {
                glDeleteTextures(1, &glTextureID);
            }
            
            // Генерируем данные шума (RGBA - 4 канала)
            std::vector<unsigned char> pixelData(width * height * 4);
            float scale = 5.0f;
            
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    float nx = static_cast<float>(x) / width * scale;
                    float ny = static_cast<float>(y) / height * scale;
                    float noiseVal = WorldGenerator::getTerrainHeight(nx, ny);
                    
                    // Преобразуем из [-1, 1] в [0, 255]
                    // unsigned char pixelVal = static_cast<unsigned char>((noiseVal + 1.0f) * 0.5f * 255.0f);
                    
                    // int idx = (y * width + x) * 4;
                    // pixelData[idx + 0] = pixelVal;     // R
                    // pixelData[idx + 1] = pixelVal;     // G  
                    // pixelData[idx + 2] = pixelVal;     // B
                    // pixelData[idx + 3] = 255;          // A
                }
            }
            
            // Создаём OpenGL текстуру
            glGenTextures(1, &glTextureID);
            glBindTexture(GL_TEXTURE_2D, glTextureID);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, 
                        GL_RGBA, GL_UNSIGNED_BYTE, pixelData.data());
            
            glBindTexture(GL_TEXTURE_2D, 0);
            firstOpen = false;
        }
        
        // Простая кнопка для регенерации
        if (ImGui::Button("Regenerate")) {
            firstOpen = true;
        }
        
        ImGui::Separator();
        
        // Отображение текстуры
        if (glTextureID != 0) {
            ImGui::Text("Resolution: %dx%d", width, height);
            ImVec2 imageSize(static_cast<float>(width), static_cast<float>(height));
            
            // Конвертируем GLuint в ImTextureID (void*)
            ImTextureID textureID = (ImTextureID)(intptr_t)glTextureID;
            ImGui::Image(textureID, imageSize);
        }
        
        ImGui::Separator();
        
        // Кнопка закрытия
        if (ImGui::Button("Close")) {
            if (glTextureID != 0) {
                glDeleteTextures(1, &glTextureID);
                glTextureID = 0;
            }
            firstOpen = true;
            ImGui::CloseCurrentPopup();
        }
        
        ImGui::EndPopup();
    }
}

namespace {
void tile(unsigned id, ImVec2 size) {
    const float u = (id % 16) / 16.f;
    const float v = (id / 16) / 16.f;
    // The PNG loader reverses rows within each tile.
    ImGui::Image((ImTextureID)(intptr_t)Atlas::textureAtlas->id, size,
                 {u, v + 1.f/16}, {u + 1.f/16, v});
}

bool slotButton(unsigned id, int number, bool selected, float size) {
    auto pos = ImGui::GetCursorScreenPos();
    auto draw = ImGui::GetWindowDrawList();
    bool clicked = ImGui::InvisibleButton("slot", {size, size});
    bool hover = ImGui::IsItemHovered();
    ImVec2 end(pos.x + size, pos.y + size);
    draw->AddRectFilled(pos, end, hover ? IM_COL32(76,94,104,255) : IM_COL32(28,35,42,235), 5);
    draw->AddRect(pos, end, selected ? IM_COL32(255,205,102,255) : IM_COL32(116,131,140,190),
                  5, 0, selected ? 3.f : 1.f);
    if (id) {
        unsigned tex = blocks::get(id)->textures.front->getID();
        float u = (tex % 16) / 16.f, v = (tex / 16) / 16.f;
        float pad = size * .17f;
        draw->AddImage((ImTextureID)(intptr_t)Atlas::textureAtlas->id,
                       {pos.x+pad,pos.y+pad}, {end.x-pad,end.y-pad},
                       {u,v+1.f/16}, {u+1.f/16,v});
        if (hover) ImGui::SetTooltip("%s", blocks::REGISTRY.at(id).c_str());
    }
    if (number) {
        char label[] = {char('0' + number), 0};
        draw->AddText({pos.x+4,pos.y+2}, IM_COL32_WHITE, label);
    }
    return clicked;
}
}

void imgui::drawInventory() {
    auto world = WorldManager::instance().getActiveWorld();
    if (!world || !Atlas::textureAtlas) return;
    auto& player = *world->getPlayer();
    auto& io = ImGui::GetIO();
    bool toggle = (!io.WantTextInput && Events::jPressed(GLFW_KEY_E)) ||
                  (inventory && Events::jPressed(GLFW_KEY_ESCAPE));
    if (toggle) {
        inventory = !inventory;
        if (inventory) restoreCursor = Events::cursor_locked;
        if (restoreCursor) Events::toggleCursor();
        wheel = 0;
    }
    captureInput = toggle || inventory || io.WantTextInput ||
                   (!Events::cursor_locked && io.WantCaptureMouse);
    const int count = player.slotCount;
    if (!io.WantTextInput) {
        for (int i = 0; i < count; ++i)
            if (Events::jPressed(GLFW_KEY_1 + i)) player.selected = i;
        if (!captureInput) {
            wheel += io.MouseWheel;
            int steps = int(wheel);
            wheel -= steps;
            player.selected = (player.selected - steps % count + count) % count;
        }
    }

    const auto screen = io.DisplaySize;
    float side = std::clamp((screen.x - 62.f) / count, 16.f, 54.f);
    float width = count * side + (count - 1) * 4.f + 16.f;
    const auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                       ImGuiWindowFlags_NoSavedSettings;
    ImGui::SetNextWindowPos({screen.x*.5f,screen.y-14}, ImGuiCond_Always, {.5f,1});
    ImGui::SetNextWindowSize({width,side+16});
    ImGui::Begin("##Hotbar", nullptr, flags | (inventory ? 0 : ImGuiWindowFlags_NoInputs));
    for (int i = 0; i < count; ++i) {
        ImGui::PushID(i);
        if (i) ImGui::SameLine(0,4);
        if (slotButton(player.hotbar[i], i+1, i == player.selected, side)) player.selected = i;
        if (inventory && ImGui::IsItemClicked(ImGuiMouseButton_Right)) player.hotbar[i] = 0;
        ImGui::PopID();
    }
    ImGui::End();

    if (!inventory) return;
    ImGui::SetNextWindowPos({screen.x*.5f,screen.y*.45f}, ImGuiCond_Always, {.5f,.5f});
    ImGui::SetNextWindowSize({width,std::min(230.f,screen.y*.6f)});
    ImGui::Begin("##Creative", nullptr, flags & ~ImGuiWindowFlags_NoScrollbar);
    ImGui::TextColored({1,.81f,.4f,1}, "Creative   /   Slot %d", player.selected+1);
    ImGui::TextWrapped("Select a slot below or press 1-9. Click a block to assign it.");
    ImGui::Separator();
    int i = 0;
    for (const auto& [id,name] : blocks::REGISTRY) {
        if (!id) continue;
        ImGui::PushID(int(id));
        if (i++ % 8) ImGui::SameLine(0,4);
        if (slotButton(id, 0, player.heldBlock() == id, side))
            player.hotbar[player.selected] = id;
        ImGui::PopID();
    }
    ImGui::TextWrapped("Right-click a slot to clear it.   E / Esc to close.");
    ImGui::End();
}

void imgui::DrawAtlasPopup(const char* popupName) {
    if (!ImGui::BeginPopup(popupName)) return;
    if (auto atlas = Atlas::textureAtlas) {
        static float scale = 1.5f;
        ImGui::Text("Atlas  %d x %d", atlas->width, atlas->height);
        ImGui::SliderFloat("Scale", &scale, .5f, 4.f, "%.1fx");
        const auto screen = ImGui::GetIO().DisplaySize;
        float side = 16 * scale;
        ImGui::BeginChild("tiles", {std::min(16*side+20,screen.x*.65f),
                                   std::min(16*side+20,screen.y*.6f)}, false,
                          ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0,0});
        for (int id = 0; id < 256; ++id) {
            if (id % 16) ImGui::SameLine();
            tile(id,{side,side});
            if (ImGui::IsItemHovered()) {
                ImGui::BeginTooltip();
                ImGui::Text("#%d   (%d, %d)", id, id%16, id/16);
                auto it = resources::REGISTRY.find(id);
                if (it != resources::REGISTRY.end()) {
                    ImGui::TextUnformatted(it->second.c_str());
                    tile(id,{96,96});
                }
                ImGui::EndTooltip();
            }
        }
        ImGui::PopStyleVar();
        ImGui::EndChild();
    }
    if (ImGui::Button("Close")) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

void imgui::drawLighting() {
    auto w = WorldManager::instance().getActiveWorld();
    if (!w) return;
    ImGui::SetNextWindowSize({355,650},ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Lighting",&showLighting)) {
        ImGui::End();
        return;
    }
    auto& clock = w->clock;
    auto& settings = w->settings;
    int minutes = int(clock.timeOfDay*1440);
    ImGui::Text("World time   %02d:%02d",minutes/60,minutes%60);
    if (ImGui::SliderInt("Minutes",&minutes,0,1439))
        clock.timeOfDay = std::clamp(minutes,0,1439)/1440.;
    const char* presets[] = {"Night","Sunrise","Noon","Sunset"};
    for (int i=0;i<4;++i) {
        if (i) ImGui::SameLine();
        if (ImGui::Button(presets[i])) clock.timeOfDay = i*.25;
    }
    ImGui::Checkbox("Freeze time",&clock.frozen);
    ImGui::SliderFloat("Day (s)",&settings.dayDuration,1,86400,"%.0f",
                       ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
    ImGui::SliderFloat("Night",&settings.nightBrightness,0,1,"%.2f",ImGuiSliderFlags_AlwaysClamp);
    auto player = w->getPlayer();
    auto day = clock.sample(settings,player->getCamera()->position.y);
    ImGui::Text("Sunlight %.0f%%",day.brightness*100);
    ImGui::SameLine();
    ImGui::ColorButton("Sun",{day.sun.r,day.sun.g,day.sun.b,1});
    ImGui::SameLine();
    ImGui::ColorButton("Sky",{day.sky.r,day.sky.g,day.sky.b,1});
    if (ImGui::CollapsingHeader("Atmosphere")) {
        static WorldLightingSettings draft = settings;
        ImGui::InputInt("Space",&draft.spaceHeight);
        ImGui::InputInt("Sun plane",&draft.sunlightHeight);
        ImGui::InputInt("Fade starts",&draft.darknessStart);
        ImGui::InputInt("Dark below",&draft.darknessHeight);
        if (!draft.valid()) ImGui::TextWrapped("Use ascending heights from darkness to space within +/-4096.");
        else if (ImGui::Button("Apply heights")) {
            draft.dayDuration = settings.dayDuration;
            draft.nightBrightness = settings.nightBrightness;
            settings = draft;
            w->relight();
        }
    }
    ImGui::Separator();
    ImGui::TextUnformatted("Selected block");
    auto p = player->selectedPosition();
    auto c = p ? w->getChunks()->getChunkByBlock(p->x,p->y,p->z) : nullptr;
    if (c && c->light && c->lightingReady) {
        auto l = (*c->light)[((1+(p->y&15))*18+1+(p->z&15))*18+1+(p->x&15)];
        ImGui::Text("Sky %d   R %d   G %d   B %d",l.sky(),l.red(),l.green(),l.blue());
        auto color = glm::max(day.sun*(day.brightness*l.sky()/15.f),
                              glm::vec3(l.red(),l.green(),l.blue())/15.f);
        ImGui::SameLine();
        ImGui::ColorButton("Result",{color.r,color.g,color.b,1});
    } else ImGui::TextDisabled("No sample");
    ImGui::Combo("View",&w->lightMode,"Normal\0Sky only\0RGB only\0Fullbright\0");
    ImGui::Checkbox("Disable AO",&w->disableAO);
    ImGui::Separator();
    const auto& s = w->stats;
    ImGui::Text("Pending %d   Dirty %d",s.pending,s.dirty);
    ImGui::Text("CPU %.2f ms   Uploads %.2f ms",s.cpuMs,s.uploadMs);
    ImGui::Text("Last worker job %.2f ms",s.lastJobMs);
    double mib = sizeof(LightVolume)/1048576.;
    ImGui::Text("Volumes %.1f MiB   GPU %.1f MiB",s.volumes*mib,s.textures*mib);
    ImGui::DragScalar("CPU budget",ImGuiDataType_Double,&w->cpuBudget,.1f);
    ImGui::DragScalar("Upload budget",ImGuiDataType_Double,&w->uploadBudget,.1f);
    w->cpuBudget = std::clamp(w->cpuBudget,.5,16.);
    w->uploadBudget = std::clamp(w->uploadBudget,.1,16.);
    if (ImGui::Button("Recalculate loaded lighting")) w->relight();
    ImGui::End();
}
