#pragma once

#include <glad/glad.h>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>

class Shader
{
public:
	unsigned int ID;

	// Construtor: recebe o código fonte da vertex e fragment shader como strings
	Shader(const char* vertexSource, const char* fragmentSource) {
		// Compila vertex shader
		unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(vertexShader, 1, &vertexSource, nullptr);
		glCompileShader(vertexShader);
		checkCompileErrors(vertexShader, "VERTEX");

		// Compila fragment shader
		unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(fragmentShader, 1, &fragmentSource, nullptr);
		glCompileShader(fragmentShader);
		checkCompileErrors(fragmentShader, "FRAGMENT");

		// Linka os dois em um programa
		ID = glCreateProgram();
		glAttachShader(ID, vertexShader);
		glAttachShader(ID, fragmentShader);
		glLinkProgram(ID);
		checkCompileErrors(ID, "PROGRAM");

		// Limpa as shaders compiladas 
		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
	}

	void use() const {
		glUseProgram(ID);
	}
private:
	static void checkCompileErrors(unsigned int shader, const std::string& type) {
		int success;
		char infoLog[1024];
		if (type != "PROGRAM") {
			glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
			if (!success) {
				glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
				std::cerr << "Erro compilacao shader " << type << ":\n" << infoLog << '\n';
			}
		}
		else
		{
			glGetProgramiv(shader, GL_LINK_STATUS, &success);
			if (!success) {
				glGetProgramInfoLog(shader, 1024, nullptr, infoLog);
				std::cerr << "Erro linkagem programa:\n" << infoLog << '\n';
			}
		}
	}
};

