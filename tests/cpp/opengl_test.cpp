#include "test_util.h"
#include "../../src/cpp/opengl/zero.hpp"
#include <string.h>

GLboolean glewExperimental = 0;

static struct {
  int tex2d_calls;
  GLint tex2d_internal, tex2d_format, tex2d_width, tex2d_height;
  const void *tex2d_pixels;
  GLenum tex2d_active_texture;
  int tex1d_calls;
  GLint tex1d_internal, tex1d_format, tex1d_width;
  const void *tex1d_pixels;
  GLenum tex1d_active_texture;
  GLenum active_texture;
  int draw_calls;
  int swap_calls;
  int poll_calls;
  GLint texture_unit;
  GLint palette_unit;
} gl;

static struct {
  int init_calls;
  int create_calls;
  int create_width, create_height;
  int destroy_calls;
  int terminate_calls;
  int window_pos_calls;
  int cursor_pos_calls;
  GLFWkeyfun key_cb;
  GLFWcursorposfun cursor_cb;
  GLFWcursorenterfun enter_cb;
  GLFWmousebuttonfun button_cb;
} fw;

static GLFWwindow window_stub;
static GLFWmonitor monitor_stub;
static GLFWvidmode video_mode = { 1920, 1080 };

static void reset_mock(void) {
  memset(&gl, 0, sizeof(gl));
  memset(&fw, 0, sizeof(fw));
}

GLenum glewInit(void) { return GLEW_OK; }
GLuint glCreateShader(GLenum type) { return type == GL_VERTEX_SHADER ? 1 : 2; }
void glShaderSource(GLuint shader, GLsizei count, const GLchar *const *string, const GLint *length) {
  (void)shader; (void)count; (void)string; (void)length;
}
void glCompileShader(GLuint shader) { (void)shader; }
void glGetShaderiv(GLuint shader, GLenum pname, GLint *params) {
  (void)shader;
  if (pname == GL_COMPILE_STATUS) *params = 1;
  else if (pname == GL_INFO_LOG_LENGTH) *params = 0;
  else *params = 0;
}
GLuint glCreateProgram(void) { return 77; }
void glAttachShader(GLuint program, GLuint shader) { (void)program; (void)shader; }
void glLinkProgram(GLuint program) { (void)program; }
void glUseProgram(GLuint program) { (void)program; }
void glDetachShader(GLuint program, GLuint shader) { (void)program; (void)shader; }
void glDeleteShader(GLuint shader) { (void)shader; }
void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { (void)r; (void)g; (void)b; (void)a; }
void glClear(GLbitfield mask) { (void)mask; }
void glGenVertexArrays(GLsizei n, GLuint *arrays) { (void)n; *arrays = 1; }
void glBindVertexArray(GLuint array) { (void)array; }
void glGenBuffers(GLsizei n, GLuint *buffers) { (void)n; *buffers = 1; }
void glBindBuffer(GLenum target, GLuint buffer) { (void)target; (void)buffer; }
void glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage) {
  (void)target; (void)size; (void)data; (void)usage;
}
void glPixelStorei(GLenum pname, GLint param) { (void)pname; (void)param; }
void glDisable(GLenum cap) { (void)cap; }
void glEnable(GLenum cap) { (void)cap; }
void glGenTextures(GLsizei n, GLuint *textures) { (void)n; *textures = 1; }
void glDeleteTextures(GLsizei n, const GLuint *textures) { (void)n; (void)textures; }
void glDeleteBuffers(GLsizei n, const GLuint *buffers) { (void)n; (void)buffers; }
void glDeleteProgram(GLuint program) { (void)program; }
void glBindTexture(GLenum target, GLuint texture) { (void)target; (void)texture; }
void glActiveTexture(GLenum texture) { gl.active_texture = texture; }
void glTexParameteri(GLenum target, GLenum pname, GLint param) {
  (void)target; (void)pname; (void)param;
}
GLint glGetUniformLocation(GLuint program, const GLchar *name) {
  (void)program;
  if (strcmp(name, "size") == 0) return 1;
  if (strcmp(name, "texture") == 0) return 2;
  if (strcmp(name, "palette") == 0) return 3;
  return -1;
}
void glUniform1i(GLint location, GLint v0) {
  if (location == 2) gl.texture_unit = v0;
  if (location == 3) gl.palette_unit = v0;
}
void glUniform2f(GLint location, GLfloat v0, GLfloat v1) {
  (void)location; (void)v0; (void)v1;
}
void glTexImage2D(GLenum target, GLint level, GLint internalformat,
                  GLsizei width, GLsizei height, GLint border,
                  GLenum format, GLenum type, const void *pixels) {
  (void)target; (void)level; (void)border; (void)type;
  gl.tex2d_calls++;
  gl.tex2d_internal = internalformat;
  gl.tex2d_format = (GLint)format;
  gl.tex2d_width = width;
  gl.tex2d_height = height;
  gl.tex2d_pixels = pixels;
  gl.tex2d_active_texture = gl.active_texture;
}
void glTexImage1D(GLenum target, GLint level, GLint internalformat,
                  GLsizei width, GLint border,
                  GLenum format, GLenum type, const void *pixels) {
  (void)target; (void)level; (void)border; (void)type;
  gl.tex1d_calls++;
  gl.tex1d_internal = internalformat;
  gl.tex1d_format = (GLint)format;
  gl.tex1d_width = width;
  gl.tex1d_pixels = pixels;
  gl.tex1d_active_texture = gl.active_texture;
}
void glEnableVertexAttribArray(GLuint index) { (void)index; }
void glVertexAttribPointer(GLuint index, GLint size, GLenum type,
                           GLboolean normalized, GLsizei stride, const void *pointer) {
  (void)index; (void)size; (void)type; (void)normalized; (void)stride; (void)pointer;
}
void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
  (void)mode; (void)first; (void)count;
  gl.draw_calls++;
}
void glDisableVertexAttribArray(GLuint index) { (void)index; }

