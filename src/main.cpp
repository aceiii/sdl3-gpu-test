#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>


static bool set_logging_level(const std::string &level_name) {
  auto level = magic_enum::enum_cast<spdlog::level>(level_name);
  if (level.has_value()) {
    spdlog::set_level(level.value());
    return true;
  }
  return false;
}


auto run() -> int {
  auto eventName = [](Uint32 event_type) -> std::string_view {
    static std::string buffer;
    switch (event_type) {
      case SDL_EVENT_QUIT: return "SDL_EVENT_QUIT";
      case SDL_EVENT_WINDOW_SHOWN: return "SDL_EVENT_WINDOW_SHOWN";
      case SDL_EVENT_WINDOW_HIDDEN: return "SDL_EVENT_WINDOW_HIDDEN";
      case SDL_EVENT_WINDOW_EXPOSED: return "SDL_EVENT_WINDOW_EXPOSED";
      case SDL_EVENT_WINDOW_MOVED: return "SDL_EVENT_WINDOW_MOVED";
      case SDL_EVENT_WINDOW_RESIZED: return "SDL_EVENT_WINDOW_RESIZED";
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: return "SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED";
      case SDL_EVENT_WINDOW_METAL_VIEW_RESIZED: return "SDL_EVENT_WINDOW_METAL_VIEW_RESIZED";
      case SDL_EVENT_WINDOW_MINIMIZED: return "SDL_EVENT_WINDOW_MINIMIZED";
      case SDL_EVENT_WINDOW_MAXIMIZED: return "SDL_EVENT_WINDOW_MAXIMIZED";
      case SDL_EVENT_WINDOW_RESTORED: return "SDL_EVENT_WINDOW_RESTORED";
      case SDL_EVENT_WINDOW_MOUSE_ENTER: return "SDL_EVENT_WINDOW_MOUSE_ENTER";
      case SDL_EVENT_WINDOW_MOUSE_LEAVE: return "SDL_EVENT_WINDOW_MOUSE_LEAVE";
      case SDL_EVENT_WINDOW_FOCUS_GAINED: return "SDL_EVENT_WINDOW_FOCUS_GAINED";
      case SDL_EVENT_WINDOW_FOCUS_LOST: return "SDL_EVENT_WINDOW_FOCUS_LOST";
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED: return "SDL_EVENT_WINDOW_CLOSE_REQUESTED";
      case SDL_EVENT_WINDOW_HIT_TEST: return "SDL_EVENT_WINDOW_HIT_TEST";
      case SDL_EVENT_WINDOW_ICCPROF_CHANGED: return "SDL_EVENT_WINDOW_ICCPROF_CHANGED";
      case SDL_EVENT_WINDOW_DISPLAY_CHANGED: return "SDL_EVENT_WINDOW_DISPLAY_CHANGED";
      case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: return "SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED";
      case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED: return "SDL_EVENT_WINDOW_SAFE_AREA_CHANGED";
      case SDL_EVENT_WINDOW_OCCLUDED: return "SDL_EVENT_WINDOW_OCCLUDED";
      case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: return "SDL_EVENT_WINDOW_ENTER_FULLSCREEN";
      case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: return "SDL_EVENT_WINDOW_LEAVE_FULLSCREEN";
      case SDL_EVENT_WINDOW_DESTROYED: return "SDL_EVENT_WINDOW_DESTROYED";
      default:
        buffer.clear();
        std::format_to(std::back_inserter(buffer), "0x{:X}", event_type);
        return buffer;
    }
  };

  auto fillWithNoise = [](SDL_Surface *surface) -> void {
    for (int y = 0; y < surface->h; y++) {
      for (int x = 0; x < surface->w; x++) {
        const auto val = SDL_rand(256);
        SDL_WriteSurfacePixel(surface, x, y, val, val, val, 255);
      }
    }
  };

  if (!SDL_Init(SDL_INIT_VIDEO)) {
    spdlog::error("Failed to initialize SDL: {}", SDL_GetError());
    return 1;
  }

  SDL_Window *window = SDL_CreateWindow("SDL3 GPU Test", 600, 400, SDL_WINDOW_RESIZABLE);
  if (!window) {
    spdlog::error("Failed to create window: {}", SDL_GetError());
    return 1;
  }


  SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL, true, nullptr);
  if (!device) {
    spdlog::error("Failed to create gpu device: {}", SDL_GetError());
    return 1;
  }

  SDL_ClaimWindowForGPUDevice(device, window);

  SDL_Event event;
  bool quit = false;
  bool redraw = true;

  std::vector<SDL_Window*> child_windows;

  while (!quit) {
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
        case SDL_EVENT_QUIT: quit = true; break;
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
          if (SDL_Window *window_to_destroy = SDL_GetWindowFromID(event.window.windowID); window_to_destroy == window) {
            quit = true;
          } else {
            std::erase(child_windows, window_to_destroy);
            SDL_DestroyWindow(window_to_destroy);
          }
          break;
        }
        case SDL_EVENT_WINDOW_RESIZED:
          redraw = true;
          break;
        case SDL_EVENT_MOUSE_MOTION: redraw = true; break;
        default:
          spdlog::info("Unhandled event: {}", eventName(event.type));
          break;
      }
    }

    // UPDATE
    {
      SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(device);

      SDL_GPUTexture* swapchain_texture;
      Uint32 width, height;
      SDL_WaitAndAcquireGPUSwapchainTexture(command_buffer, window, &swapchain_texture, &width, &height);

      if (!swapchain_texture) {
        SDL_SubmitGPUCommandBuffer(command_buffer);
        continue;
      }

      SDL_GPUColorTargetInfo color_target_info{
        .clear_color = {240/255.0f, 240/255.0f, 240/255.0f, 255/255.0f},
        .load_op = SDL_GPU_LOADOP_CLEAR,
        .store_op = SDL_GPU_STOREOP_STORE,
        .texture = swapchain_texture,
      };

      SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(command_buffer, &color_target_info, 1, nullptr);

      SDL_EndGPURenderPass(render_pass);

      SDL_SubmitGPUCommandBuffer(command_buffer);
    }
  }

  for (auto child_window: child_windows) {
    SDL_DestroyWindow(child_window);
  }

  SDL_DestroyGPUDevice(device);
  SDL_DestroyWindow(window);
  SDL_Quit();

  return 0;
}

auto main(int argc, char *argv[]) -> int {
  spdlog::set_level(spdlog::level::info);

  argparse::ArgumentParser program("aceboy", "0.0.1");

  program.add_argument("--log-level")
      .help("Set the verbosity for logging")
      .default_value(std::string("info"))
      .nargs(1);

  try {
    program.parse_args(argc, argv);
  } catch (const std::exception &err) {
    std::cerr << err.what() << std::endl;
    std::cerr << program;
    return 1;
  }

  const std::string level = program.get("--log-level");
  if (!set_logging_level(level)) {
    std::cerr << fmt::format("Invalid argument \"{}\" - allowed options: "
                             "{{trace, debug, info, warn, err, critical, off}}",
                             level)
              << std::endl;
    std::cerr << program;
    return 1;
  }

  int result = run();

  spdlog::info("Exiting.");

  return result;
}
