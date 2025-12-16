// Minimal local GLEW-compatible header for loading required GL functions
#ifndef LOCAL_GLEW_H
#define LOCAL_GLEW_H

#include <GL/gl.h>
#include <cstddef> // ptrdiff_t

#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif

typedef unsigned int GLenum;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

// Minimal API
extern "C" {
    GLenum glewInit();
    const char* glewGetErrorString(GLenum err);
}

// Basic shader-related constants
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
#endif

// GLEW return values
#ifndef GLEW_OK
#define GLEW_OK 0
#endif

// Declarations for functions provided by compatibility loader
extern "C" {
    unsigned int APIENTRY glCreateShader(GLenum type);
    void APIENTRY glShaderSource(unsigned int shader, int count, const char* const* string, const int* length);
    void APIENTRY glCompileShader(unsigned int shader);
    void APIENTRY glGetShaderiv(unsigned int shader, GLenum pname, int* params);
    void APIENTRY glGetShaderInfoLog(unsigned int shader, int maxLength, int* length, char* infoLog);

    unsigned int APIENTRY glCreateProgram();
    void APIENTRY glAttachShader(unsigned int program, unsigned int shader);
    void APIENTRY glLinkProgram(unsigned int program);
    void APIENTRY glDeleteProgram(unsigned int program);
    void APIENTRY glGetProgramiv(unsigned int program, GLenum pname, int* params);
    void APIENTRY glGetProgramInfoLog(unsigned int program, int maxLength, int* length, char* infoLog);
    void APIENTRY glDeleteShader(unsigned int shader);

    void APIENTRY glUseProgram(unsigned int program);
    int  APIENTRY glGetUniformLocation(unsigned int program, const char* name);
    void APIENTRY glUniform1i(int location, int v0);
    void APIENTRY glUniform1f(int location, float v0);
    void APIENTRY glUniform3f(int location, float v0, float v1, float v2);
    void APIENTRY glUniformMatrix4fv(int location, int count, unsigned char transpose, const float* value);
    void APIENTRY glActiveTexture(GLenum texture);

    // VAO / VBO helpers
    void APIENTRY glGenVertexArrays(int n, unsigned int* arrays);
    void APIENTRY glBindVertexArray(unsigned int array);
    void APIENTRY glDeleteVertexArrays(int n, const unsigned int* arrays);
    void APIENTRY glGenBuffers(int n, unsigned int* buffers);
    void APIENTRY glBindBuffer(GLenum target, unsigned int buffer);
    void APIENTRY glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
    void APIENTRY glDeleteBuffers(int n, const unsigned int* buffers);
    void APIENTRY glVertexAttribPointer(unsigned int index, int size, GLenum type, unsigned char normalized, int stride, const void* pointer);
    void APIENTRY glEnableVertexAttribArray(unsigned int index);
    void APIENTRY glDisableVertexAttribArray(unsigned int index);
}

#endif // LOCAL_GLEW_H
