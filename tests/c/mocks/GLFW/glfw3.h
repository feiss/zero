#ifndef MOCK_GLFW3_H
#define MOCK_GLFW3_H

typedef struct GLFWwindow { int dummy; } GLFWwindow;
typedef struct GLFWmonitor { int dummy; } GLFWmonitor;

typedef struct {
  int width;
  int height;
} GLFWvidmode;

#define GLFW_CONTEXT_VERSION_MAJOR 0x00022002
#define GLFW_CONTEXT_VERSION_MINOR 0x00022003
#define GLFW_OPENGL_PROFILE 0x00022008
#define GLFW_OPENGL_CORE_PROFILE 0x00032001
#define GLFW_OPENGL_FORWARD_COMPAT 0x00022006

#define GLFW_RELEASE 0
#define GLFW_PRESS 1
#define GLFW_REPEAT 2

typedef void (*GLFWkeyfun)(GLFWwindow *, int key, int scancode, int action, int mods);
typedef void (*GLFWcursorposfun)(GLFWwindow *, double x, double y);
typedef void (*GLFWcursorenterfun)(GLFWwindow *, int entered);
typedef void (*GLFWmousebuttonfun)(GLFWwindow *, int button, int action, int mods);

int glfwInit(void);
void glfwWindowHint(int hint, int value);
GLFWwindow *glfwCreateWindow(int width, int height, const char *title,
                             GLFWmonitor *monitor, GLFWwindow *share);
GLFWmonitor *glfwGetPrimaryMonitor(void);
const GLFWvidmode *glfwGetVideoMode(GLFWmonitor *monitor);
void glfwSetWindowPos(GLFWwindow *window, int xpos, int ypos);
void glfwSetCursorPos(GLFWwindow *window, double xpos, double ypos);
void glfwMakeContextCurrent(GLFWwindow *window);
void glfwSwapBuffers(GLFWwindow *window);
void glfwPollEvents(void);
void glfwDestroyWindow(GLFWwindow *window);
void glfwTerminate(void);
void glfwSetKeyCallback(GLFWwindow *window, GLFWkeyfun callback);
void glfwSetCursorPosCallback(GLFWwindow *window, GLFWcursorposfun callback);
void glfwSetCursorEnterCallback(GLFWwindow *window, GLFWcursorenterfun callback);
void glfwSetMouseButtonCallback(GLFWwindow *window, GLFWmousebuttonfun callback);

#endif
