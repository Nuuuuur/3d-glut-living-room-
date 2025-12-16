#include "GL/glew.h"
#include <windows.h>
#include <iostream>

// Typedefs for functions we need
typedef unsigned int GLuint;
typedef int GLint;
typedef unsigned int GLenum;
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef unsigned char GLboolean;
typedef int GLsizei;

// Function pointer typedefs
typedef GLuint (APIENTRY *PFNGLCREATESHADERPROC)(GLenum);
typedef void (APIENTRY *PFNGLSHADERSOURCEPROC)(GLuint, GLsizei, const GLchar* const*, const GLint*);
typedef void (APIENTRY *PFNGLCOMPILESHADERPROC)(GLuint);
typedef void (APIENTRY *PFNGLGETSHADERIVPROC)(GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFNGLGETSHADERINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef GLuint (APIENTRY *PFNGLCREATEPROGRAMPROC)();
typedef void (APIENTRY *PFNGLATTACHSHADERPROC)(GLuint, GLuint);
typedef void (APIENTRY *PFNGLLINKPROGRAMPROC)(GLuint);
typedef void (APIENTRY *PFNGLDELETEPROGRAMPROC)(GLuint);
typedef void (APIENTRY *PFNGLGETPROGRAMIVPROC)(GLuint, GLenum, GLint*);
typedef void (APIENTRY *PFNGLGETPROGRAMINFOLOGPROC)(GLuint, GLsizei, GLsizei*, GLchar*);
typedef void (APIENTRY *PFNGLDELETESHADERPROC)(GLuint);
typedef void (APIENTRY *PFNGLUSEPROGRAMPROC)(GLuint);
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum);
typedef void (APIENTRY *PFNGLUNIFORM1IPROC)(GLint, GLint);
typedef void (APIENTRY *PFNGLUNIFORM1FPROC)(GLint, float);
typedef void (APIENTRY *PFNGLUNIFORM3FPROC)(GLint, float, float, float);
typedef void (APIENTRY *PFNGLUNIFORMMATRIX4FVPROC)(GLint, GLsizei, GLboolean, const float*);
typedef GLint (APIENTRY *PFNGLGETUNIFORMLOCATIONPROC)(GLuint, const GLchar*);

// VAO/VBO functions
typedef void (APIENTRY *PFNGLGENVERTEXARRAYSPROC)(GLsizei, GLuint*);
typedef void (APIENTRY *PFNGLBINDVERTEXARRAYPROC)(GLuint);
typedef void (APIENTRY *PFNGLDELETEVERTEXARRAYSPROC)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei, GLuint*);
typedef void (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum, GLuint);
typedef void (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum, GLsizeiptr, const void*, GLenum);
typedef void (APIENTRY *PFNGLDELETEBUFFERSPROC)(GLsizei, const GLuint*);
typedef void (APIENTRY *PFNGLVERTEXATTRIBPOINTERPROC)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
typedef void (APIENTRY *PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint);
typedef void (APIENTRY *PFNGLDISABLEVERTEXATTRIBARRAYPROC)(GLuint);

// Pointers
static PFNGLCREATESHADERPROC pglCreateShader = nullptr;
static PFNGLSHADERSOURCEPROC pglShaderSource = nullptr;
static PFNGLCOMPILESHADERPROC pglCompileShader = nullptr;
static PFNGLGETSHADERIVPROC pglGetShaderiv = nullptr;
static PFNGLGETSHADERINFOLOGPROC pglGetShaderInfoLog = nullptr;
static PFNGLCREATEPROGRAMPROC pglCreateProgram = nullptr;
static PFNGLATTACHSHADERPROC pglAttachShader = nullptr;
static PFNGLLINKPROGRAMPROC pglLinkProgram = nullptr;
static PFNGLDELETEPROGRAMPROC pglDeleteProgram = nullptr;
static PFNGLGETPROGRAMIVPROC pglGetProgramiv = nullptr;
static PFNGLGETPROGRAMINFOLOGPROC pglGetProgramInfoLog = nullptr;
static PFNGLDELETESHADERPROC pglDeleteShader = nullptr;
static PFNGLUSEPROGRAMPROC pglUseProgram = nullptr;
static PFNGLACTIVETEXTUREPROC pglActiveTexture = nullptr;
static PFNGLUNIFORM1IPROC pglUniform1i = nullptr;
static PFNGLUNIFORM1FPROC pglUniform1f = nullptr;
static PFNGLUNIFORM3FPROC pglUniform3f = nullptr;
static PFNGLUNIFORMMATRIX4FVPROC pglUniformMatrix4fv = nullptr;
static PFNGLGETUNIFORMLOCATIONPROC pglGetUniformLocation = nullptr;

