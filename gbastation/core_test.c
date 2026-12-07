#include <libretro.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool tico_work_ram(unsigned, const uint8_t **, size_t *, uint32_t *, uint32_t *);
bool tico_write_work_ram(uint32_t, uint32_t, unsigned, uint32_t);

static unsigned buttons[2], frames;
static void log_message(enum retro_log_level level, const char *format, ...) {}
static bool environment(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = log_message;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return true;
    default:
        return false;
    }
}
static void video(const void *data, unsigned width, unsigned height, size_t pitch)
{
    if (data && width && height && pitch) ++frames;
}
static void audio(int16_t left, int16_t right) {}
static size_t batch(const int16_t *buffer, size_t frames) { return frames; }
static void poll(void) {}
static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    return port < 2 && device == RETRO_DEVICE_JOYPAD && id == RETRO_DEVICE_ID_JOYPAD_A && buttons[port];
}
#define CHECK(expr) do { if (!(expr)) { fprintf(stderr,"Failed at line %d: %s\n",__LINE__,#expr); return 1; } } while (0)
int main(void)
{
    /* NROM fixture polls $4016/$4017 and leaves each pad's A bit in a separate RAM byte. */
    static uint8_t rom[16 + 16384 + 8192] = {'N','E','S',0x1a,1,1};
    static const uint8_t program[] = {
        0x78, 0xa9,1,0x8d,0x16,0x40, 0xa9,0,0x8d,0x16,0x40,
        0xad,0x16,0x40,0x29,1,0x85,0x10, 0xad,0x17,0x40,0x29,1,0x85,0x11,
        0x4c,0x01,0x80
    };
    memcpy(rom+16,program,sizeof(program));
    for (size_t i=0x3ffa; i<0x4000; i+=2) rom[16+i+1]=0x80;
    retro_set_environment(environment);
    retro_set_video_refresh(video);
    retro_set_audio_sample(audio);
    retro_set_audio_sample_batch(batch);
    retro_set_input_poll(poll);
    retro_set_input_state(input);
    retro_init();
    const struct retro_game_info game = {"fixture.nes",rom,sizeof(rom),NULL};
    CHECK(retro_load_game(&game));
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);
    const uint8_t *ram;
    size_t size; uint32_t address, bank;
    CHECK(tico_work_ram(0,&ram,&size,&address,&bank) && size==2048 && address==0 && bank==0);
    CHECK(!tico_work_ram(1,&ram,&size,&address,&bank));
    for (unsigned mask=0; mask<4; ++mask) {
        buttons[0]=mask&1; buttons[1]=mask>>1;
        for (unsigned frame=0;frame<5;++frame) retro_run();
        CHECK(ram[0x10]==buttons[0] && ram[0x11]==buttons[1]);
    }
    CHECK(frames>0);
    CHECK(tico_write_work_ram(0x7fc,0,4,0x12345678));
    CHECK(ram[0x7fc]==0x78 && ram[0x7ff]==0x12);
    CHECK(!tico_write_work_ram(0x7ff,0,2,0) && !tico_write_work_ram(0,1,1,0));
    CHECK(!tico_write_work_ram(UINT32_MAX,0,4,0) && !tico_write_work_ram(0,0,3,0));
    retro_cheat_set(0,true,"0020:37");
    retro_run(); CHECK(ram[0x20]==0x37);
    retro_cheat_reset();
    CHECK(tico_write_work_ram(0x20,0,1,0x71));
    retro_run(); CHECK(ram[0x20]==0x71);
    size_t state_size=retro_serialize_size();
    void *state=malloc(state_size);
    CHECK(state && state_size && retro_serialize(state,state_size));
    CHECK(tico_write_work_ram(0x20,0,1,0x22));
    CHECK(retro_unserialize(state,state_size) && ram[0x20]==0x71);
    free(state);
    retro_unload_game();
    retro_deinit();
    puts("Two independent pads, RAM bounds, cheats and state restore passed.");
    return 0;
}
