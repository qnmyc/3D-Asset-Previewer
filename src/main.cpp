#include "Renderer.h"
#include "FileDialog.h"
#ifdef RASTER_PORTABLE
#include <windows.h>
#include "Notices.h"
#endif
#include <GLFW/glfw3.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

using namespace lab;

static void loadModel(GLFWwindow *window, Scene &scene, const std::string &path) {
    try {
        scene.load(path);
        glfwSetWindowTitle(window, ("3D Asset Previewer | " + scene.name + " | Ctrl+O Open | 1 PBR | 2 NPR | H shadows").c_str());
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        glfwSetWindowTitle(window, "3D Asset Previewer | Import failed; previous model retained | Ctrl+O retry");
    }
}

// Only used for regression captures; it is not part of the rendering pipeline.
static void screenshot(const std::string &path, int w, int h) {
    std::vector<unsigned char> pixels(size_t(w) * h * 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent);
    stbi_flip_vertically_on_write(1);
    if (!stbi_write_png(path.c_str(), w, h, 4, pixels.data(), w * 4))
        throw std::runtime_error("Cannot save screenshot: " + path);
}

int main(int argc, char **argv) {
    // Command-line options also allow repeatable, finite-frame verification.
    bool hidden = false, toon = false, shadows = true;
    int frames = 0, width = 1280, height = 800;
    float lightScale = 1;
    std::string capture;
    std::string model;
#ifndef RASTER_PORTABLE
    model = std::string(REFERENCE_ROOT) +
        "/lightdigitalhuman/app/src/main/assets/testmodel/DamagedHelmet/DamagedHelmet.glb";
#endif
    try {
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
#ifdef RASTER_PORTABLE
            if (arg == "--licenses") {
                std::cout << notices;
                return 0;
            }
#endif
            auto value = [&]() {
                if (i + 1 >= argc) throw std::runtime_error("Missing value for " + arg);
                return std::string(argv[++i]);
            };
            if (arg == "--model") model = value();
            else if (arg == "--toon") toon = true;
            else if (arg == "--no-shadows") shadows = false;
            else if (arg == "--hidden") hidden = true;
            else if (arg == "--frames") frames = std::stoi(value());
            else if (arg == "--capture") capture = value();
            else if (arg == "--width") width = std::stoi(value());
            else if (arg == "--height") height = std::stoi(value());
            else if (arg == "--light-scale") lightScale = std::stof(value());
            else throw std::runtime_error("Unknown argument: " + arg);
        }
#ifdef RASTER_PORTABLE
        if (model.empty()) {
            wchar_t exe[32768];
            DWORD length = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
            if (!length || length >= std::size(exe)) throw std::runtime_error("Cannot locate executable");
            auto path = (std::filesystem::path(exe).parent_path() /
                         "Assets/DamagedHelmet/DamagedHelmet.glb").u8string();
            model.assign(path.begin(), path.end());
        }
#endif
        if (width < 64 || height < 64 || width > 4096 || height > 4096 || frames < 0)
            throw std::runtime_error("Size must be 64..4096 and frames must be nonnegative");
        if (!(lightScale >= 0 && lightScale <= 5))
            throw std::runtime_error("Light scale must be 0..5");
        if (hidden && frames == 0) throw std::runtime_error("--hidden requires --frames > 0");
        if (!capture.empty() && frames == 0) throw std::runtime_error("--capture requires --frames > 0");
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    // 1. GLFW initializes the platform's window system.
    glfwSetErrorCallback([](int code, const char *message) {
        std::cerr << "GLFW " << code << ": " << message << '\n';
    });
    if (!glfwInit()) return 1;

    // 2. Request an OpenGL context, then create the native window through GLFW.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, hidden ? GLFW_FALSE : GLFW_TRUE);
    GLFWwindow *window = glfwCreateWindow(width, height, "3D Asset Previewer | Ctrl+O Open | 1 PBR | 2 NPR | H shadows | Drop model", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    // 3. Make this context current. GLEW loads the OpenGL functions we call.
    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    while (glGetError() != GL_NO_ERROR) {} // GLEW can probe unavailable legacy functions.
    glfwSwapInterval(hidden ? 0 : 1);
    std::cout << "GPU: " << glGetString(GL_RENDERER) << "\n"
              << "RMB look; WASD move; Q/E down/up; Shift fast; R reset; Esc exit.\n"
              << "1 PBR; 2 NPR; H shadows; arrows rotate light; -/= light power.\n"
              << "Ctrl+O: open model; or drop a model into the window to load its materials.\n";

    int exitCode = 0;
    try {
        // These objects are destroyed BEFORE the OpenGL window/context is destroyed.
        Renderer renderer;
        Scene scene;
        Camera camera;
        scene.load(model);
        renderer.settings.shadingMode = toon ? 1 : 0;
        renderer.settings.shadows = shadows;
        renderer.settings.lightScale = lightScale;

        // GLFW gives the callback access to our scene through the window user pointer.
        glfwSetWindowUserPointer(window, &scene);
        glfwSetDropCallback(window, [](GLFWwindow *w, int count, const char **paths) {
            if (count == 0) return;
            auto *scene = static_cast<Scene *>(glfwGetWindowUserPointer(w));
            loadModel(w, *scene, paths[0]);
        });

        double lastTime = glfwGetTime(), lastX = 0, lastY = 0;
        bool looking = false, shadowKeyWasDown = false, openKeyWasDown = false;
        int frame = 0;
        // 4. Main loop: process events, update camera/light, render, present.
        while (!glfwWindowShouldClose(window) && (frames == 0 || frame < frames)) {
            glfwPollEvents();
            double now = glfwGetTime();
            float dt = std::min(float(now - lastTime), .05f);
            lastTime = now;
            auto down = [&](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
            bool openKey = down(GLFW_KEY_O) && (down(GLFW_KEY_LEFT_CONTROL) || down(GLFW_KEY_RIGHT_CONTROL));
            if (openKey && !openKeyWasDown) {
                // Release mouse capture before opening the modal system dialog.
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                looking = false;
                try {
                    std::string path = chooseModelFile(window);
                    if (!path.empty()) loadModel(window, scene, path);
                } catch (const std::exception &e) {
                    std::cerr << e.what() << '\n';
                    glfwSetWindowTitle(window, "3D Asset Previewer | File dialog failed | Ctrl+O retry");
                }
                lastTime = glfwGetTime();
                dt = 0; // Do not apply camera motion for time spent inside the dialog.
                glfwPollEvents();
            }
            openKeyWasDown = openKey;
            if (down(GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(window, GLFW_TRUE);
            if (down(GLFW_KEY_1)) renderer.settings.shadingMode = 0;
            if (down(GLFW_KEY_2)) renderer.settings.shadingMode = 1;
            bool shadowKey = down(GLFW_KEY_H);
            if (shadowKey && !shadowKeyWasDown) renderer.settings.shadows = !renderer.settings.shadows;
            shadowKeyWasDown = shadowKey;
            if (down(GLFW_KEY_R)) camera = Camera{};

            double x, y;
            glfwGetCursorPos(window, &x, &y);
            bool right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            if (right && looking) {
                camera.yaw += float(x - lastX) * .12f;
                camera.pitch = std::clamp(camera.pitch - float(y - lastY) * .12f, -89.f, 89.f);
            }
            if (right != looking) {
                glfwSetInputMode(window, GLFW_CURSOR, right ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
                glfwGetCursorPos(window, &x, &y);
            }
            looking = right;
            lastX = x;
            lastY = y;
            float speed = dt * (down(GLFW_KEY_LEFT_SHIFT) ? 12.f : 4.f);
            glm::vec3 forward = camera.front();
            glm::vec3 side = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
            if (down(GLFW_KEY_W)) camera.position += forward * speed;
            if (down(GLFW_KEY_S)) camera.position -= forward * speed;
            if (down(GLFW_KEY_A)) camera.position -= side * speed;
            if (down(GLFW_KEY_D)) camera.position += side * speed;
            if (down(GLFW_KEY_Q)) camera.position.y -= speed;
            if (down(GLFW_KEY_E)) camera.position.y += speed;

            auto &s = renderer.settings;
            if (down(GLFW_KEY_LEFT)) s.sunDirection.x -= dt;
            if (down(GLFW_KEY_RIGHT)) s.sunDirection.x += dt;
            if (down(GLFW_KEY_UP)) s.sunDirection.z -= dt;
            if (down(GLFW_KEY_DOWN)) s.sunDirection.z += dt;
            s.sunDirection = glm::normalize(s.sunDirection);
            if (down(GLFW_KEY_MINUS)) s.lightScale = std::max(0.f, s.lightScale - dt);
            if (down(GLFW_KEY_EQUAL)) s.lightScale = std::min(5.f, s.lightScale + dt);

            int w, h;
            glfwGetFramebufferSize(window, &w, &h);
            if (w == 0 || h == 0) { // A minimized window has no drawable framebuffer.
                glfwWaitEventsTimeout(.05);
                continue;
            }
            renderer.render(scene, camera, w, h);
            if (!capture.empty() && frame == frames - 1) screenshot(capture, w, h);
            GLenum error = glGetError();
            if (error != GL_NO_ERROR) throw std::runtime_error("OpenGL error: " + std::to_string(error));
            glfwSwapBuffers(window);
            ++frame;
        }
        glfwSetDropCallback(window, nullptr);
        glfwSetWindowUserPointer(window, nullptr);
        std::cout << "Rendered " << frame << " frames. OpenGL errors: 0\n";
    } catch (const std::exception &e) {
        std::cerr << "Fatal: " << e.what() << '\n';
        exitCode = 1;
    }

    // 5. All GPU resources have been released. Close the window and stop GLFW.
    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
