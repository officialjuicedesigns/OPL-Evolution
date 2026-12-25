/*
  Copyright 2026, OPL Evolution contributors
  Licenced under Academic Free License version 3.0
  Review OpenUsbLd README & LICENSE files for further details.

  Hardware-independent logic of OPL-EVO-BOOT. The host tests build this file.
*/

#ifndef __EVO_BOOT_CORE_H
#define __EVO_BOOT_CORE_H

#define BOOT_MAX_PATHS   8
#define BOOT_PATH_MAX    128
#define BOOT_MASS_UNITS  5
#define BOOT_ELF_HEAD    4096
#define BOOT_SETTLE_MS   2000
#define BOOT_TIMEOUT_MIN 1000
#define BOOT_TIMEOUT_MAX 60000

typedef struct
{
    int autoboot;
    int mx4sio;
    int timeoutMs;
    int pathCount;
    int recoveryCount;
    char path[BOOT_MAX_PATHS][BOOT_PATH_MAX];
    char recovery[BOOT_MAX_PATHS][BOOT_PATH_MAX];
} boot_config_t;

enum boot_probe {
    BOOT_PROBE_OK = 0,
    BOOT_PROBE_NO_FILE,
    BOOT_PROBE_NO_DEVICE,
    BOOT_PROBE_BAD_ELF
};

enum boot_pick {
    BOOT_PICK_FOUND = 0,
    BOOT_PICK_WAIT,
    BOOT_PICK_FAILED
};

typedef int (*boot_probe_t)(const char *path);

typedef struct
{
    int massSeenMs; // Time of the first mass device, or -1.
    int sawBadElf;
    char badPath[BOOT_PATH_MAX + 1];
} boot_search_t;

void bootConfigDefaults(boot_config_t *config);
void bootConfigParse(boot_config_t *config, const char *text);

/** Checks that a complete EE executable is present. fileSize finds truncated copies. */
int bootElfIsValid(const unsigned char *head, unsigned int headSize, unsigned int fileSize);

/** Expands "mass:" and "mc?:" to a numbered device. Returns 0 when index is past the last one. */
int bootExpandPath(const char *path, int index, char *out, unsigned int outSize);

void bootSearchBegin(boot_search_t *search);

/** Makes one pass over the paths, in priority order. */
int bootSearchPass(boot_search_t *search, const char paths[][BOOT_PATH_MAX], int count,
                   int elapsedMs, int timeoutMs, boot_probe_t probe, char *found);

#endif
