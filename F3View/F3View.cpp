#include <Windows.h>
#include <string>
#include <iostream>
#include <memory>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include "Model.h"
#include "Camera.h"
#include "Grid.h"
#include "UI.h"
#include <imgui_impl_glfw.h>

//std::unique_ptr<Model> model;

int scrWidth = 1280, scrHeight = 720;
Camera camera;
UIManager ui;
bool firstMouse = true;
double lastMX = 0.0, lastMY = 0.0;
std::unique_ptr<Model> model;
double lastTime = 0.0;

void centralize_camera() {
    camera.focus(model->center * model->scale, model->scale);
}

void framebuffer_size_callback(GLFWwindow* /*window*/, int width, int height) {
    scrWidth = width;
    scrHeight = height;
    glViewport(0, 0, width, height);
}

void key_callback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/) {
    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        // se IMGUI não está capturando o teclado
        if (!ImGui::GetIO().WantCaptureKeyboard && model) {
            centralize_camera();
        }
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            if (!ImGui::GetIO().WantCaptureMouse) {
                firstMouse = true;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            }
        }
        else if (action == GLFW_RELEASE) {
            if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    }
}

void cursor_callback(GLFWwindow* window, double xpos, double ypos) {
    ImGui_ImplGlfw_CursorPosCallback(window, xpos, ypos);

    if (ImGui::GetIO().WantCaptureMouse)
        return;

    bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    if (!left && !right)
        return;

    if (firstMouse) {
        lastMX = xpos;
        lastMY = ypos;
        firstMouse = false;
        return;
    }

    double dx = xpos - lastMX;
    double dy = ypos - lastMY;
    lastMX = xpos;
    lastMY = ypos;

    if (left) {
        camera.rotate(static_cast<float>(dx * 0.005), static_cast<float>(dy * 0.005));
    }
    else
    {
        glm::vec3 forward = glm::normalize(camera.target - camera.getPosition());
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 up = glm::normalize(glm::cross(right, forward));

        float speed = 0.005f * camera.distance;
        glm::vec3 delta = right * (float)(-dx) * speed + up * (float)dy * speed;
        camera.pan(delta);
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);

    if (!ImGui::GetIO().WantCaptureMouse)
        camera.zoom(static_cast<float>(yoffset * 0.5));
}

std::string openObjFile() {
    char filename[MAX_PATH] = {};
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = "OBJ Files\0*.obj\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

    if (GetOpenFileNameA(&ofn))
        return filename;
    return {};
}

int main(int argc, char* argv[])
{
    // inicializa GLFW
    if (!glfwInit()) {
        std::cerr << "[ ERROR ] Failed in inicialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Cria a janela
    GLFWwindow* window = glfwCreateWindow(1280, 720, "F3view", nullptr, nullptr);
    if (!window) {
        std::cerr << "[ ERROR ] Failed in inicialize WINDOW\n";
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // inicializa GLAD (Carrega os ponteiros das funções OpenGL)
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "[ ERROR ] Failed in inicialize GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL " << glGetString(GL_VERSION) << '\n';
    glEnable(GL_DEPTH_TEST);
    Grid grid;
    ui.init(window);

    const char* vertexShaderSrc = R"(
        #version 330 core
        layout(location = 0) in vec3 aPos;
        layout(location = 1) in vec3 aNormal;
        layout(location = 2) in vec2 aTexCoords;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        out vec3 Normal;
        out vec3 FragPos;
        out vec2 TexCoords;

        void main()
        {
            FragPos = vec3(model * vec4(aPos, 1.0));
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoords = aTexCoords;
            gl_Position = projection * view * vec4(FragPos, 1.0);
        }
    )";

    const char* fragmentShaderSrc = R"(
        #version 330 core
        in vec3 Normal;
        in vec3 FragPos;
        in vec2 TexCoords;
    
        uniform vec3 materialColor;
        uniform bool hasTexture;
        uniform sampler2D tex0;
        uniform vec3 lightDir;
    
        out vec4 FragColor;
    
        void main()
        {
            vec3 normal = normalize(Normal);
            float diff = max(dot(normal, lightDir), 0.0);
    
            vec3 baseColor = materialColor;
            if (hasTexture)
                baseColor *= texture(tex0, TexCoords).rgb;
    
            vec3 result = baseColor * (0.2 + 1.0 * diff);
            FragColor = vec4(result, 1.0);
        }
    )";

    Shader shader(vertexShaderSrc, fragmentShaderSrc);

    

    if (argc > 1) {
        std::cout << "Loaded: " << argv[1] << '\n';
        model = std::make_unique<Model>(argv[1]);
        if (model->meshes.empty())
            model.reset();
        centralize_camera();
    }

    while (!glfwWindowShouldClose(window)) 
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        ui.newFrame();

        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;
        camera.update(dt);

        shader.use();

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)scrWidth / (float)scrHeight,
            0.1f,
            100.0f
        );

        // View: camera olhando para origem
        glm::mat4 view = camera.getViewMatrix();

        // Model: identidade (sem transformação)

        // Envia as matrizes para o shader
        // (precisa achar a location da uniform pelo nome)
        unsigned int modelLoc = glGetUniformLocation(shader.ID, "model");
        unsigned int viewLoc = glGetUniformLocation(shader.ID, "view");
        unsigned int projLoc = glGetUniformLocation(shader.ID, "projection");

        //glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMat));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        // Renderiza todas as meshes do modelo
        if (model) {
            glm::mat4 modelMat = glm::scale(glm::mat4(1.0f), glm::vec3(model->scale));
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMat));

            for (const auto& mesh : model->meshes)
                mesh.Draw(shader);
        }

        glm::vec3 lightDir = glm::normalize(camera.getPosition() - camera.target);
        unsigned int lightLoc = glGetUniformLocation(shader.ID, "lightDir");
        glUniform3fv(lightLoc, 1, glm::value_ptr(lightDir));

        grid.render(view, projection, camera.getPosition());

        if (ImGui::BeginMainMenuBar()) {
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);

            if (ImGui::BeginMenu("File")) {

                if (ImGui::MenuItem("Load Model...")) {
                    std::string path = openObjFile();
                    if (!path.empty()) {
                        model = std::make_unique<Model>(path);
                        if (model->meshes.empty())
                            model.reset();
                        centralize_camera();
                    }
                }

                if (ImGui::MenuItem("Exit")) 
                    glfwSetWindowShouldClose(glfwGetCurrentContext(), true);
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        //ImGui::Begin("Debug");
        //ImGui::Text("Hello World");
        //ImGui::End();

        ui.render();
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ui.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
