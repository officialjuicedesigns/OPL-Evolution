/*
  Copyright 2026, OPL Evolution contributors
  Licenced under Academic Free License version 3.0
  Review OpenUsbLd README & LICENSE files for further details.
*/

#include "boot_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The PS2SDK ELF loader runs below this address.
#define EE_LOAD_MIN 0x00098000u
#define EE_LOAD_MAX 0x02000000u

static void bootAddPath(char paths[][BOOT_PATH_MAX], int *count, const char *path)
{
    if (*count < BOOT_MAX_PATHS && path[0] != '\0') {
        snprintf(paths[*count], BOOT_PATH_MAX, "%s", path);
        (*count)++;
    }
}

void bootConfigDefaults(boot_config_t *config)
{
    memset(config, 0, sizeof(*config));
    config->autoboot = 1;
    config->timeoutMs = 10000;
    bootAddPath(config->path, &config->pathCount, "mass:/OPL-EVOLUTION.ELF");
    bootAddPath(config->path, &config->pathCount, "mass:/OPL/OPL-EVOLUTION.ELF");
    bootAddPath(config->path, &config->pathCount, "mass:/APPS/OPL-EVOLUTION.ELF");
    bootAddPath(config->path, &config->pathCount, "mc?:/BOOT/OPL-EVOLUTION.ELF");
    bootAddPath(config->recovery, &config->recoveryCount, "mc?:/BOOT/BOOT.ELF");
    bootAddPath(config->recovery, &config->recoveryCount, "mass:/BOOT/BOOT.ELF");
}

