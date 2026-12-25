/*
  Copyright 2026, OPL Evolution contributors
  Licenced under Academic Free License version 3.0
  Review OpenUsbLd README & LICENSE files for further details.

  OPL-EVO-BOOT: a small memory card program that starts OPL Evolution from
  external storage. It never writes to any device.
*/

#include "boot_core.h"

#include <debug.h>
#include <delaythread.h>
#include <elf-loader.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <kernel.h>
#include <libpad.h>
#include <loadfile.h>
#include <ps2sdkapi.h>
#include <sbv_patches.h>
#include <sifrpc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <timer.h>
#define NEWLIB_PORT_AWARE
#include <fileXio_rpc.h>
#include <io_common.h>

#define POLL_MS 100

PS2_DISABLE_AUTOSTART_PTHREAD()

#define IRX(name)                \
    extern unsigned char name[]; \
    extern unsigned int size_##name

IRX(iomanx_irx);
IRX(filexio_irx);
IRX(sio2man_irx);
IRX(padman_irx);
IRX(mcman_irx);
IRX(mcserv_irx);
IRX(bdm_irx);
IRX(bdmfs_fatfs_irx);
IRX(usbd_irx);
IRX(usbmass_bd_irx);
IRX(mx4sio_bd_irx);

static char padBuf[2][256] __attribute__((aligned(64)));
static unsigned char elfHead[BOOT_ELF_HEAD] __attribute__((aligned(64)));
static boot_config_t config;
static boot_search_t search;

#define LOAD(name) loadModule(#name, name, size_##name)

static void loadModule(const char *name, void *irx, unsigned int size)
{
    int result = 0;
    const int id = SifExecModuleBuffer(irx, size, 0, NULL, &result);

    if (id < 0 || result == 1)
        scr_printf("  Driver %s did not start (%d, %d)\n", name, id, result);
}

static void resetIop(void)
{
    SifInitRpc(0);
    while (!SifIopReset("", 0))
        ;
    while (!SifIopSync())
        ;
    SifInitRpc(0);
    SifLoadFileInit();
    SifInitIopHeap();
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();
}

static int nowMs(void)
{
    return (int)(GetTimerSystemTime() / (kBUSCLK / 1000));
}

static unsigned int readButtons(void)
{
    unsigned int pressed = 0;
    int port;

    for (port = 0; port < 2; port++) {
        struct padButtonStatus status;
        const int state = padGetState(port, 0);

        if ((state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1) && padRead(port, 0, &status) != 0)
            pressed |= 0xFFFF ^ status.btns;
    }
    return pressed;
}

static void openPads(void)
{
    padInit(0);
    padPortOpen(0, 0, padBuf[0]);
    padPortOpen(1, 0, padBuf[1]);
}

static int probeFile(const char *path)
{
    int fd, size, length;

    if (strncmp(path, "mass", 4) == 0) {
        char root[8];

        snprintf(root, sizeof(root), "%.5s:/", path);
        fd = fileXioDopen(root);
        if (fd < 0)
            return BOOT_PROBE_NO_DEVICE;
        fileXioDclose(fd);
    }

    fd = fileXioOpen(path, FIO_O_RDONLY);
    if (fd < 0)
        return BOOT_PROBE_NO_FILE;

    size = fileXioLseek(fd, 0, FIO_SEEK_END);
    fileXioLseek(fd, 0, FIO_SEEK_SET);
    length = fileXioRead(fd, elfHead, sizeof(elfHead));
    fileXioClose(fd);

    if (size <= 0 || length <= 0 || !bootElfIsValid(elfHead, length, size))
        return BOOT_PROBE_BAD_ELF;
    return BOOT_PROBE_OK;
}

static int loadConfigFrom(const char *path)
{
    static char text[2048] __attribute__((aligned(64)));
    const int fd = fileXioOpen(path, FIO_O_RDONLY);
    int length;

    if (fd < 0)
        return 0;
    length = fileXioRead(fd, text, sizeof(text) - 1);
    fileXioClose(fd);
    if (length <= 0)
        return 0;
    text[length] = '\0';
    bootConfigParse(&config, text);
    scr_printf("  Config: %s\n", path);
    return 1;
}

