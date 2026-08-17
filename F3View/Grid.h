#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.h"
#include <vector>

class Grid
{
public:
    Grid()
        : shader(
            R"(#version 330 core
            layout(location = 0) in vec3 aPos;
            uniform mat4 mvp;
            void main() {
                gl_Position = mvp * vec4(aPos, 1.0);
            })",

            R"(#version 330 core
            out vec4 FragColor;
            void main() {
                FragColor = vec4(0.5, 0.5, 0.5, 1.0);
            })"
        )
    {
        int halfLines = 10; // 50 linhas pra cada lado = 100 unidades
        std::vector<float> verts;

        float limit = (float)halfLines;
        
        // Linhas paralelas ao eixo X (variando Z)
        for (int i = -halfLines; i <= halfLines; ++i) {
            float z = (float)i;
            verts.insert(verts.end(), { -limit, 0.0f, z,   limit, 0.0f, z });
        }

        // Linhas paralelas ao eixo Z (variando X)
        for (int i = -halfLines; i <= halfLines; ++i) {
            float x = (float)i;
            verts.insert(verts.end(), { x, 0.0f, -limit,   x, 0.0f, limit });
        }

        vertexCount = (int)verts.size() / 3;

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }

    void render(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& cameraPos)
    {
        shader.use();

        glm::mat4 mvp = projection * view;

        glUniformMatrix4fv(glGetUniformLocation(shader.ID, "mvp"), 1, GL_FALSE, glm::value_ptr(mvp));

        glDepthFunc(GL_LEQUAL);

        glBindVertexArray(VAO);
        glDrawArrays(GL_LINES, 0, vertexCount);
        glBindVertexArray(0);

        glDepthFunc(GL_LESS);
    }

private:
    Shader shader;
    unsigned int VAO, VBO;
    int vertexCount = 0;
};