int glfwInit(void) { fw.init_calls++; return 1; }
void glfwWindowHint(int hint, int value) { (void)hint; (void)value; }
GLFWwindow *glfwCreateWindow(int width, int height, const char *title,
                             GLFWmonitor *monitor, GLFWwindow *share) {
  (void)title; (void)monitor; (void)share;
  fw.create_calls++;
  fw.create_width = width;
  fw.create_height = height;
  return (GLFWwindow *)&window_stub;
}
GLFWmonitor *glfwGetPrimaryMonitor(void) { return &monitor_stub; }
const GLFWvidmode *glfwGetVideoMode(GLFWmonitor *monitor) {
  (void)monitor; return &video_mode;
}
void glfwSetWindowPos(GLFWwindow *window, int xpos, int ypos) {
  (void)window; (void)xpos; (void)ypos; fw.window_pos_calls++;
}
void glfwSetCursorPos(GLFWwindow *window, double xpos, double ypos) {
  (void)window; (void)xpos; (void)ypos; fw.cursor_pos_calls++;
}
void glfwMakeContextCurrent(GLFWwindow *window) { (void)window; }
void glfwSwapBuffers(GLFWwindow *window) { (void)window; gl.swap_calls++; }
void glfwPollEvents(void) { gl.poll_calls++; }
void glfwDestroyWindow(GLFWwindow *window) { (void)window; fw.destroy_calls++; }
void glfwTerminate(void) { fw.terminate_calls++; }
void glfwSetKeyCallback(GLFWwindow *window, GLFWkeyfun callback) {
  (void)window; fw.key_cb = callback;
}
void glfwSetCursorPosCallback(GLFWwindow *window, GLFWcursorposfun callback) {
  (void)window; fw.cursor_cb = callback;
}
void glfwSetCursorEnterCallback(GLFWwindow *window, GLFWcursorenterfun callback) {
  (void)window; fw.enter_cb = callback;
}
void glfwSetMouseButtonCallback(GLFWwindow *window, GLFWmousebuttonfun callback) {
  (void)window; fw.button_cb = callback;
}

typedef struct {
  int type;
  int p1;
  int p2;
} RecordedEvent;

static RecordedEvent events[16];
static int event_count = 0;

static void handler(int type, int param1, int param2) {
  if (event_count < 16) {
    events[event_count].type = type;
    events[event_count].p1 = param1;
    events[event_count].p2 = param2;
    event_count++;
  }
}

