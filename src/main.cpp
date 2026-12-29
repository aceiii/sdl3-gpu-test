#include <array>
#include <argparse/argparse.hpp>
#include <magic_enum/magic_enum.hpp>
#include <spdlog/spdlog.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>


struct Vertex {
  float x, y, z;
  float r, g, b, a;
};

constexpr std::array vertices{
  Vertex{0.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},     // top vertex
  Vertex{-0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},   // bottom left vertex
  Vertex{0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f}     // bottom right vertex
};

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

  SDL_RaiseWindow(window);

  SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL | SDL_GPU_SHADERFORMAT_METALLIB, true, nullptr);
  if (!device) {
    spdlog::error("Failed to create gpu device: {}", SDL_GetError());
    return 1;
  }

  SDL_ClaimWindowForGPUDevice(device, window);


  size_t vertex_code_size;
  // void* vertex_code = SDL_LoadFile("shaders/vertex.spv", &vertex_code_size);
  // void* vertex_code = SDL_LoadFile("shaders/vertex.metal", &vertex_code_size);
  void* vertex_code = SDL_LoadFile("shaders/vertex.metallib", &vertex_code_size);

  SDL_GPUShaderCreateInfo vertex_info{
    .code = (Uint8*)vertex_code,
    .code_size = vertex_code_size,
    // .entrypoint = "main",
    .entrypoint = "main0",
    // .format = SDL_GPU_SHADERFORMAT_SPIRV,
    // .format = SDL_GPU_SHADERFORMAT_MSL,
    .format = SDL_GPU_SHADERFORMAT_METALLIB,
    .stage = SDL_GPU_SHADERSTAGE_VERTEX,
    .num_samplers = 0,
    .num_storage_buffers = 0,
    .num_storage_textures = 0,
    .num_uniform_buffers = 0,
  };

  SDL_GPUShader* vertex_shader = SDL_CreateGPUShader(device, &vertex_info);

  SDL_free(vertex_code);

  size_t fragment_code_size;
  // void* fragment_code = SDL_LoadFile("shaders/fragment.spv", &fragment_code_size);
  // void* fragment_code = SDL_LoadFile("shaders/fragment.metal", &fragment_code_size);
  void* fragment_code = SDL_LoadFile("shaders/fragment.metallib", &fragment_code_size);

  SDL_GPUShaderCreateInfo fragment_info{
    .code = (Uint8*)fragment_code,
    .code_size = fragment_code_size,
    // .entrypoint = "main",
    .entrypoint = "main0",
    // .format = SDL_GPU_SHADERFORMAT_SPIRV,
    // .format = SDL_GPU_SHADERFORMAT_MSL,
    .format = SDL_GPU_SHADERFORMAT_METALLIB,
    .stage = SDL_GPU_SHADERSTAGE_FRAGMENT,
    .num_samplers = 0,
    .num_storage_buffers = 0,
    .num_storage_textures = 0,
    .num_uniform_buffers = 0,
  };

  SDL_GPUShader* fragment_shader = SDL_CreateGPUShader(device, &fragment_info);

  SDL_free(fragment_code);

  SDL_GPUGraphicsPipelineCreateInfo pipeline_info{
    .vertex_shader = vertex_shader,
    .fragment_shader = fragment_shader,
    .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
  };

  std::array vertex_buffer_descriptions{
    SDL_GPUVertexBufferDescription{
      .slot = 0,
      .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
      .instance_step_rate = 0,
      .pitch = sizeof(Vertex),
    },
  };

  pipeline_info.vertex_input_state.num_vertex_buffers = vertex_buffer_descriptions.size();
  pipeline_info.vertex_input_state.vertex_buffer_descriptions = vertex_buffer_descriptions.data();

  std::array vertex_attributes{
    SDL_GPUVertexAttribute{
      .buffer_slot = 0,
      .location = 0,
      .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3,
      .offset = 0,
    },
    SDL_GPUVertexAttribute{
      .buffer_slot = 0,
      .location = 1,
      .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4,
      .offset = sizeof(float) * 3,
    },
  };

  pipeline_info.vertex_input_state.num_vertex_attributes = vertex_attributes.size();
  pipeline_info.vertex_input_state.vertex_attributes = vertex_attributes.data();

  std::array color_target_descriptions{
    SDL_GPUColorTargetDescription{
      .blend_state = {
        .enable_blend = true,
        .color_blend_op = SDL_GPU_BLENDOP_ADD,
        .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
        .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
        .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
        .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
        .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
      },
      .format = SDL_GetGPUSwapchainTextureFormat(device, window),
    },
  };

  pipeline_info.target_info.num_color_targets = color_target_descriptions.size();
  pipeline_info.target_info.color_target_descriptions = color_target_descriptions.data();

  SDL_GPUGraphicsPipeline* graphics_pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipeline_info);

  SDL_ReleaseGPUShader(device, vertex_shader);
  SDL_ReleaseGPUShader(device, fragment_shader);

  SDL_GPUBufferCreateInfo buffer_info{
    .size = sizeof(vertices),
    .usage = SDL_GPU_BUFFERUSAGE_VERTEX,
  };

  SDL_GPUBuffer* vertex_buffer = SDL_CreateGPUBuffer(device, &buffer_info);

  SDL_GPUTransferBufferCreateInfo transfer_info{
    .size = sizeof(vertices),
    .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
  };

  SDL_GPUTransferBuffer* transfer_buffer = SDL_CreateGPUTransferBuffer(device, &transfer_info);

  Vertex* data = (Vertex*)SDL_MapGPUTransferBuffer(device, transfer_buffer, false);

  SDL_memcpy(data, vertices.data(), sizeof(vertices));

  SDL_UnmapGPUTransferBuffer(device, transfer_buffer);

  SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(device);
  SDL_GPUCopyPass* copy_pass = SDL_BeginGPUCopyPass(command_buffer);

  SDL_GPUTransferBufferLocation location{
    .transfer_buffer = transfer_buffer,
    .offset = 0,
  };

  SDL_GPUBufferRegion region{
    .buffer = vertex_buffer,
    .size = sizeof(vertices),
    .offset = 0,
  };

  SDL_UploadToGPUBuffer(copy_pass, &location, &region, true);

  SDL_EndGPUCopyPass(copy_pass);
  SDL_SubmitGPUCommandBuffer(command_buffer);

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

      SDL_BindGPUGraphicsPipeline(render_pass, graphics_pipeline);

      std::array buffer_bindings{
        SDL_GPUBufferBinding{
          .buffer = vertex_buffer,
          .offset = 0,
        },
      };

      SDL_BindGPUVertexBuffers(render_pass, 0, buffer_bindings.data(), 1);

      SDL_DrawGPUPrimitives(render_pass, 3, 1, 0, 0);

      SDL_EndGPURenderPass(render_pass);

      SDL_SubmitGPUCommandBuffer(command_buffer);
    }
  }

  for (auto child_window: child_windows) {
    SDL_DestroyWindow(child_window);
  }

  SDL_ReleaseGPUBuffer(device, vertex_buffer);
  SDL_ReleaseGPUTransferBuffer(device, transfer_buffer);

  SDL_ReleaseGPUGraphicsPipeline(device, graphics_pipeline);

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
