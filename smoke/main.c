// Boots a generated Mega Drive program through PicoDrive's libretro API, as
// Provenance's bridge does, and checks video, audio and save states.
#include <libpicodrive/libretro.h>
#include <libpicodrive/pico/pico_int.h>

#include <math.h>

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void fail(int code, const char *what) {
    fprintf(stderr, "smoke: %s\n", what);
    exit(code);
}

#define ROM_SIZE 0x10000
static uint8_t rom[ROM_SIZE];

static void put16(size_t at, uint16_t value) {
    rom[at] = value >> 8;
    rom[at + 1] = value & 0xFF;
}

static void put32(size_t at, uint32_t value) {
    put16(at, value >> 16);
    put16(at + 2, value & 0xFFFF);
}

// The program turns the display on with a red backdrop (CRAM colour 0), starts
// PSG tone 0 at about 440 Hz, then counts at $FF0000 forever.
static void build_rom(void) {
    put32(0, 0x00FFFE00);                  // initial SP
    put32(4, 0x00000200);                  // reset PC
    memcpy(&rom[0x100], "SEGA MEGA DRIVE ", 16);
    memcpy(&rom[0x1F0], "JUE", 3);
    put32(0x1A0, 0);
    put32(0x1A4, ROM_SIZE - 1);
    size_t pc = 0x200;
    static const uint16_t registers[] = {0x8004, 0x8144, 0x8700};
    for (size_t i = 0; i < 3; i++) {       // move.w #reg,($C00004).l
        put16(pc, 0x33FC); put16(pc + 2, registers[i]); put32(pc + 4, 0xC00004); pc += 8;
    }
    put16(pc, 0x23FC); put32(pc + 2, 0xC0000000); put32(pc + 6, 0xC00004); pc += 10;  // CRAM write, address 0
    put16(pc, 0x33FC); put16(pc + 2, 0x000E); put32(pc + 4, 0xC00000); pc += 8;      // colour 0 = red
    static const uint8_t psg[] = {0x8E, 0x0F, 0x90};  // tone 0 period $0FE, volume max
    for (size_t i = 0; i < 3; i++) {       // move.b #psg,($C00011).l
        put16(pc, 0x13FC); put16(pc + 2, psg[i]); put32(pc + 4, 0xC00011); pc += 8;
    }
    put16(pc, 0x5279); put32(pc + 2, 0xFF0000);  // loop: addq.w #1,($FF0000).l
    put16(pc + 6, 0x60F8);                        // bra.s loop
}

static uint16_t frame_pixels[1024 * 1024];
static unsigned frame_width, frame_height;
static size_t frame_samples;
static int16_t sample_min, sample_max, right_min, right_max;
static bool frame_delivered;

static void video(const void *data, unsigned width, unsigned height, size_t pitch) {
    if (!data) fail(5, "the engine sent a duplicate frame it was not offered");
    if (width < 256 || height < 192 || pitch < width * 2) fail(5, "the frame is too small");
    if ((size_t)width * height > sizeof(frame_pixels) / sizeof(frame_pixels[0])) fail(4, "frame too large");
    frame_width = width;
    frame_height = height;
    for (unsigned y = 0; y < height; y++)
        memcpy(&frame_pixels[y * width], (const uint8_t *)data + y * pitch, width * 2);
    frame_delivered = true;
}

static void audio_sample(int16_t left, int16_t right) {
    frame_samples++;
    if (right < right_min) right_min = right;
    if (right > right_max) right_max = right;
    if (left < sample_min) sample_min = left;
    if (left > sample_max) sample_max = left;
}

static size_t audio_batch(const int16_t *data, size_t frames) {
    for (size_t i = 0; i < frames; i++) audio_sample(data[2 * i], data[2 * i + 1]);
    return frames;
}

static void input_poll(void) {}
static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
    (void)port; (void)device; (void)index; (void)id;
    return 0;
}

static void log_printf(enum retro_log_level level, const char *format, ...) {
    if (level < RETRO_LOG_WARN) return;
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}

static bool environment(unsigned command, void *data) {
    switch (command) {
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *(const enum retro_pixel_format *)data == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = "/tmp";
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = log_printf;
        return true;
    default:
        return false;
    }
}

typedef struct {
    uint16_t *pixels;
    unsigned width, height;
    uint8_t *ram;
} Snapshot;

static void run_frame(void) {
    frame_samples = 0;
    sample_min = INT16_MAX;
    sample_max = INT16_MIN;
    right_min = INT16_MAX;
    right_max = INT16_MIN;
    frame_delivered = false;
    retro_run();
    if (!frame_delivered) fail(5, "retro_run sent no frame");
}