static PFNGLGENVERTEXARRAYSPROC pglGenVertexArrays = nullptr;
static PFNGLBINDVERTEXARRAYPROC pglBindVertexArray = nullptr;
static PFNGLDELETEVERTEXARRAYSPROC pglDeleteVertexArrays = nullptr;
static PFNGLGENBUFFERSPROC pglGenBuffers = nullptr;
static PFNGLBINDBUFFERPROC pglBindBuffer = nullptr;
static PFNGLBUFFERDATAPROC pglBufferData = nullptr;
static PFNGLDELETEBUFFERSPROC pglDeleteBuffers = nullptr;
static PFNGLVERTEXATTRIBPOINTERPROC pglVertexAttribPointer = nullptr;
static PFNGLENABLEVERTEXATTRIBARRAYPROC pglEnableVertexAttribArray = nullptr;
static PFNGLDISABLEVERTEXATTRIBARRAYPROC pglDisableVertexAttribArray = nullptr;

// Simple wrappers so existing code can call glCreateShader etc.
extern "C" GLuint APIENTRY glCreateShader(GLenum t) { return pglCreateShader ? pglCreateShader(t) : 0; }
extern "C" void APIENTRY glShaderSource(GLuint s, GLsizei n, const GLchar* const* src, const GLint* len) { if(pglShaderSource) pglShaderSource(s,n,src,len); }
extern "C" void APIENTRY glCompileShader(GLuint s) { if(pglCompileShader) pglCompileShader(s); }
extern "C" void APIENTRY glGetShaderiv(GLuint s, GLenum p, GLint* v) { if(pglGetShaderiv) pglGetShaderiv(s,p,v); }
extern "C" void APIENTRY glGetShaderInfoLog(GLuint s, GLsizei b, GLsizei* l, GLchar* i) { if(pglGetShaderInfoLog) pglGetShaderInfoLog(s,b,l,i); }
extern "C" GLuint APIENTRY glCreateProgram() { return pglCreateProgram ? pglCreateProgram() : 0; }
extern "C" void APIENTRY glAttachShader(GLuint p, GLuint s) { if(pglAttachShader) pglAttachShader(p,s); }
extern "C" void APIENTRY glLinkProgram(GLuint p) { if(pglLinkProgram) pglLinkProgram(p); }
extern "C" void APIENTRY glDeleteProgram(GLuint p) { if(pglDeleteProgram) pglDeleteProgram(p); }
extern "C" void APIENTRY glGetProgramiv(GLuint p, GLenum q, GLint* v) { if(pglGetProgramiv) pglGetProgramiv(p,q,v); }
extern "C" void APIENTRY glGetProgramInfoLog(GLuint p, GLsizei b, GLsizei* l, GLchar* i) { if(pglGetProgramInfoLog) pglGetProgramInfoLog(p,b,l,i); }
extern "C" void APIENTRY glDeleteShader(GLuint s) { if(pglDeleteShader) pglDeleteShader(s); }
extern "C" void APIENTRY glUseProgram(GLuint p) { if(pglUseProgram) pglUseProgram(p); }
extern "C" void APIENTRY glActiveTexture(GLenum tex) { if(pglActiveTexture) pglActiveTexture(tex); }
extern "C" void APIENTRY glUniform1i(GLint l, GLint v) { if(pglUniform1i) pglUniform1i(l,v); }
extern "C" void APIENTRY glUniform1f(GLint l, float v) { if(pglUniform1f) pglUniform1f(l,v); }
extern "C" void APIENTRY glUniform3f(GLint l, float a, float b, float c) { if(pglUniform3f) pglUniform3f(l,a,b,c); }
extern "C" void APIENTRY glUniformMatrix4fv(GLint l, GLsizei cnt, GLboolean t, const float* m) { if(pglUniformMatrix4fv) pglUniformMatrix4fv(l,cnt,t,m); }
extern "C" GLint APIENTRY glGetUniformLocation(GLuint p, const GLchar* name) { return pglGetUniformLocation ? pglGetUniformLocation(p, name) : -1; }

extern "C" void APIENTRY glGenVertexArrays(GLsizei n, GLuint* arrays) { if(pglGenVertexArrays) pglGenVertexArrays(n, arrays); }
extern "C" void APIENTRY glBindVertexArray(GLuint array) { if(pglBindVertexArray) pglBindVertexArray(array); }
extern "C" void APIENTRY glDeleteVertexArrays(GLsizei n, const GLuint* arrays) { if(pglDeleteVertexArrays) pglDeleteVertexArrays(n, arrays); }
extern "C" void APIENTRY glGenBuffers(GLsizei n, GLuint* buffers) { if(pglGenBuffers) pglGenBuffers(n, buffers); }
extern "C" void APIENTRY glBindBuffer(GLenum target, GLuint buffer) { if(pglBindBuffer) pglBindBuffer(target, buffer); }
extern "C" void APIENTRY glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) { if(pglBufferData) pglBufferData(target, size, data, usage); }
extern "C" void APIENTRY glDeleteBuffers(GLsizei n, const GLuint* buffers) { if(pglDeleteBuffers) pglDeleteBuffers(n, buffers); }
extern "C" void APIENTRY glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer) { if(pglVertexAttribPointer) pglVertexAttribPointer(index, size, type, normalized, stride, pointer); }
extern "C" void APIENTRY glEnableVertexAttribArray(GLuint index) { if(pglEnableVertexAttribArray) pglEnableVertexAttribArray(index); }
extern "C" void APIENTRY glDisableVertexAttribArray(GLuint index) { if(pglDisableVertexAttribArray) pglDisableVertexAttribArray(index); }

