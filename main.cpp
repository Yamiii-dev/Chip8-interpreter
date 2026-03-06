#include <fstream>
#include <iostream>
#include <chrono>
#include <random>
#include <SDL.h>

#define SHIFT_WITHY
#define ORIGINAL_KEY_LAYOUT

#define DPI 16

uint8_t fontset[] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
    0x20, 0x60, 0x20, 0x20, 0x70, // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
    0x90, 0x90, 0xF0, 0x10, 0x10, // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
    0xF0, 0x10, 0x20, 0x40, 0x40, // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90, // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
    0xF0, 0x80, 0x80, 0x80, 0xF0, // C
    0xE0, 0x90, 0x90, 0x90, 0xE0, // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
    0xF0, 0x80, 0xF0, 0x80, 0x80  // F
};
constexpr unsigned int FONT_START_ADDRESS = 0x050;
constexpr unsigned int START_ADDRESS = 0x200;

class Chip8 {
    public:
        uint8_t memory[4096]{};
        uint16_t pc{};
        uint16_t i{};
        uint16_t stack[16]{};
        uint8_t sp{};
        uint8_t delay_timer{};
        uint8_t sound_timer{};
        uint8_t reg[16]{};
        bool video[64 * 32]{};
        bool keypad[16]{};
    Chip8()
        : randGen(std::chrono::system_clock::now().time_since_epoch().count()){

        for (int x = 0; x < std::size(fontset); ++x) {
            memory[FONT_START_ADDRESS+x] = fontset[x];
        }
        pc = START_ADDRESS;

        randByte = std::uniform_int_distribution<uint8_t>(0, 255U);
    }

    bool LoadROM(char const* filename) {

        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (file.is_open()) {
            std::streampos size = file.tellg();
            char* buffer = new char[size];

            file.seekg(0, std::ios::beg);
            file.read(buffer, size);
            file.close();

            for (long i = 0; i < size; ++i) {
                memory[START_ADDRESS + i] = buffer[i];
            }

            delete[] buffer;
            return true;
        }
        else {
            std::cout << "Something happened {" << filename << "}" << std::endl;
            return false;
        }
    }

    std::default_random_engine randGen;
    std::uniform_int_distribution<uint8_t> randByte;

    void DecrementDelay() {
        if (delay_timer > 0) delay_timer--;
        if (sound_timer > 0) sound_timer--;
    }

    void Update() {
        uint16_t opcode = (memory[pc] << 8u) | memory[pc + 1];
        pc += 2;

        uint16_t instruction = opcode & 0xF000u;
        uint16_t X = (opcode & 0x0F00u) >> 8;
        uint16_t Y = (opcode & 0x00F0u) >> 4;
        uint16_t N = opcode & 0x000F;
        uint16_t NN = opcode & 0x00FF;
        uint16_t NNN = opcode & 0x0FFF;
        //std::cout << static_cast<int>(instruction) << std::endl;
        switch (instruction) {
            case 0x0000:
                switch (opcode) {
                case 0x00E0:
                        std::fill(video, video + 64*32, false);
                        break;
                case 0x00EE:
                        sp--;
                        pc = stack[sp];
                        break;
                }
                break;
            case 0x1000:
                pc = NNN;
                break;
            case 0x2000:
                stack[sp] = pc;
                sp++;
                pc = NNN;
                break;
            case 0x3000:
                if (reg[X] == NN) {
                    pc += 2;
                }
                break;
            case 0x4000:
                if (reg[X] != NN) {
                    pc += 2;
                }
                break;
            case 0x5000:
                if (reg[X] == reg[Y]) {
                    pc += 2;
                }
                break;
            case 0x9000:
                if (reg[X] != reg[Y]) {
                    pc += 2;
                }
                break;
            case 0x6000:
                reg[X] = NN;
                break;
            case 0x7000:
                reg[X] += NN;
                break;
            case 0x8000:
                switch (N) {
                case 0x0:
                        reg[X] = reg[Y];
                        break;
                case 0x1:
                        reg[X] = reg[X] | reg[Y];
                        break;
                case 0x2:
                        reg[X] = reg[X] & reg[Y];
                        break;
                case 0x3:
                        reg[X] = reg[X] ^ reg[Y];
                        break;
                case 0x4: {
                    uint16_t sum = reg[X] + reg[Y];
                    reg[0xF] = (sum > 0xFF) ? 1 : 0;
                    reg[X] = sum & 0xFF;
                    break;
                }
                case 0x5:
                        reg[0xF] = (reg[X] >= reg[Y]) ? 1 : 0;
                        reg[X] = reg[X] - reg[Y];
                        break;
                case 0x7:
                        reg[0xF] = (reg[Y] >= reg[X]) ? 1 : 0;
                        reg[X] = reg[Y] - reg[X];
                        break;
                case 0x6:
#ifdef SHIFT_WITHY
                        reg[X] = reg[Y];
#endif
                        reg[X] = reg[X] >> 1;
                        break;
                case 0xE:
#ifdef SHIFT_WITHY
                        reg[X] = reg[Y];
#endif
                        reg[X] = reg[X] << 1;
                        break;
                }
                break;
            case 0xA000:
                i = NNN;
                break;
            case 0xB000:
                pc = NNN + reg[0x0];
                break;
            case 0xC000:
                reg[X] = randByte(randGen) & NN;
                break;
            case 0xD000: {
                uint8_t x = reg[X];
                uint8_t y = reg[Y];
                reg[0xF] = 0;
                for (int row = 0; row < N; ++row) {
                    uint8_t spriteByte = memory[i+row];
                    for (int bit = 0; bit < 8; ++bit) {
                        uint8_t pixelvalue = (spriteByte >> (7 - bit)) & 0x1;
                        int screenX = (x + bit) % 64;
                        int screenY = (y + row) % 32;
                        //if (screenX >= 64 || screenY >= 32) continue;
                        if (pixelvalue) {
                            if (video[screenY * 64 + screenX]) {
                                reg[0xF] = 1;
                            }
                            video[screenY * 64 + screenX] ^= 1;
                        }
                    }
                }
                break;
            }
            case 0xE000: {
                uint8_t keyIndex = reg[X];
                switch (NN) {
                    case 0x9E:
                        if (keypad[keyIndex]) pc += 2;
                        break;
                    case 0xA1:
                        if (!keypad[keyIndex]) pc += 2;
                        break;
                }
                break;
            }
            case 0xF000:
                switch (NN) {
                    case 0x07:
                        reg[X] = delay_timer;
                        break;
                    case 0x15:
                        delay_timer = reg[X];
                        break;
                    case 0x18:
                        sound_timer = reg[X];
                        break;
                    case 0x1E:
                        i += reg[X];
                        break;
                    case 0x0A: {
                        bool keyPressed = false;
                        for (int k = 0; k < 16; ++k) {
                            if (keypad[k]) {
                                reg[X] = k;
                                keyPressed = true;
                                break;
                            }
                        }
                        if (!keyPressed) pc -= 2;
                        break;
                    }
                    case 0x29:
                        i = (reg[X] * 5) + FONT_START_ADDRESS;
                        break;
                    case 0x33: {
                        uint8_t vx = reg[X];
                        memory[i] = vx / 100;
                        memory[i + 1] = (vx / 10) % 10;
                        memory[i + 2] = vx % 10;
                        break;
                    }
                    case 0x55:
                        for (int z = 0; z <= X; ++z) {
                            memory[i + z] = reg[z];
                        }
                        break;
                    case 0x65:
                        for (int z = 0; z <= X; ++z) {
                            reg[z] = memory[i + z];
                        }
                        break;
                }
                break;
            default:
                std::cout << "Tried to perform illegal instruction: " << static_cast<int>(instruction) << std::endl;
                break;
        }
    }
};

