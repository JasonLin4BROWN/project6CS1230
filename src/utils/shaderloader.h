#pragma once

#include <GL/glew.h>
#include <QFile>
#include <QString>
#include <QTextStream>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// [From CS1230 labs] ShaderLoader (lab stencil): compile + link + error log.
// Loads, compiles and links a vertex + fragment shader pair.
// Paths can be Qt resource paths (":/resources/shaders/x.vert") or normal files.
class ShaderLoader {
public:
    static GLuint createShaderProgram(const char *vertexPath, const char *fragmentPath) {
        GLuint vs = compile(GL_VERTEX_SHADER, vertexPath);
        GLuint fs = compile(GL_FRAGMENT_SHADER, fragmentPath);

        GLuint program = glCreateProgram();
        glAttachShader(program, vs);
        glAttachShader(program, fs);
        glLinkProgram(program);

        GLint ok = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint len = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &len);
            std::vector<char> log(std::max(len, 1));
            glGetProgramInfoLog(program, len, nullptr, log.data());
            std::cerr << "[ShaderLoader] link error (" << vertexPath << ", " << fragmentPath
                      << "):\n" << log.data() << std::endl;
            throw std::runtime_error("Shader link failed");
        }

        glDetachShader(program, vs);
        glDetachShader(program, fs);
        glDeleteShader(vs);
        glDeleteShader(fs);
        return program;
    }

private:
    static std::string readFile(const char *path) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            std::cerr << "[ShaderLoader] could not open " << path << std::endl;
            throw std::runtime_error("Shader file missing");
        }
        QTextStream stream(&file);
        return stream.readAll().toStdString();
    }

    static GLuint compile(GLenum type, const char *path) {
        std::string src = readFile(path);
        const char *csrc = src.c_str();

        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &csrc, nullptr);
        glCompileShader(shader);

        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            GLint len = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
            std::vector<char> log(std::max(len, 1));
            glGetShaderInfoLog(shader, len, nullptr, log.data());
            std::cerr << "[ShaderLoader] compile error in " << path << ":\n" << log.data() << std::endl;
            throw std::runtime_error("Shader compile failed");
        }
        return shader;
    }
};