// Only the memory card holds the config, because mx4sio must be known before storage starts.
static void loadConfig(const char *self)
{
    char path[BOOT_PATH_MAX + 16];
    const char *slash = self != NULL ? strrchr(self, '/') : NULL;

    bootConfigDefaults(&config);
    if (slash != NULL && strncmp(self, "mc", 2) == 0 && slash - self < BOOT_PATH_MAX) {
        snprintf(path, sizeof(path), "%.*s/OPL-EVO-BOOT.CFG", (int)(slash - self), self);
        if (loadConfigFrom(path))
            return;
    }
    if (!loadConfigFrom("mc0:/OPL-EVO/OPL-EVO-BOOT.CFG"))
        loadConfigFrom("mc1:/OPL-EVO/OPL-EVO-BOOT.CFG");
}

// Returns only when the start failed.
static void launch(char *path)
{
    char *argv[1] = {path};

    scr_printf("\n  Starting %s\n", path);

    // The pad driver writes to EE memory that the new program will use.
    padPortClose(0, 0);
    padPortClose(1, 0);
    padEnd();

    LoadELFFromFile(path, 1, argv);

    openPads();
    scr_printf("  %s could not be started.\n", path);
}

/** Searches until a file is found, the search fails, or the user holds SELECT. */
static int findFile(const char paths[][BOOT_PATH_MAX], int count, char *found, int allowCancel)
{
    const int start = nowMs();
    int result;

    bootSearchBegin(&search);
    do {
        if (allowCancel && (readButtons() & PAD_SELECT))
            return -1;
        result = bootSearchPass(&search, paths, count, nowMs() - start, config.timeoutMs, probeFile, found);
        if (result == BOOT_PICK_WAIT)
            DelayThread(POLL_MS * 1000);
    } while (result == BOOT_PICK_WAIT);

    return result == BOOT_PICK_FOUND;
}

static void startEvolution(void)
{
    char found[BOOT_PATH_MAX + 1];
    int i;
    int result;

    scr_printf("\n  Looking for OPL Evolution. Hold SELECT for recovery.\n");
    result = findFile((const char(*)[BOOT_PATH_MAX])config.path, config.pathCount, found, 1);
    if (result > 0) {
        launch(found);
        return;
    }
    if (result < 0)
        return;

    scr_printf("\n  OPL Evolution was not found. These paths were checked:\n");
    for (i = 0; i < config.pathCount; i++)
        scr_printf("    %s\n", config.path[i]);
    if (search.massSeenMs < 0)
        scr_printf("  No USB drive was detected.\n");
    if (search.sawBadElf)
        scr_printf("  %s is damaged or incomplete. Copy it again.\n", search.badPath);
}

static void recoveryMenu(void)
{
    char found[BOOT_PATH_MAX + 1];
    unsigned int pressed;

    scr_printf("\n  RECOVERY\n");
    scr_printf("    CROSS     Start OPL Evolution\n");
    scr_printf("    TRIANGLE  Start the recovery program (wLaunchELF)\n");
    scr_printf("    CIRCLE    Return to the PS2 Browser\n");

    // Buttons that are still held from before must be released first.
    while (readButtons() != 0)
        DelayThread(POLL_MS * 1000);
    do {
        DelayThread(20 * 1000);
        pressed = readButtons() & (PAD_CROSS | PAD_TRIANGLE | PAD_CIRCLE);
    } while (pressed == 0);

    scr_clear();
    if (pressed & PAD_CIRCLE) {
        padPortClose(0, 0);
        padPortClose(1, 0);
        padEnd();
        exit(0);
    } else if (pressed & PAD_TRIANGLE) {
        if (findFile((const char(*)[BOOT_PATH_MAX])config.recovery, config.recoveryCount, found, 0) > 0)
            launch(found);
        else
            scr_printf("\n  No recovery program was found.\n");
    } else {
        startEvolution();
    }
}

int main(int argc, char *argv[])
{
    char self[BOOT_PATH_MAX];

    snprintf(self, sizeof(self), "%s", argc > 0 && argv[0] != NULL ? argv[0] : "");

    resetIop();
    init_scr();
    scr_printf("\n  OPL EVOLUTION BOOT " BOOT_VERSION "\n\n");

    LOAD(iomanx_irx);
    LOAD(filexio_irx);
    LOAD(sio2man_irx);
    LOAD(mcman_irx);
    LOAD(mcserv_irx);
    LOAD(padman_irx);
    fileXioInit();
    openPads();
    loadConfig(self);

    LOAD(bdm_irx);
    LOAD(bdmfs_fatfs_irx);
    LOAD(usbd_irx);
    LOAD(usbmass_bd_irx);
    if (config.mx4sio)
        LOAD(mx4sio_bd_irx);

    if (config.autoboot)
        startEvolution();
    while (1)
        recoveryMenu();

    return 0;
}