static char *bootTrim(char *text)
{
    char *end;

    while (*text == ' ' || *text == '\t')
        text++;
    end = text + strlen(text);
    while (end > text && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r'))
        end--;
    *end = '\0';
    return text;
}

void bootConfigParse(boot_config_t *config, const char *text)
{
    int customPaths = 0;
    int customRecovery = 0;

    // Windows editors can put a UTF-8 byte order mark in front of the text.
    if (strncmp(text, "\xEF\xBB\xBF", 3) == 0)
        text += 3;

    while (*text != '\0') {
        char line[BOOT_PATH_MAX + 32];
        const unsigned int length = strcspn(text, "\n");
        const unsigned int copied = length < sizeof(line) ? length : 0;
        char *key;
        char *value;

        // A line that is too long is skipped, because a cut path is a wrong path.
        memcpy(line, text, copied);
        line[copied] = '\0';
        text += length;
        if (*text == '\n')
            text++;

        key = bootTrim(line);
        value = strchr(key, '=');
        if (key[0] == '#' || value == NULL)
            continue;
        *value++ = '\0';
        key = bootTrim(key);
        value = bootTrim(value);

        if (strcmp(key, "autoboot") == 0) {
            config->autoboot = atoi(value) != 0;
        } else if (strcmp(key, "mx4sio") == 0) {
            config->mx4sio = atoi(value) != 0;
        } else if (strcmp(key, "timeout_ms") == 0) {
            config->timeoutMs = atoi(value);
            if (config->timeoutMs < BOOT_TIMEOUT_MIN)
                config->timeoutMs = BOOT_TIMEOUT_MIN;
            else if (config->timeoutMs > BOOT_TIMEOUT_MAX)
                config->timeoutMs = BOOT_TIMEOUT_MAX;
        } else if (strcmp(key, "path") == 0 && strlen(value) > 0 && strlen(value) < BOOT_PATH_MAX) {
            // The first custom path replaces the default list.
            if (!customPaths)
                config->pathCount = 0;
            customPaths = 1;
            bootAddPath(config->path, &config->pathCount, value);
        } else if (strcmp(key, "recovery") == 0 && strlen(value) > 0 && strlen(value) < BOOT_PATH_MAX) {
            if (!customRecovery)
                config->recoveryCount = 0;
            customRecovery = 1;
            bootAddPath(config->recovery, &config->recoveryCount, value);
        }
    }
}

static unsigned int get16(const unsigned char *data)
{
    return data[0] | (data[1] << 8);
}

static unsigned int get32(const unsigned char *data)
{
    return get16(data) | (get16(data + 2) << 16);
}

int bootElfIsValid(const unsigned char *head, unsigned int headSize, unsigned int fileSize)
{
    unsigned int entry, phoff, phnum, i;
    int entryIsLoaded = 0;

    // 32-bit little-endian MIPS executable
    if (headSize < 52 || memcmp(head, "\x7F"
                                      "ELF\x01\x01",
                                6) != 0 ||
        get16(head + 16) != 2 || get16(head + 18) != 8 || get16(head + 42) != 32)
        return 0;

    entry = get32(head + 24);
    phoff = get32(head + 28);
    phnum = get16(head + 44);
    if (phnum == 0 || phoff > headSize || phnum > (headSize - phoff) / 32)
        return 0;

    for (i = 0; i < phnum; i++) {
        const unsigned char *ph = head + phoff + i * 32;
        const unsigned int offset = get32(ph + 4);
        const unsigned int address = get32(ph + 8);
        const unsigned int fileBytes = get32(ph + 16);
        const unsigned int memBytes = get32(ph + 20);

        if (get32(ph) != 1 || memBytes == 0) // PT_LOAD
            continue;
        if (offset > fileSize || fileBytes > fileSize - offset || fileBytes > memBytes)
            return 0;
        if (address < EE_LOAD_MIN || address >= EE_LOAD_MAX || memBytes > EE_LOAD_MAX - address)
            return 0;
        if (entry >= address && entry - address < memBytes)
            entryIsLoaded = 1;
    }

    return entryIsLoaded;
}

int bootExpandPath(const char *path, int index, char *out, unsigned int outSize)
{
    if (strncmp(path, "mass:", 5) == 0) {
        if (index >= BOOT_MASS_UNITS)
            return 0;
        snprintf(out, outSize, "mass%d:%s", index, path + 5);
    } else if (strncmp(path, "mc?:", 4) == 0) {
        if (index >= 2)
            return 0;
        snprintf(out, outSize, "mc%d:%s", index, path + 4);
    } else {
        if (index >= 1)
            return 0;
        snprintf(out, outSize, "%s", path);
    }
    return 1;
}

void bootSearchBegin(boot_search_t *search)
{
    memset(search, 0, sizeof(*search));
    search->massSeenMs = -1;
}

int bootSearchPass(boot_search_t *search, const char paths[][BOOT_PATH_MAX], int count,
                   int elapsedMs, int timeoutMs, boot_probe_t probe, char *found)
{
    int i, index;

    for (i = 0; i < count; i++) {
        char path[BOOT_PATH_MAX + 1];
        const int isMass = strncmp(paths[i], "mass", 4) == 0;

        for (index = 0; bootExpandPath(paths[i], index, path, sizeof(path)); index++) {
            const int result = probe(path);

            if (result == BOOT_PROBE_OK) {
                snprintf(found, BOOT_PATH_MAX + 1, "%s", path);
                return BOOT_PICK_FOUND;
            }
            if (result == BOOT_PROBE_BAD_ELF) {
                search->sawBadElf = 1;
                snprintf(search->badPath, sizeof(search->badPath), "%s", path);
            }
            if (isMass && result != BOOT_PROBE_NO_DEVICE && search->massSeenMs < 0)
                search->massSeenMs = elapsedMs;
        }

        /*
         * Do not use a lower priority while this storage can still appear.
         * After the first drive mounts, a second drive gets a short time.
         */
        if (isMass && elapsedMs < timeoutMs &&
            (search->massSeenMs < 0 || elapsedMs - search->massSeenMs < BOOT_SETTLE_MS))
            return BOOT_PICK_WAIT;
    }

    return BOOT_PICK_FAILED;
}
