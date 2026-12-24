#include <stdio.h>
#include <time.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/fbinfo.h>
#include "doomgeneric.h"

static uint8_t *fb;    // your mapped framebuffer
static size_t pitch;   // bytes per scanline

void DG_Init() {
    int fb_fd = open("1:/fb0", O_RDWR);
    struct stat st;

    if (fb_fd < 0) {
        perror("open 1:/fb0");

        exit(1);
    }

    if (fstat(fb_fd, &st) != 0) {
        perror("stat 1:/fbo");

        exit(1);
    }

    fb = (uint8_t *)mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);

    if (fb == MAP_FAILED) {
        perror("mmap");

        exit(1);
    }
    
    close(fb_fd);

    struct fb_info info;
    int info_fd = open("1:/fbinfo", O_RDONLY);

    if (info_fd < 0 || read(info_fd, &info, sizeof(info)) != sizeof(info)) {
        perror("fbinfo");

        exit(1);
    }

    close(info_fd);

    pitch = info.pitch;
}

void DG_DrawFrame() {
    for (int y = 0; y < DOOMGENERIC_RESY; y++)
        memcpy(fb + y * pitch, DG_ScreenBuffer + y * DOOMGENERIC_RESX, DOOMGENERIC_RESX * 4);
}

uint32_t DG_GetTicksMs() {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

void DG_SleepMs(uint32_t ms) {
    struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
    
    nanosleep(&t, NULL);
}

int DG_GetKey(int *pressed, unsigned char *key) { return 0; }
void DG_SetWindowTitle(const char *title) {}

int main(int argc, char **argv) {
    doomgeneric_Create(argc, argv);
    for (;;) doomgeneric_Tick();
}