#pragma once

#include <iostream>

#include <glad/glad.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "SceneController.hpp"
#include "ModelCommonData.hpp"


//#include "Logger.hpp"

//Logger windowLogger;

void openWindow(int width, int height, const char* title);

void loadModelButtonClicked(const char* modelPath, std::vector<ModelData>& loadedModels, SceneController& scene);