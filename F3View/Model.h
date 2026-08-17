#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Mesh.h"

#include <vector>
#include <iostream>
#include <string>
#include <stb_image.h>

class Model
{
public:
    std::vector<Mesh> meshes;
    std::string directory;
    float scale = 1.0f;
    glm::vec3 center = glm::vec3(0.0f);

    explicit Model(const std::string& path) {
        loadModel(path);
    }

private:
    void loadModel(const std::string& path)
    {
        Assimp::Importer importer;

        // Carrega o arquivo com algumas opcoes de pos-processamento:
        // - aiProcess_Triangulate: converte poligonos em triangulos
        // - aiProcess_GenNormals: gera normais se o .obj nao tiver
        // - aiProcess_FlipUVs: inverte eixos UV (OpenGL vs DirectX)
        const unsigned int flags = aiProcess_Triangulate | aiProcess_GenNormals | aiProcess_FlipUVs;
        const aiScene* scene = importer.ReadFile(path, flags);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cerr << "Erro Assimp: " << importer.GetErrorString() << '\n';
            return;
        }

        // Extrai o diretorio para futuros carregamentos de textura
        directory = path.substr(0, path.find_last_of("/\\"));

        // Processa o no raiz recursivamente
        processNode(scene->mRootNode, scene);
        computeScale();
    }

    unsigned int loadTexture(const std::string& path) const
    {
        unsigned int texID;
        glGenTextures(1, &texID);
        glBindTexture(GL_TEXTURE_2D, texID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        int w, h, channels;
        //stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 0);
        if (data)
        {
            GLenum format = channels == 4 ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            stbi_image_free(data);
            std::cout << "Textura carregada: " << path << " (" << w << "x" << h << ")\n";
        }
        else
        {
            std::cerr << "Falha ao carregar textura: " << path << '\n';
            glDeleteTextures(1, &texID);
            return 0;
        }

        return texID;
    }

    void processNode(aiNode* node, const aiScene* scene)
    {
        // Processa cada mesh neste no
        for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }

        // Processa os filhos recursivamente
        for (unsigned int i = 0; i < node->mNumChildren; ++i)
        {
            processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
        {
            Vertex vertex{};
            vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f);
            vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; ++j)
                indices.push_back(face.mIndices[j]);
        }

        // ─── Material ───
        glm::vec3 color(0.8f);
        unsigned int texID = 0;

        if (mesh->mMaterialIndex >= 0)
        {
            aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];

            // Cor difusa (Kd)
            aiColor3D kd(0.8f, 0.8f, 0.8f);
            mat->Get(AI_MATKEY_COLOR_DIFFUSE, kd);
            color = glm::vec3(kd.r, kd.g, kd.b);

            // Textura difusa (map_Kd)
            aiString texPath;
            if (mat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS)
            {
                std::string fullPath = directory + "/" + texPath.C_Str();
                texID = loadTexture(fullPath);
            }

            //fallback kd preto + textura ausente
            if (texID == 0 && kd.r == 0.0f && kd.g == 0.0f && kd.b == 0.0f) {
                std::cerr << "[ WARN ] failed to load Material — fallback color\n";
                color = glm::vec3(0.7f);
            }
        }

        return Mesh(std::move(vertices), std::move(indices), color, texID);
    }

    void computeScale() {
        if (meshes.empty()) return;

        glm::vec3 min(FLT_MAX), max(-FLT_MAX);
        for (const auto& m : meshes) {
            for (const auto& v : m.vertices) {
                min = glm::min(min, v.Position);
                max = glm::max(max, v.Position);
            }
        }

        center = (min + max) * 0.5f;

        float maxDim = std::fmaxf(std::fmaxf(max.x - min.x, max.y - min.y), max.z - min.z);
        if (maxDim > 0.0001f)
            scale = 5.0f / maxDim; // 5 unidades dentro da grid de 10
    }

};

