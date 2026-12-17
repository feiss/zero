#pragma once
// ZERO C++ Vulkan backend - single header, requires GLFW and Vulkan.
// Uses a host-visible staging buffer, copies to a source image and blits to the swapchain.

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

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

inline GLFWwindow *zero_open(const char *title, int w, int h, int d, int s = 1);
inline int zero_update(const void *fb, const void *pal = nullptr);
inline void zero_events(Zero_Handler_Func handler);
inline void zero_close();

namespace zero_vk_detail {

struct State {
  GLFWwindow *window = nullptr;
  int width = 1;
  int height = 1;
  int depth = 3;
  int scale = 1;
  bool has_palette = false;
  unsigned char palette[256 * 3] = {};
  Zero_Handler_Func handler = nullptr;

  VkInstance instance = VK_NULL_HANDLE;
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  VkPhysicalDevice physical = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  uint32_t queue_family = 0;
  VkQueue queue = VK_NULL_HANDLE;
  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat swap_format = VK_FORMAT_UNDEFINED;
  VkExtent2D swap_extent = {0, 0};
  std::vector<VkImage> swap_images;
  std::vector<VkImageView> swap_views;
  std::vector<VkImageLayout> swap_layouts;

  VkImage src_image = VK_NULL_HANDLE;
  VkDeviceMemory src_memory = VK_NULL_HANDLE;
  VkImageLayout src_layout = VK_IMAGE_LAYOUT_UNDEFINED;

  VkBuffer staging = VK_NULL_HANDLE;
  VkDeviceMemory staging_memory = VK_NULL_HANDLE;
  void *staging_mapped = nullptr;

  VkCommandPool command_pool = VK_NULL_HANDLE;
  VkCommandBuffer command_buffer = VK_NULL_HANDLE;
  VkSemaphore image_available = VK_NULL_HANDLE;
  VkSemaphore render_finished = VK_NULL_HANDLE;
  VkFence in_flight = VK_NULL_HANDLE;
};

inline State& state() {
  static State s;
  return s;
}

inline uint32_t find_memory_type(VkPhysicalDevice physical, uint32_t type_filter,
                                 VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties mem_props;
  vkGetPhysicalDeviceMemoryProperties(physical, &mem_props);
  for (uint32_t i = 0; i < mem_props.memoryTypeCount; i++) {
    if ((type_filter & (1u << i)) &&
        (mem_props.memoryTypes[i].propertyFlags & properties) == properties) {
      return i;
    }
  }
  return 0;
}

inline bool create_swapchain(State& st) {
  VkSurfaceCapabilitiesKHR caps;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(st.physical, st.surface, &caps);
  uint32_t format_count = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(st.physical, st.surface, &format_count, nullptr);
  if (format_count == 0) return false;
  std::vector<VkSurfaceFormatKHR> formats(format_count);
  vkGetPhysicalDeviceSurfaceFormatsKHR(st.physical, st.surface, &format_count, formats.data());

  VkSurfaceFormatKHR chosen = formats[0];
  for (const auto& f : formats) {
    if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) {
      chosen = f;
      break;
    }
  }

  VkExtent2D extent = { (uint32_t)(st.width * st.scale), (uint32_t)(st.height * st.scale) };
  if (caps.currentExtent.width != 0xFFFFFFFFu) extent = caps.currentExtent;
  extent.width = std::max(caps.minImageExtent.width, std::min(caps.maxImageExtent.width, extent.width));
  extent.height = std::max(caps.minImageExtent.height, std::min(caps.maxImageExtent.height, extent.height));

  uint32_t image_count = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) image_count = caps.maxImageCount;

  VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  info.surface = st.surface;
  info.minImageCount = image_count;
  info.imageFormat = chosen.format;
  info.imageColorSpace = chosen.colorSpace;
  info.imageExtent = extent;
  info.imageArrayLayers = 1;
  info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  info.preTransform = caps.currentTransform;
  info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  info.clipped = VK_TRUE;
  if (vkCreateSwapchainKHR(st.device, &info, nullptr, &st.swapchain) != VK_SUCCESS) return false;

  st.swap_format = chosen.format;
  st.swap_extent = extent;
  vkGetSwapchainImagesKHR(st.device, st.swapchain, &image_count, nullptr);
  st.swap_images.resize(image_count);
  vkGetSwapchainImagesKHR(st.device, st.swapchain, &image_count, st.swap_images.data());
  st.swap_views.resize(image_count, VK_NULL_HANDLE);
  st.swap_layouts.assign(image_count, VK_IMAGE_LAYOUT_UNDEFINED);
  for (uint32_t i = 0; i < image_count; i++) {
    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = st.swap_images[i];
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = st.swap_format;
    view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view.subresourceRange.levelCount = 1;
    view.subresourceRange.layerCount = 1;
    if (vkCreateImageView(st.device, &view, nullptr, &st.swap_views[i]) != VK_SUCCESS) return false;
  }
  return true;
}

