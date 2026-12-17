#pragma once
// ZERO C++ OpenGL backend - single header, requires GLFW, GLEW and OpenGL.

#ifndef GLEW_STATIC
#define GLEW_STATIC
#endif
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cstring>
#include <string>

#define MAKE_RGB(r,g,b) (((r)) | ((g)<<8) | ((b)<<16))
#define MAKE_RGBA(r,g,b,a) (((r)) | ((g)<<8) | ((b)<<16) | ((a)<<24))

enum Zero_Event_Types {
  RESIZE = 1,
  KEY_DOWN,
  KEY_UP,
  MOUSE_DOWN,
  MOUSE_UP,
  MOUSE_MOVE,
  MOUSE_ENTER,
  MOUSE_LEAVE
};

enum Zero_Key_Modifiers {
  SHIFT = 1,
  CONTROL = 2,
  ALT = 4,
  SUPER = 8
};

enum Zero_Mouse_Buttons {
  MOUSE_LEFT = 0,
  MOUSE_RIGHT = 1,
  MOUSE_MIDDLE = 2
};

typedef void(*Zero_Handler_Func)(int type, int param1, int param2);

inline GLFWwindow *zero_open(const char *title, int w, int h, int d, int s);
inline int zero_update(const void *fb, const void *pal = nullptr);
inline void zero_events(Zero_Handler_Func handler);
inline void zero_close();

namespace zero_gl_detail {

struct State {
  GLuint fb_texture = 0;
  GLuint pal_texture = 0;
  GLuint vertexbuffer = 0;
  GLuint program = 0;
  GLFWwindow *window = nullptr;
  int width = 1;
  int height = 1;
  int depth = 3;
  int scale = 1;
  bool has_palette = false;
  Zero_Handler_Func handler = nullptr;
};

inline State& state() {
  static State s;
  return s;
}

inline GLuint compile_shader(GLenum type, const char *source) {
  auto& st = state();
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &source, nullptr);
  glCompileShader(shader);
  GLint result = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
  (void)result;
  return shader;
}

inline GLuint init_shaders(int depth) {
  auto& st = state();
  const char *vs_source =
    "#version 400\n"
    "layout(location = 0) in vec2 inPos;\n"
    "void main() {\n"
    "  gl_Position = vec4(inPos, 0.0, 1.0);\n"
    "}\n";
  const char *fs_rgba =
    "#version 400\n"
    "uniform sampler2D texture;\n"
    "uniform vec2 size;\n"
    "out vec4 outColor;\n"
    "void main() {\n"
    "  vec2 uv = gl_FragCoord.xy / size;\n"
    "  uv.y = 1.0 - uv.y;\n"
    "  outColor = texture2D(texture, uv);\n"
    "}\n";
  const char *fs_indexed =
    "#version 400\n"
    "uniform sampler2D texture;\n"
    "uniform sampler1D palette;\n"
    "uniform vec2 size;\n"
    "out vec4 outColor;\n"
    "void main() {\n"
    "  vec2 uv = gl_FragCoord.xy / size;\n"
    "  uv.y = 1.0 - uv.y;\n"
    "  outColor = texture1D(palette, texture2D(texture, uv).r);\n"
    "}\n";
  GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_source);
  GLuint fs = compile_shader(GL_FRAGMENT_SHADER, depth == 1 ? fs_indexed : fs_rgba);
  GLuint program = glCreateProgram();
  glAttachShader(program, vs);
  glAttachShader(program, fs);
  glLinkProgram(program);
  glUseProgram(program);
  glDetachShader(program, vs);
  glDetachShader(program, fs);
  glDeleteShader(vs);
  glDeleteShader(fs);
  st.program = program;
  return program;
}

inline void keyboard_cb(GLFWwindow *, int key, int scancode, int action, int mods) {
  (void)scancode;
  auto& st = state();
  if (!st.handler) return;
  st.handler(action == GLFW_RELEASE ? KEY_UP : KEY_DOWN, key, mods);
}

inline void cursor_cb(GLFWwindow *, double x, double y) {
  auto& st = state();
  if (!st.handler) return;
  int s = st.scale > 0 ? st.scale : 1;
  st.handler(MOUSE_MOVE, (int)(x / s), (int)(y / s));
}

inline void enter_cb(GLFWwindow *, int entered) {
  auto& st = state();
  if (!st.handler) return;
  st.handler(entered ? MOUSE_ENTER : MOUSE_LEAVE, 0, 0);
}

