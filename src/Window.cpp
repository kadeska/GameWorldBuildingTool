#include <limits>

#include <glm/fwd.hpp>

#include "RendererOpenGL.hpp"
#include "ModelLoader.hpp"

#include "ShaderProg.hpp"

#include "SceneController.hpp"

#include "FileHelper.hpp"

#include "Window.hpp"

// imgui stuff
//----------------------

struct BuildingPieces 
{
	const char* corridor_corner = "models/kenney_modular-dungeon-kit_1.0/Models/FBX_format/corridor-corner.fbx";
	const char* corridor = "models/kenney_modular-dungeon-kit_1.0/Models/FBX_format/corridor.fbx";
    const char* corridor_intersection = "models/kenney_modular-dungeon-kit_1.0/Models/FBX_format/corridor-intersection.fbx";

}buildingPieces;

const char* items[] = { buildingPieces.corridor_corner, buildingPieces.corridor, buildingPieces.corridor_intersection };
static int selectedItem = 0;

//----------------------


GLFWwindow* window = nullptr;

// model paths
//std::string corridor_corner = "models/kenney_modular-dungeon-kit_1.0/Models/FBX_format/corridor-corner.fbx";

std::vector<GpuMesh> gpuMeshes;

std::vector<ModelData> loadedModels = {};

GLuint modelShader;

// flag for if there is a model already in the que to be placed in the scene
bool isPlacingModel = false;

void windowlog(const char* prefix, const char* message)
{
	std::cout << "[" << prefix << "] " << message << std::endl;
}