inline bool create_resources(State& st) {
  uint32_t w = (uint32_t)st.width;
  uint32_t h = (uint32_t)st.height;
  uint32_t bytes = w * h * 4;

  VkImageCreateInfo image_info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  image_info.imageType = VK_IMAGE_TYPE_2D;
  image_info.format = VK_FORMAT_R8G8B8A8_UNORM;
  image_info.extent = {w, h, 1};
  image_info.mipLevels = 1;
  image_info.arrayLayers = 1;
  image_info.samples = VK_SAMPLE_COUNT_1_BIT;
  image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
  image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  if (vkCreateImage(st.device, &image_info, nullptr, &st.src_image) != VK_SUCCESS) return false;

  VkMemoryRequirements img_req;
  vkGetImageMemoryRequirements(st.device, st.src_image, &img_req);
  VkMemoryAllocateInfo img_alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  img_alloc.allocationSize = img_req.size;
  img_alloc.memoryTypeIndex = find_memory_type(st.physical, img_req.memoryTypeBits, 0);
  if (vkAllocateMemory(st.device, &img_alloc, nullptr, &st.src_memory) != VK_SUCCESS) return false;
  vkBindImageMemory(st.device, st.src_image, st.src_memory, 0);

  VkBufferCreateInfo buffer_info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  buffer_info.size = bytes;
  buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  if (vkCreateBuffer(st.device, &buffer_info, nullptr, &st.staging) != VK_SUCCESS) return false;
  VkMemoryRequirements buf_req;
  vkGetBufferMemoryRequirements(st.device, st.staging, &buf_req);
  VkMemoryAllocateInfo buf_alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  buf_alloc.allocationSize = buf_req.size;
  buf_alloc.memoryTypeIndex = find_memory_type(st.physical, buf_req.memoryTypeBits,
    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  if (vkAllocateMemory(st.device, &buf_alloc, nullptr, &st.staging_memory) != VK_SUCCESS) return false;
  vkBindBufferMemory(st.device, st.staging, st.staging_memory, 0);
  if (vkMapMemory(st.device, st.staging_memory, 0, bytes, 0, &st.staging_mapped) != VK_SUCCESS) return false;

  VkCommandPoolCreateInfo pool_info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  pool_info.queueFamilyIndex = st.queue_family;
  if (vkCreateCommandPool(st.device, &pool_info, nullptr, &st.command_pool) != VK_SUCCESS) return false;
  VkCommandBufferAllocateInfo cmd_info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  cmd_info.commandPool = st.command_pool;
  cmd_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  cmd_info.commandBufferCount = 1;
  if (vkAllocateCommandBuffers(st.device, &cmd_info, &st.command_buffer) != VK_SUCCESS) return false;

  VkSemaphoreCreateInfo sem_info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
  if (vkCreateSemaphore(st.device, &sem_info, nullptr, &st.image_available) != VK_SUCCESS) return false;
  if (vkCreateSemaphore(st.device, &sem_info, nullptr, &st.render_finished) != VK_SUCCESS) return false;
  VkFenceCreateInfo fence_info{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
  fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
  if (vkCreateFence(st.device, &fence_info, nullptr, &st.in_flight) != VK_SUCCESS) return false;
  return true;
}

inline void destroy(State& st) {
  if (st.device) {
    vkDeviceWaitIdle(st.device);
    if (st.in_flight) vkDestroyFence(st.device, st.in_flight, nullptr);
    if (st.image_available) vkDestroySemaphore(st.device, st.image_available, nullptr);
    if (st.render_finished) vkDestroySemaphore(st.device, st.render_finished, nullptr);
    if (st.command_pool) vkDestroyCommandPool(st.device, st.command_pool, nullptr);
    if (st.staging_mapped) vkUnmapMemory(st.device, st.staging_memory);
    if (st.staging) vkDestroyBuffer(st.device, st.staging, nullptr);
    if (st.staging_memory) vkFreeMemory(st.device, st.staging_memory, nullptr);
    if (st.src_image) vkDestroyImage(st.device, st.src_image, nullptr);
    if (st.src_memory) vkFreeMemory(st.device, st.src_memory, nullptr);
    for (auto view : st.swap_views) vkDestroyImageView(st.device, view, nullptr);
    if (st.swapchain) vkDestroySwapchainKHR(st.device, st.swapchain, nullptr);
    vkDestroyDevice(st.device, nullptr);
  }
  if (st.surface && st.instance) vkDestroySurfaceKHR(st.instance, st.surface, nullptr);
  if (st.instance) vkDestroyInstance(st.instance, nullptr);
  if (st.window) glfwDestroyWindow(st.window);
  glfwTerminate();
  st = State{};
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

inline void button_cb(GLFWwindow *, int button, int action, int mods) {
  auto& st = state();
  if (!st.handler) return;
  st.handler(action == GLFW_PRESS ? MOUSE_DOWN : MOUSE_UP, button, mods);
}

inline void enter_cb(GLFWwindow *, int entered) {
  auto& st = state();
  if (!st.handler) return;
  st.handler(entered ? MOUSE_ENTER : MOUSE_LEAVE, 0, 0);
}

inline void resize_cb(GLFWwindow *window, int w, int h) {
  auto& st = state();
  if (!st.handler) return;
  (void)window;
  st.handler(RESIZE, w, h);
}

} // namespace zero_vk_detail

inline GLFWwindow *zero_open(const char *title, int w, int h, int d, int s) {
  auto& st = zero_vk_detail::state();
  if (st.window) zero_close();
  st = zero_vk_detail::State{};

  st.width = w > 0 ? w : 1;
  st.height = h > 0 ? h : 1;
  st.depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  st.scale = s > 1 ? s : 1;

  if (!glfwInit()) return nullptr;
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  st.window = glfwCreateWindow(st.width * st.scale, st.height * st.scale, title, nullptr, nullptr);
  if (!st.window) return nullptr;

  uint32_t ext_count = 0;
  const char **extensions = glfwGetRequiredInstanceExtensions(&ext_count);
  VkApplicationInfo app_info{VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app_info.pApplicationName = title ? title : "Zero";
  app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.apiVersion = VK_API_VERSION_1_0;
  VkInstanceCreateInfo inst_info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  inst_info.pApplicationInfo = &app_info;
  inst_info.enabledExtensionCount = ext_count;
  inst_info.ppEnabledExtensionNames = extensions;
  if (vkCreateInstance(&inst_info, nullptr, &st.instance) != VK_SUCCESS) return nullptr;
  if (glfwCreateWindowSurface(st.instance, st.window, nullptr, &st.surface) != VK_SUCCESS) return nullptr;

  uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(st.instance, &device_count, nullptr);
  if (device_count == 0) return nullptr;
  std::vector<VkPhysicalDevice> devices(device_count);
  vkEnumeratePhysicalDevices(st.instance, &device_count, devices.data());

  bool found = false;
  for (auto dev : devices) {
    uint32_t qf_count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qf_count, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(qf_count);
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qf_count, qfs.data());
    for (uint32_t i = 0; i < qf_count; i++) {
      VkBool32 present = VK_FALSE;
      vkGetPhysicalDeviceSurfaceSupportKHR(dev, i, st.surface, &present);
      if ((qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present) {
        st.physical = dev;
        st.queue_family = i;
        found = true;
        break;
      }
    }
    if (found) break;
  }
  if (!found) return nullptr;

  float priority = 1.0f;
  VkDeviceQueueCreateInfo queue_info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  queue_info.queueFamilyIndex = st.queue_family;
  queue_info.queueCount = 1;
  queue_info.pQueuePriorities = &priority;
  const char *device_extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
  VkDeviceCreateInfo device_info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  device_info.queueCreateInfoCount = 1;
  device_info.pQueueCreateInfos = &queue_info;
  device_info.enabledExtensionCount = 1;
  device_info.ppEnabledExtensionNames = device_extensions;
  if (vkCreateDevice(st.physical, &device_info, nullptr, &st.device) != VK_SUCCESS) return nullptr;
  vkGetDeviceQueue(st.device, st.queue_family, 0, &st.queue);

  if (!zero_vk_detail::create_swapchain(st)) return nullptr;
  if (!zero_vk_detail::create_resources(st)) return nullptr;
  return st.window;
}

inline int zero_update(const void *fb, const void *pal) {
  auto& st = zero_vk_detail::state();
  if (!st.window || !st.device || !st.staging_mapped) return 0;

  if (pal) {
    std::memcpy(st.palette, pal, 256 * 3);
    st.has_palette = true;
  }
  if (st.depth == 1 && !st.has_palette) return 0;

  const unsigned char *in = (const unsigned char *)fb;
  unsigned char *out = (unsigned char *)st.staging_mapped;
  int pixels = st.width * st.height;
  if (st.depth == 1) {
    for (int i = 0; i < pixels; i++) {
      unsigned char idx = in[i];
      out[i * 4 + 0] = st.palette[idx * 3 + 0];
      out[i * 4 + 1] = st.palette[idx * 3 + 1];
      out[i * 4 + 2] = st.palette[idx * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else if (st.depth == 3) {
    for (int i = 0; i < pixels; i++) {
      out[i * 4 + 0] = in[i * 3 + 0];
      out[i * 4 + 1] = in[i * 3 + 1];
      out[i * 4 + 2] = in[i * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else {
    std::memcpy(out, in, (size_t)pixels * 4);
  }

  vkWaitForFences(st.device, 1, &st.in_flight, VK_TRUE, UINT64_MAX);
  vkResetFences(st.device, 1, &st.in_flight);

  uint32_t image_index = 0;
  VkResult acquire = vkAcquireNextImageKHR(st.device, st.swapchain, UINT64_MAX,
    st.image_available, VK_NULL_HANDLE, &image_index);
  if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR) return 0;

  vkResetCommandBuffer(st.command_buffer, 0);
  VkCommandBufferBeginInfo begin_info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  if (vkBeginCommandBuffer(st.command_buffer, &begin_info) != VK_SUCCESS) return 0;

  auto barrier = [&](VkImage image, VkImageLayout old_layout, VkImageLayout new_layout,
                     VkAccessFlags src_access, VkAccessFlags dst_access,
                     VkPipelineStageFlags src_stage, VkPipelineStageFlags dst_stage) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout = old_layout;
    b.newLayout = new_layout;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.srcAccessMask = src_access;
    b.dstAccessMask = dst_access;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;
    vkCmdPipelineBarrier(st.command_buffer, src_stage, dst_stage, 0,
      0, nullptr, 0, nullptr, 1, &b);
  };

  barrier(st.src_image, st.src_layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    st.src_layout == VK_IMAGE_LAYOUT_UNDEFINED ? 0 : VK_ACCESS_TRANSFER_READ_BIT,
    VK_ACCESS_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

  VkBufferImageCopy region{};
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.layerCount = 1;
  region.imageExtent = { (uint32_t)st.width, (uint32_t)st.height, 1 };
  vkCmdCopyBufferToImage(st.command_buffer, st.staging, st.src_image,
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

  barrier(st.src_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
    VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  st.src_layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;

  barrier(st.swap_images[image_index], st.swap_layouts[image_index],
    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    0, VK_ACCESS_TRANSFER_WRITE_BIT,
    VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

  VkImageBlit blit{};
  blit.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  blit.srcSubresource.layerCount = 1;
  blit.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  blit.dstSubresource.layerCount = 1;
  blit.srcOffsets[1] = { st.width, st.height, 1 };
  blit.dstOffsets[1] = { (int32_t)st.swap_extent.width, (int32_t)st.swap_extent.height, 1 };
  vkCmdBlitImage(st.command_buffer, st.src_image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    st.swap_images[image_index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    1, &blit, VK_FILTER_NEAREST);

  barrier(st.swap_images[image_index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    VK_ACCESS_TRANSFER_WRITE_BIT, 0,
    VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
  st.swap_layouts[image_index] = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  if (vkEndCommandBuffer(st.command_buffer) != VK_SUCCESS) return 0;

  VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
  VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  submit.waitSemaphoreCount = 1;
  submit.pWaitSemaphores = &st.image_available;
  submit.pWaitDstStageMask = &wait_stage;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &st.command_buffer;
  submit.signalSemaphoreCount = 1;
  submit.pSignalSemaphores = &st.render_finished;
  if (vkQueueSubmit(st.queue, 1, &submit, st.in_flight) != VK_SUCCESS) return 0;

  VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  present.waitSemaphoreCount = 1;
  present.pWaitSemaphores = &st.render_finished;
  present.swapchainCount = 1;
  present.pSwapchains = &st.swapchain;
  present.pImageIndices = &image_index;
  vkQueuePresentKHR(st.queue, &present);
  vkQueueWaitIdle(st.queue);

  glfwPollEvents();
  return 1;
}

inline void zero_events(Zero_Handler_Func handler) {
  auto& st = zero_vk_detail::state();
  st.handler = handler;
  if (handler && st.window) {
    glfwSetKeyCallback(st.window, zero_vk_detail::keyboard_cb);
    glfwSetCursorPosCallback(st.window, zero_vk_detail::cursor_cb);
    glfwSetCursorEnterCallback(st.window, zero_vk_detail::enter_cb);
    glfwSetMouseButtonCallback(st.window, zero_vk_detail::button_cb);
    glfwSetFramebufferSizeCallback(st.window, zero_vk_detail::resize_cb);
  }
}

inline void zero_close() {
  zero_vk_detail::destroy(zero_vk_detail::state());
}