// Helper to load function by name using wglGetProcAddress and fallback to GetProcAddress
static void* loadGLFunc(const char* name) {
    void* p = (void*)wglGetProcAddress(name);
    if(p == nullptr || p == (void*)0x1 || p == (void*)0x2 || p == (void*)0x3 || p == (void*)-1) {
        HMODULE h = GetModuleHandleA("opengl32.dll");
        if(h) p = (void*)GetProcAddress(h, name);
    }
    return p;
}

extern "C" GLenum glewInit() {
    // Load pointers
    pglCreateShader = (PFNGLCREATESHADERPROC)loadGLFunc("glCreateShader");
    pglShaderSource = (PFNGLSHADERSOURCEPROC)loadGLFunc("glShaderSource");
    pglCompileShader = (PFNGLCOMPILESHADERPROC)loadGLFunc("glCompileShader");
    pglGetShaderiv = (PFNGLGETSHADERIVPROC)loadGLFunc("glGetShaderiv");
    pglGetShaderInfoLog = (PFNGLGETSHADERINFOLOGPROC)loadGLFunc("glGetShaderInfoLog");
    pglCreateProgram = (PFNGLCREATEPROGRAMPROC)loadGLFunc("glCreateProgram");
    pglAttachShader = (PFNGLATTACHSHADERPROC)loadGLFunc("glAttachShader");
    pglLinkProgram = (PFNGLLINKPROGRAMPROC)loadGLFunc("glLinkProgram");
    pglDeleteProgram = (PFNGLDELETEPROGRAMPROC)loadGLFunc("glDeleteProgram");
    pglGetProgramiv = (PFNGLGETPROGRAMIVPROC)loadGLFunc("glGetProgramiv");
    pglGetProgramInfoLog = (PFNGLGETPROGRAMINFOLOGPROC)loadGLFunc("glGetProgramInfoLog");
    pglDeleteShader = (PFNGLDELETESHADERPROC)loadGLFunc("glDeleteShader");
    pglUseProgram = (PFNGLUSEPROGRAMPROC)loadGLFunc("glUseProgram");
    pglActiveTexture = (PFNGLACTIVETEXTUREPROC)loadGLFunc("glActiveTexture");
    pglUniform1i = (PFNGLUNIFORM1IPROC)loadGLFunc("glUniform1i");
    pglUniform1f = (PFNGLUNIFORM1FPROC)loadGLFunc("glUniform1f");
    pglUniform3f = (PFNGLUNIFORM3FPROC)loadGLFunc("glUniform3f");
    pglUniformMatrix4fv = (PFNGLUNIFORMMATRIX4FVPROC)loadGLFunc("glUniformMatrix4fv");
    pglGetUniformLocation = (PFNGLGETUNIFORMLOCATIONPROC)loadGLFunc("glGetUniformLocation");
    
    pglGenVertexArrays = (PFNGLGENVERTEXARRAYSPROC)loadGLFunc("glGenVertexArrays");
    pglBindVertexArray = (PFNGLBINDVERTEXARRAYPROC)loadGLFunc("glBindVertexArray");
    pglDeleteVertexArrays = (PFNGLDELETEVERTEXARRAYSPROC)loadGLFunc("glDeleteVertexArrays");
    pglGenBuffers = (PFNGLGENBUFFERSPROC)loadGLFunc("glGenBuffers");
    pglBindBuffer = (PFNGLBINDBUFFERPROC)loadGLFunc("glBindBuffer");
    pglBufferData = (PFNGLBUFFERDATAPROC)loadGLFunc("glBufferData");
    pglDeleteBuffers = (PFNGLDELETEBUFFERSPROC)loadGLFunc("glDeleteBuffers");
    pglVertexAttribPointer = (PFNGLVERTEXATTRIBPOINTERPROC)loadGLFunc("glVertexAttribPointer");
    pglEnableVertexAttribArray = (PFNGLENABLEVERTEXATTRIBARRAYPROC)loadGLFunc("glEnableVertexAttribArray");
    pglDisableVertexAttribArray = (PFNGLDISABLEVERTEXATTRIBARRAYPROC)loadGLFunc("glDisableVertexAttribArray");

    // Check critical functions
    if(!pglCreateShader || !pglShaderSource || !pglCompileShader || !pglCreateProgram) {
        return 1; // not OK
    }
    return 0; // GLEW_OK
}

extern "C" const char* glewGetErrorString(GLenum err) {
    if(err == 0) return "GLEW_OK";
    return "Unknown GLEW error";
}
