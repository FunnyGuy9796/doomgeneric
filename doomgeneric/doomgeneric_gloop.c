#include <stdio.h>
#include <time.h>
#include <string.h>
#include <fcntl.h>
#include <abi-bits/ioctls.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/fbinfo.h>
#include <errno.h>
#include "doomgeneric.h"
#include "doomkeys.h"

static uint8_t *fb;
static size_t pitch;
static int kbd_fd = -1;

static unsigned char translate(uint8_t code, int extended) {
    switch (code) {
        case 0x48:
            return KEY_UPARROW;
            
        case 0x50:
            return KEY_DOWNARROW;
        
        case 0x4b:
            return KEY_LEFTARROW;
        
        case 0x4d:
            return KEY_RIGHTARROW;
        
        case 0x1d:
            return KEY_FIRE;
        
        case 0x38:
            return KEY_RALT;
        
        case 0x1c:
            return KEY_ENTER;
    }

    if (extended)
        return 0;

    switch (code) {
        case 0x01:
            return KEY_ESCAPE;

        case 0x39:
            return KEY_USE;

        case 0x2a:
        case 0x36:
            return KEY_RSHIFT;
        
        case 0x0f:
            return KEY_TAB;
        
        case 0x15:
            return 'y';
        
        case 0x31:
            return 'n';
    }

    if (code >= 0x02 && code <= 0x0A)
        return '1' + (code - 0x02);

    return 0;
}

void DG_Init() {
    int fb_fd = open("1:/fb0", O_RDWR);

    if (fb_fd < 0) {
        perror("open 1:/fb0");

        exit(1);
    }

    struct stat st;

    if (fstat(fb_fd, &st) != 0) {
        perror("stat 1:/fbo");

        exit(1);
    }

    kbd_fd = open("1:/kbd", O_RDONLY | O_NONBLOCK);

    if (kbd_fd < 0) {
        int e = errno;
        
        printf("open 1:/kbd: fd=%d errno=%d\n", kbd_fd, e);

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

    if (ioctl(STDOUT_FILENO, KDSETMODE, KD_GRAPHICS) < 0)
        perror("KDSETMODE");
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

int DG_GetKey(int *pressed, unsigned char *key) {
    static int extended = 0;
    uint8_t sc;

    while (read(kbd_fd, &sc, 1) == 1) {
        if (sc == 0xE0) {
            extended = 1;

            continue;
        }

        unsigned char k = translate(sc & 0x7F, extended);

        extended = 0;

        if (k) {
            *pressed = !(sc & 0x80);
            *key = k;

            return 1;
        }
    }

    return 0;
}

void DG_SetWindowTitle(const char *title) {}

int main(int argc, char **argv) {
    doomgeneric_Create(argc, argv);

    for (;;)
        doomgeneric_Tick();
}