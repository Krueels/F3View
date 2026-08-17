#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>
#include <iostream>

struct Vertex
{
	glm::vec3 Position;
	glm::vec3 Normal;
	glm::vec2 TexCoords;
};

class Mesh
{
public:
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	unsigned int VAO, VBO, EBO;
	glm::vec3 color = glm::vec3(0.8f);
	unsigned int textureID = 0;

	Mesh(std::vector<Vertex> verts, std::vector<unsigned int> idx,
		glm::vec3 col = glm::vec3(0.8f), unsigned int texID = 0)
		: vertices(std::move(verts)), indices(std::move(idx)),
		color(col), textureID(texID)
	{
		setupMesh();
	}

	void Draw(const Shader& shader) const {
		unsigned int colorLoc = glGetUniformLocation(shader.ID, "materialColor");
		glUniform3fv(colorLoc, 1, glm::value_ptr(color));

		if (textureID) {
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, textureID);
			unsigned int texLoc = glGetUniformLocation(shader.ID, "hasTexture");
			glUniform1i(texLoc, 1);
			unsigned int samplerLoc = glGetUniformLocation(shader.ID, "tex0");
			glUniform1i(samplerLoc, 0);
		}
		else
		{
			unsigned int texLoc = glGetUniformLocation(shader.ID, "hasTexture");
			glUniform1i(texLoc, 0);
		}

		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, static_cast<int>(indices.size()), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}

private:
	void setupMesh()
	{
		// gera os buffers
		glGenVertexArrays(1, &VAO);
		glGenBuffers(1, &VBO);
		glGenBuffers(1, &EBO);

		glBindVertexArray(VAO);

		// VBO: copia os vertices para a GPU
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

		// EBO: copia os indices para a GPU
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

		// posicao (location = 0) -> 3 floats (vec3)
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));

		// Normal (location = 1) -> 3 floats (vec3)
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

		// TexCoords (location = 2) -> 2 floats (vec2)
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

		glBindVertexArray(0);
	}
};