int main(void) {
  // ---- RGBA rendering + scale 2 + events ----
  reset_mock();
  event_count = 0;
  GLFWwindow *win = zero_open("gl_rgba", 2, 2, 4, 2);
  CHECK(win != 0);
  CHECK(fw.init_calls == 1 && fw.create_calls == 1);
  CHECK(fw.create_width == 4 && fw.create_height == 4);
  CHECK(gl.texture_unit == 0);

  unsigned char fb[2 * 2 * 4];
  for (int i = 0; i < 16; i++) fb[i] = (unsigned char)(i * 10);
  CHECK(zero_update(fb, NULL) == 1);
  CHECK(gl.tex2d_calls == 1);
  CHECK(gl.tex2d_internal == GL_RGBA);
  CHECK(gl.tex2d_format == GL_RGBA);
  CHECK(gl.tex2d_width == 2 && gl.tex2d_height == 2);
  CHECK(gl.tex2d_pixels == fb);
  CHECK(gl.tex2d_active_texture == GL_TEXTURE0);
  CHECK(gl.draw_calls == 1);
  CHECK(gl.swap_calls == 1 && gl.poll_calls == 1);

  zero_events(handler);
  CHECK(fw.key_cb != 0 && fw.cursor_cb != 0 && fw.enter_cb != 0 && fw.button_cb != 0);
  fw.key_cb((GLFWwindow *)&window_stub, 87, 13, GLFW_PRESS, 1);
  fw.key_cb((GLFWwindow *)&window_stub, 88, 14, GLFW_RELEASE, 0);
  fw.cursor_cb((GLFWwindow *)&window_stub, 10, 6);
  fw.enter_cb((GLFWwindow *)&window_stub, 1);
  fw.enter_cb((GLFWwindow *)&window_stub, 0);
  fw.button_cb((GLFWwindow *)&window_stub, 0, GLFW_PRESS, 2);
  fw.button_cb((GLFWwindow *)&window_stub, 2, GLFW_RELEASE, 0);
  CHECK(event_count == 7);
  if (event_count == 7) {
    CHECK(events[0].type == KEY_DOWN && events[0].p1 == 87 && events[0].p2 == 1);
    CHECK(events[1].type == KEY_UP && events[1].p1 == 88 && events[1].p2 == 0);
    CHECK(events[2].type == MOUSE_MOVE && events[2].p1 == 5 && events[2].p2 == 3);
    CHECK(events[3].type == MOUSE_ENTER && events[3].p1 == 0 && events[3].p2 == 0);
    CHECK(events[4].type == MOUSE_LEAVE && events[4].p1 == 0 && events[4].p2 == 0);
    CHECK(events[5].type == MOUSE_DOWN && events[5].p1 == 0 && events[5].p2 == 2);
    CHECK(events[6].type == MOUSE_UP && events[6].p1 == 2 && events[6].p2 == 0);
  }
  zero_events(NULL);
  fw.key_cb((GLFWwindow *)&window_stub, 99, 99, GLFW_PRESS, 0);
  CHECK(event_count == 7);
  zero_close();
  CHECK(fw.destroy_calls == 1 && fw.terminate_calls == 1);

  // ---- Indexed rendering and palette reuse ----
  reset_mock();
  win = zero_open("gl_idx", 2, 2, 1, 1);
  CHECK(win != 0);
  CHECK(fw.create_width == 2 && fw.create_height == 2);
  CHECK(gl.palette_unit == 1);
  unsigned char fb_idx[4] = { 0, 1, 2, 3 };
  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255;
  pal[1 * 3 + 1] = 255;
  pal[2 * 3 + 2] = 255;
  CHECK(zero_update(fb_idx, pal) == 1);
  CHECK(gl.tex2d_calls == 1);
  CHECK(gl.tex2d_internal == GL_RED && gl.tex2d_format == GL_RED);
  CHECK(gl.tex2d_pixels == fb_idx);
  CHECK(gl.tex2d_active_texture == GL_TEXTURE0);
  CHECK(gl.tex1d_calls == 1);
  CHECK(gl.tex1d_internal == GL_RGB && gl.tex1d_format == GL_RGB);
  CHECK(gl.tex1d_width == 256);
  CHECK(gl.tex1d_pixels == pal);
  CHECK(gl.tex1d_active_texture == GL_TEXTURE1);
  CHECK(zero_update(fb_idx, NULL) == 1);
  CHECK(gl.tex2d_calls == 2);
  CHECK(gl.tex1d_calls == 1);
  CHECK(gl.draw_calls == 2);
  zero_close();

  // Indexed without a palette must fail cleanly.
  reset_mock();
  win = zero_open("gl_idx_guard", 2, 2, 1, 1);
  CHECK(win != 0);
  CHECK(zero_update(fb_idx, NULL) == 0);
  CHECK(gl.tex2d_calls == 0);
  CHECK(gl.draw_calls == 0);
  zero_close();

  // ---- RGB depth 3 ----
  reset_mock();
  win = zero_open("gl_rgb", 2, 2, 3, 1);
  CHECK(win != 0);
  unsigned char fb_rgb[2 * 2 * 3];
  for (int i = 0; i < 12; i++) fb_rgb[i] = (unsigned char)(i * 20);
  CHECK(zero_update(fb_rgb, NULL) == 1);
  CHECK(gl.tex2d_calls == 1);
  CHECK(gl.tex2d_internal == GL_RGB && gl.tex2d_format == GL_RGB);
  CHECK(gl.tex2d_width == 2 && gl.tex2d_height == 2);
  CHECK(gl.tex2d_pixels == fb_rgb);
  CHECK(gl.draw_calls == 1);
  zero_close();

  TEST_SUMMARY("linuxgl");
}
