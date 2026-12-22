#include "Shader.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
GLuint compile(GLenum stage, const char* path)
{
    std::ifstream file(path);
    std::ostringstream contents;
    if (!file || !(contents << file.rdbuf())) {
        throw std::runtime_error(std::string("Cannot read shader: ") + path);
    }
    const std::string source = contents.str();
    const char* text = source.c_str();
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint size = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &size);
        std::string log(size, '\0');
        glGetShaderInfoLog(shader, size, nullptr, log.data());
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Compilation failed: ") + path + "\n" + log);
    }
    return shader;
}
} // namespace

Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
    program = glCreateProgram();
    try {
        for (GLenum stage : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER}) {
            GLuint shader = compile(stage, stage == GL_VERTEX_SHADER ? vertexPath : fragmentPath);
            glAttachShader(program, shader);
            glDeleteShader(shader); // The program retains the attached stage.
        }
        glLinkProgram(program);
        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint size = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &size);
            std::string log(size, '\0');
            glGetProgramInfoLog(program, size, nullptr, log.data());
            throw std::runtime_error(std::string("Link failed: ") + vertexPath + " + " +
                                     fragmentPath + "\n" + log);
        }
    } catch (...) {
        glDeleteProgram(program);
        throw;
    }
}

Shader::~Shader()
{
    glDeleteProgram(program);
}

GLint Shader::location(const char* name) const
{
    GLint index = glGetUniformLocation(program, name);
    if (index < 0) {
        throw std::runtime_error(std::string("Missing active uniform: ") + name);
    }
    return index;
}

void Shader::set(const char* name, int value) const
{
    glUniform1i(location(name), value);
}

void Shader::set(const char* name, float value) const
{
    glUniform1f(location(name), value);
}

void Shader::set(const char* name, const glm::vec3& value) const
{
    glUniform3fv(location(name), 1, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::mat4& value) const
{
    glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value));
}
