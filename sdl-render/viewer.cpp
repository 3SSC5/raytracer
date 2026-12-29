#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <SDL2/SDL.h>

// The only maximum channel value the viewer accepts.
constexpr int MAX_VALUE = 255;

// Each pixel is three bytes: R, G, B.
constexpr int CHANNELS = 3;

// Shows a plain-text (P3) PPM image in a window. Usage: ./viewer image.ppm
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ./viewer image.ppm\n";
        return 1;
    }

    std::ifstream file(argv[1]);

    if (!file.is_open()) {
        std::cerr << "Could not open " << argv[1] << "\n";
        return 1;
    }

    std::string magic;
    int width, height, maxval;

    file >> magic >> width >> height >> maxval;

    if (!file || magic != "P3" || width <= 0 || height <= 0 || maxval != MAX_VALUE) {
        std::cerr << argv[1] << " is not a plain-text (P3) PPM with a maximum value of " << MAX_VALUE << "\n";
        return 1;
    }

    // Pixels packed as R, G, B bytes, matching SDL_PIXELFORMAT_RGB24 below.
    std::vector<Uint8> framebuffer(width * height * CHANNELS);

    for (int i = 0; i < width * height; i++) {
        int r, g, b;
        file >> r >> g >> b;

        framebuffer[i * CHANNELS + 0] = static_cast<Uint8>(r);
        framebuffer[i * CHANNELS + 1] = static_cast<Uint8>(g);
        framebuffer[i * CHANNELS + 2] = static_cast<Uint8>(b);
    }

    if (!file) {
        std::cerr << argv[1] << " ends early or has bad pixel data\n";
        return 1;
    }

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL failed to initialise: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Viewer",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
        width, height, 0);

    if (window == nullptr) {
        std::cerr << "Could not create the window: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 0);

    if (renderer == nullptr) {
        std::cerr << "Could not create the renderer: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Texture* texture = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING, width, height);

    if (texture == nullptr) {
        std::cerr << "Could not create the texture: " << SDL_GetError() << "\n";
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    // The image never changes, so upload it once. Each row is width * CHANNELS bytes.
    SDL_UpdateTexture(texture, nullptr, framebuffer.data(), width * CHANNELS);

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