int main(void) {
    build_rom();
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_audio_sample(audio_sample);
    retro_set_audio_sample_batch(audio_batch);
    retro_set_input_poll(input_poll);
    retro_set_input_state(input_state);
    retro_init();

    // PicoDrive loads content from a path, as Provenance's bridge passes it.
    char path[] = "/tmp/picodrive-smoke-XXXXXX.md";
    const int fd = mkstemps(path, 3);
    if (fd < 0 || write(fd, rom, ROM_SIZE) != ROM_SIZE) fail(1, "cannot write the ROM file");
    close(fd);
    struct retro_game_info game = {path, NULL, 0, NULL};
    const bool loaded = retro_load_game(&game);
    unlink(path);
    if (!loaded) fail(3, "retro_load_game failed");
    struct retro_system_av_info av;
    retro_get_system_av_info(&av);
    const double rate = av.timing.sample_rate;
    if (!isfinite(rate) || rate < 8000 || rate > 192000) fail(3, "invalid sample rate");
    if (!isfinite(av.timing.fps) || av.timing.fps < 49 || av.timing.fps > 61) fail(3, "invalid frame rate");

    size_t total = 0;
    for (int i = 0; i < 60; i++) {
        run_frame();
        total += frame_samples;
    }
    if (frame_width < 256 || frame_height < 192) fail(5, "no frame");
    // The backdrop is CRAM colour 0, red, across the whole picture.
    for (unsigned i = 0; i < frame_width * frame_height; i++) {
        const uint16_t p = frame_pixels[i];
        if ((p >> 11) < 0x18 || (p & 0x07FF) != 0) fail(5, "the backdrop is not red");
    }
    const double seconds = 60.0 / av.timing.fps;
    if (total < rate * seconds * 0.97 || total > rate * seconds * 1.03) fail(6, "60 frames do not match the sample rate");
    if (frame_samples == 0) fail(7, "the last frame has no audio");
    if (sample_max - sample_min < 1000 || right_max - right_min < 1000) fail(7, "PSG tone 0 is silent");

    uint8_t *ram = retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    const size_t ram_size = retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    if (!ram || ram_size < 0x10000) fail(8, "no work RAM");
    // Provenance's bridge reads engine state through pico_int.h; its layout must
    // match the build's.
    if (ram != (uint8_t *)PicoMem.ram || ram_size != sizeof(PicoMem.ram)) fail(8, "pico_int.h disagrees with the engine");
    if (PicoIn.AHW != 0 || Pico.rom == NULL || Pico.romsize < ROM_SIZE) fail(8, "pico_int.h does not see the loaded cartridge");

    // A state saved now must replay the next frames' video and RAM exactly.
    const size_t state_size = retro_serialize_size();
    void *state = malloc(state_size);
    if (!state || !state_size || !retro_serialize(state, state_size)) fail(8, "retro_serialize failed");
    uint8_t *saved_ram = malloc(ram_size);
    memcpy(saved_ram, ram, ram_size);
    Snapshot expected[10];
    bool counted = false;
    const size_t pixels = frame_width * frame_height;
    for (int i = 0; i < 10; i++) {
        run_frame();
        if (frame_width * frame_height != pixels) fail(12, "the frame size changed");
        expected[i].width = frame_width;
        expected[i].height = frame_height;
        expected[i].pixels = malloc(pixels * 2);
        expected[i].ram = malloc(ram_size);
        memcpy(expected[i].pixels, frame_pixels, pixels * 2);
        memcpy(expected[i].ram, ram, ram_size);
        counted |= memcmp(expected[i].ram, saved_ram, 2) != 0;
    }
    if (!counted) fail(14, "the program's counter at $FF0000 never changed");
    ram[0x100] = ~saved_ram[0x100];
    PicoMem.cram[0] = 0;  // black backdrop; the state must bring red back
    Pico.m.dirtyPal = 1;
    run_frame();
    for (unsigned i = 0; i < frame_width * frame_height; i++)
        if (frame_pixels[i] != 0) fail(10, "the backdrop did not turn black");
    if (!retro_unserialize(state, state_size)) fail(9, "retro_unserialize failed");
    if (memcmp(ram, saved_ram, ram_size) != 0) fail(11, "loading the state did not restore RAM");
    for (int i = 0; i < 10; i++) {
        run_frame();
        if (frame_width != expected[i].width || frame_height != expected[i].height) fail(12, "replayed frame size differs");
        if (memcmp(frame_pixels, expected[i].pixels, pixels * 2) != 0) fail(12, "replayed video differs");
        if (memcmp(ram, expected[i].ram, ram_size) != 0) fail(13, "replayed RAM differs");
    }

    retro_unload_game();
    retro_deinit();
    puts("smoke: ok");
    return 0;
}