uint8_t keyToLabel(const SDL_Keycode key) {
    #ifdef ORIGINAL_KEY_LAYOUT
    switch (key) {
        case SDLK_1: return 0x1;
        case SDLK_2: return 0x2;
        case SDLK_3: return 0x3;
        case SDLK_4: return 0xC;
        case SDLK_q: return 0x4;
        case SDLK_w: return 0x5;
        case SDLK_e: return 0x6;
        case SDLK_r: return 0xD;
        case SDLK_a: return 0x7;
        case SDLK_s: return 0x8;
        case SDLK_d: return 0x9;
        case SDLK_f: return 0xE;
        case SDLK_z: return 0xA;
        case SDLK_x: return 0x0;
        case SDLK_c: return 0xB;
        case SDLK_v: return 0xF;
            default: return 0xFF;
    }
#else
    switch (key) {
        case SDLK_1: return 0x0;
        case SDLK_2: return 0x1;
        case SDLK_3: return 0x2;
        case SDLK_4: return 0x3;
        case SDLK_q: return 0x4;
        case SDLK_w: return 0x5;
        case SDLK_e: return 0x6;
        case SDLK_r: return 0x7;
        case SDLK_a: return 0x8;
        case SDLK_s: return 0x9;
        case SDLK_d: return 0xA;
        case SDLK_f: return 0xB;
        case SDLK_z: return 0xC;
        case SDLK_x: return 0xD;
        case SDLK_c: return 0xE;
        case SDLK_v: return 0xF;
        default: return 0xFF;
    }
#endif
}

int main() {
    std::string filename;
    std::cout << "Enter ROM filename: ";
    std::cin >> filename;

    SDL_Init( SDL_INIT_EVERYTHING );
    auto *engine = new Chip8();
    if (!engine->LoadROM(filename.c_str())) return -1;

    SDL_Window* win = SDL_CreateWindow("Chip8", 0, 0, 64 * DPI, 32 * DPI, SDL_WINDOW_SHOWN);
    if (!win) {
        std::cout << "You gon fucked up: " << SDL_GetError() << std::endl;
    }

    bool running = true;

    SDL_Renderer* renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_Event ev;

    auto lastTimerUpdate = std::chrono::high_resolution_clock::now();

    const int CPU_HZ = 600;
    const int delayPerCycle = 1000 / CPU_HZ;

    while (running) {
        while (SDL_PollEvent(&ev) != 0) {
            if (ev.type == SDL_QUIT) {
                running = false;
                break;
            }
            if (ev.type == SDL_KEYDOWN) {
                uint8_t keyCode = keyToLabel(ev.key.keysym.sym);
                if (keyCode != 0xFF) engine->keypad[keyCode] = true;
            }
            else if (ev.type == SDL_KEYUP) {
                uint8_t keyCode = keyToLabel(ev.key.keysym.sym);
                if (keyCode != 0xFF) engine->keypad[keyCode] = false;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0,0,0,255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255,255,255,255);

        engine->Update();

        for (int y = 0; y < 32; ++y) {
            for (int x = 0; x < 64; ++x) {
                if (engine->video[y * 64 + x]) {
                    SDL_Rect pixel = {x * DPI, y * DPI, DPI, DPI};
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }

        auto now = std::chrono::high_resolution_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTimerUpdate).count() >= 16) {
            engine->DecrementDelay();
            lastTimerUpdate = now;
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(delayPerCycle);
    }

    delete engine;
}