inline void button_cb(GLFWwindow *, int button, int action, int mods) {
  auto& st = state();
  if (!st.handler) return;
  st.handler(action == GLFW_PRESS ? MOUSE_DOWN : MOUSE_UP, button, mods);
}

} // namespace zero_gl_detail

inline GLFWwindow *zero_open(const char *title, int w, int h, int d, int s) {
  auto& st = zero_gl_detail::state();
  if (st.window) zero_close();

  st.width = w > 0 ? w : 1;
  st.height = h > 0 ? h : 1;
  st.depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  st.scale = s > 1 ? s : 1;
  st.has_palette = false;

  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

  st.window = glfwCreateWindow(st.width * st.scale, st.height * st.scale,
    title, nullptr, nullptr);
  if (!st.window) return nullptr;

  const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
  glfwSetWindowPos(st.window,
    mode->width / 2 - (st.width * st.scale) / 2,
    mode->height / 2 - (st.height * st.scale) / 2);
  glfwSetCursorPos(st.window, st.width * st.scale / 2, st.height * st.scale / 2);
  glfwMakeContextCurrent(st.window);

  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) return nullptr;

  GLuint program = zero_gl_detail::init_shaders(st.depth);
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

  GLuint vao = 0;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  static const GLfloat vertices[] = {
    -1.0f, -1.0f, 0.0f,
     1.0f, -1.0f, 0.0f,
     0.0f,  1.0f, 0.0f
  };
  glGenBuffers(1, &st.vertexbuffer);
  glBindBuffer(GL_ARRAY_BUFFER, st.vertexbuffer);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glDisable(GL_DEPTH_TEST);

  glGenTextures(1, &st.fb_texture);
  glBindTexture(GL_TEXTURE_2D, st.fb_texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

  GLint sizeLoc = glGetUniformLocation(program, "size");
  glUniform2f(sizeLoc, (GLfloat)(st.width * st.scale), (GLfloat)(st.height * st.scale));
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, st.fb_texture);
  glUniform1i(glGetUniformLocation(program, "texture"), 0);

  if (st.depth == 1) {
    glGenTextures(1, &st.pal_texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_1D, st.pal_texture);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glUniform1i(glGetUniformLocation(program, "palette"), 1);
  }
  return st.window;
}

inline int zero_update(const void *fb, const void *pal) {
  auto& st = zero_gl_detail::state();
  if (!st.window) return 0;
  if (st.depth == 1) {
    if (pal) st.has_palette = true;
    if (!st.has_palette) return 0;
  }

  glClear(GL_COLOR_BUFFER_BIT);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, st.fb_texture);
  if (st.depth == 1) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, st.width, st.height, 0,
      GL_RED, GL_UNSIGNED_BYTE, fb);
  } else if (st.depth == 3) {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, st.width, st.height, 0,
      GL_RGB, GL_UNSIGNED_BYTE, fb);
  } else {
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, st.width, st.height, 0,
      GL_RGBA, GL_UNSIGNED_BYTE, fb);
  }

  if (st.depth == 1 && pal) {
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_1D, st.pal_texture);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGB, 256, 0,
      GL_RGB, GL_UNSIGNED_BYTE, pal);
  }

  glEnableVertexAttribArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, st.vertexbuffer);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glDisableVertexAttribArray(0);

  glfwSwapBuffers(st.window);
  glfwPollEvents();
  return 1;
}

inline void zero_events(Zero_Handler_Func handler) {
  auto& st = zero_gl_detail::state();
  st.handler = handler;
  if (handler && st.window) {
    glfwSetKeyCallback(st.window, zero_gl_detail::keyboard_cb);
    glfwSetCursorPosCallback(st.window, zero_gl_detail::cursor_cb);
    glfwSetCursorEnterCallback(st.window, zero_gl_detail::enter_cb);
    glfwSetMouseButtonCallback(st.window, zero_gl_detail::button_cb);
  }
}

inline void zero_close() {
  auto& st = zero_gl_detail::state();
  if (st.window) {
    if (st.fb_texture) {
      glDeleteTextures(1, &st.fb_texture);
      st.fb_texture = 0;
    }
    if (st.pal_texture) {
      glDeleteTextures(1, &st.pal_texture);
      st.pal_texture = 0;
    }
    if (st.vertexbuffer) {
      glDeleteBuffers(1, &st.vertexbuffer);
      st.vertexbuffer = 0;
    }
    if (st.program) {
      glDeleteProgram(st.program);
      st.program = 0;
    }
    glfwDestroyWindow(st.window);
    st.window = nullptr;
  }
  glfwTerminate();
  st.handler = nullptr;
  st.has_palette = false;
}