void openWindow(int width, int height, const char* title)
{
    // window initializing 
    {
        if (!glfwInit())
        {
            std::cerr << "Failed to initialize GLFW\n";
            return;
        }

        // Request an OpenGL 3.3 Core context.
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        window = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (!window)
        {
            std::cerr << "Failed to create GLFW window\n";
            glfwTerminate();
            return;
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1); // Enable vsync.

        if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
        {
            std::cerr << "Failed to initialize GLAD\n";
            glfwDestroyWindow(window);
            glfwTerminate();
            return;
        }
        glEnable(GL_DEPTH_TEST);
        modelShader = createModelShader();
        if (!modelShader)
        {
            windowlog("ShaderProg", "Failed to create model shader.");
            glfwDestroyWindow(window);
            glfwTerminate();
            return;
        }
    }
	// IMGUI initializing 
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 330");
    }


    SceneController scene;
    scene.cameraPosition = glm::vec3(600.0f, 661.7f, 800.0f);
    scene.cameraTarget = glm::vec3(0.0f, 211.7f, 0.0f);
    scene.farPlane = 3000.0f;
    
    scene.snapToGrid = true;
    scene.gridSpacing = 100.0f;

    float angle = 0;


    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        // IMGUI frame
        {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

			ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Once);
			ImGui::SetNextWindowSize(ImVec2(350, 200), ImGuiCond_Once);

            ImGui::Begin("Builder", nullptr, /*ImGuiWindowFlags_AlwaysAutoResize |*/ ImGuiWindowFlags_NoMove);

            if (ImGui::BeginCombo("Building Pieces", items[selectedItem]))
            {
                for (int i = 0; i < IM_ARRAYSIZE(items); ++i)
                {
                    const bool isSelected = (selectedItem == i);

                    if (ImGui::Selectable(items[i], isSelected))
                        selectedItem = i;

                    if (isSelected)
                        ImGui::SetItemDefaultFocus();
                }

                ImGui::EndCombo();
            }

            if (ImGui::Button("Load Piece"))
            {
                std::cout << "Button clicked! Selected: " << items[selectedItem] << '\n';

				

				loadModelButtonClicked(items[selectedItem], loadedModels, scene);
            }

            ImGui::SliderFloat("Angle", &angle, 0.0f, 5.0f);
            

            if (ImGui::Button("Save")) 
            {
				std::cout << "Save button clicked! Saving model placements...\n";



                //loadedModels.at(0).ID
				//loadedModels.at(0).position

                makeSaveFile();

                for (ModelData& modelData : loadedModels)
                {
                    // Process each model data
					std::cout << "Model Dir: " << modelData.dir << ", Model ID: " << modelData.ID << ", Position: ("
						<< modelData.position.x << ", "
						<< modelData.position.y << ", "
						<< modelData.position.z << ")\n";
					writeModelDataToFile(modelData);
                }
                
            }

            ImGui::End();
            ImGui::Render();
        }
        // IMGUI frame end

        int framebufferWidth = 0;
        int framebufferHeight = 0;
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

        glViewport(0, 0, framebufferWidth, framebufferHeight);
        glClearColor(0.12f, 0.14f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (framebufferWidth > 0 && framebufferHeight > 0)
        {
            scene.UpdatePlacement(window, 0, 0, framebufferWidth, framebufferHeight, ImGui::GetIO().WantCaptureMouse);

            //std::cout << scene.previewPosition.x << ", "
            //    << scene.previewPosition.z << '\n';


            if (!loadedModels.empty())
            {
                ModelData& newest = loadedModels.back();

                if (scene.isPlacing)
                {
                    newest.position = scene.previewPosition;
                }
                else if (!newest.placed)
                {
                    newest.position = scene.placedPosition;
                    newest.placed = true;
					isPlacingModel = false;
                }
            }

            const glm::mat4 view = scene.GetViewMatrix();
            const glm::mat4 projection = scene.GetProjectionMatrix(static_cast<float>(framebufferWidth) / framebufferHeight);
            //const float angle = 0;// static_cast<float>(glfwGetTime()) * 0.8f;

            glUseProgram(modelShader);

            const GLint mvpLocation = glGetUniformLocation(modelShader, "uMVP");
            const GLint textureLocation = glGetUniformLocation(modelShader, "uColorTexture");

            if (textureLocation != -1) glUniform1i(textureLocation, 0);

            for (const ModelData& modelData : loadedModels)
            {
                const glm::vec3 position = (!modelData.placed && scene.isPlacing) ? scene.previewPosition : modelData.position;



                const glm::mat4 model = scene.GetModelMatrix(position, modelData.center, angle);
                const glm::mat4 mvp = projection * view * model;

                if (mvpLocation != -1)
                {
                    glUniformMatrix4fv(mvpLocation, 1, GL_FALSE, glm::value_ptr(mvp));
                }

                for (const GpuMesh& mesh : modelData.gpuMeshes)
                {
                    glActiveTexture(GL_TEXTURE0);
                    glBindTexture(GL_TEXTURE_2D, mesh.colorTexture);
                    glBindVertexArray(mesh.vao);
                    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
                }
            }

            glBindVertexArray(0);
        }



        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);

        // DEBUG
        {
            //GLenum glError = glGetError();
        //if (glError != GL_NO_ERROR)
        //{
        //    std::cerr << "OpenGL error after drawing: 0x"
        //        << std::hex << glError << std::dec << '\n';
        //}
        }
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glDeleteProgram(modelShader);

    // Also delete each mesh's VAO and buffers here, using the actual
    // buffer field names from your GpuMesh definition.

    glfwDestroyWindow(window);
    glfwTerminate();
}

void loadModelButtonClicked(const char* modelPath, std::vector<ModelData>& loadedModels, SceneController& scene)
{
    if (isPlacingModel) 
    {
		return; // Prevent loading a new model while another is being placed
    }
    isPlacingModel = true;
    std::string error;

    if (loadModel(modelPath, loadedModels.emplace_back(), error))
    {
        windowlog("ModelLoader", "Model loaded successfully.");

        //const ModelData& model = loadedModels.back();
        //std::cout << "Model has " << model.meshes.size() << " meshes.\n";

        ModelData& model = loadedModels.back();

        for (MeshData& mesh : model.meshes)
        {
            if (mesh.vertices.empty() || mesh.indices.empty())
                continue;

            model.gpuMeshes.push_back(uploadMesh(mesh));
        }

        if (!model.gpuMeshes.empty())
        {
            scene.BeginPlacement();
        }

        scene.BeginPlacement();

        //std::cout << "Model meshes: " << model.meshes.size() << '\n';

        //for (const GpuMesh& mesh : gpuMeshes)
        //    std::cout << "GPU mesh indices: " << mesh.indexCount << '\n';
    }
    else
    {
        loadedModels.pop_back();
        windowlog("ModelLoader", error.c_str());
        windowlog("ModelLoader", "Failed to load model.");
    }
}
