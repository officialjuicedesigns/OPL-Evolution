/* Host tests for boot_core.c. Run: make -C boot test */
#include "../boot_core.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *okPath, *badPath;
static int mounted[BOOT_MASS_UNITS];

static int probe(const char *path)
{
    if (strncmp(path, "mass", 4) == 0 && !mounted[path[4] - '0'])
        return BOOT_PROBE_NO_DEVICE;
    if (okPath && strcmp(path, okPath) == 0)
        return BOOT_PROBE_OK;
    if (badPath && strcmp(path, badPath) == 0)
        return BOOT_PROBE_BAD_ELF;
    return BOOT_PROBE_NO_FILE;
}

static void put32(unsigned char *p, unsigned int v)
{
    p[0] = v, p[1] = v >> 8, p[2] = v >> 16, p[3] = v >> 24;
}

static void testElf(void)
{
    unsigned char e[84] = {0x7F, 'E', 'L', 'F', 1, 1, 1};
    unsigned char c[84];

    e[16] = 2, e[18] = 8, e[42] = 32, e[44] = 1;
    put32(e + 24, 0x1d0001c), put32(e + 28, 52);
    put32(e + 52, 1), put32(e + 56, 0x60), put32(e + 60, 0x1b52920);
    put32(e + 68, 0x1b2fe4), put32(e + 72, 0x1b3440);
    assert(bootElfIsValid(e, 84, 1781828));
    assert(!bootElfIsValid(e, 84, 1781827)); // one byte short
    assert(!bootElfIsValid(e, 83, 1781828)); // program header cut
    assert(!bootElfIsValid(e, 0, 0));
    memcpy(c, e, 84), c[1] = 'X';
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), c[18] = 3; // x86
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), put32(c + 24, 0x100000); // entry not loaded
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), put32(c + 60, 0x94000), put32(c + 24, 0x94000); // over the loader
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), put32(c + 72, 0xFFFFFFF0); // past the end of RAM
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), put32(c + 56, 0xFFFFFFF0); // offset overflow
    assert(!bootElfIsValid(c, 84, 1781828));
    memcpy(c, e, 84), put32(c + 28, 0xFFFFFFF0);
    assert(!bootElfIsValid(c, 84, 1781828));
}

static void testConfig(void)
{
    boot_config_t c;
    char big[400];

    bootConfigDefaults(&c);
    assert(c.autoboot && !c.mx4sio && c.timeoutMs == 10000 && c.pathCount == 4 && c.recoveryCount == 2);
    bootConfigParse(&c, "");
    assert(c.pathCount == 4);
    bootConfigParse(&c, "\xEF\xBB\xBF"
                        "autoboot = 0\r\n#path=no\r\ngarbage\r\n path = mass:/A B.ELF \r\npath=mc0:/B.ELF\r\nmx4sio=1\r\ntimeout_ms=5\npath=");
    assert(!c.autoboot && c.mx4sio && c.timeoutMs == BOOT_TIMEOUT_MIN && c.pathCount == 2);
    assert(!strcmp(c.path[0], "mass:/A B.ELF") && !strcmp(c.path[1], "mc0:/B.ELF"));
    assert(c.recoveryCount == 2);

    memset(big, 'x', sizeof(big));
    memcpy(big, "path=", 5);
    big[399] = 0;
    bootConfigDefaults(&c);
    bootConfigParse(&c, big);
    assert(c.pathCount == 4); // the long path is ignored
    bootConfigParse(&c, "timeout_ms=999999\npath=a\npath=b\npath=c\npath=d\npath=e\npath=f\npath=g\npath=h\npath=i\n");
    assert(c.pathCount == BOOT_MAX_PATHS && c.timeoutMs == BOOT_TIMEOUT_MAX);
}

static void testSearch(void)
{
    boot_config_t c;
    boot_search_t s;
    char found[BOOT_PATH_MAX + 1];

#define PASS(ms) bootSearchPass(&s, (const char(*)[BOOT_PATH_MAX])c.path, c.pathCount, ms, 10000, probe, found)
    bootConfigDefaults(&c);

    // A slow USB drive wins over a memory card copy that is ready at once.
    bootSearchBegin(&s);
    okPath = "mc0:/BOOT/OPL-EVOLUTION.ELF";
    assert(PASS(0) == BOOT_PICK_WAIT && PASS(9000) == BOOT_PICK_WAIT);
    mounted[0] = 1, okPath = "mass0:/OPL-EVOLUTION.ELF";
    assert(PASS(9200) == BOOT_PICK_FOUND && !strcmp(found, okPath));

    // No drive: the memory card copy starts after the timeout.
    mounted[0] = 0, okPath = "mc1:/BOOT/OPL-EVOLUTION.ELF";
    bootSearchBegin(&s);
    assert(PASS(9999) == BOOT_PICK_WAIT && PASS(10000) == BOOT_PICK_FOUND && !strcmp(found, okPath));

    // A drive without the file: a second drive gets the settle time only.
    mounted[0] = 1, okPath = NULL;
    bootSearchBegin(&s);
    assert(PASS(1000) == BOOT_PICK_WAIT && PASS(2999) == BOOT_PICK_WAIT && PASS(3000) == BOOT_PICK_FAILED);
    mounted[1] = 1, okPath = "mass1:/OPL/OPL-EVOLUTION.ELF";
    bootSearchBegin(&s);
    assert(PASS(1000) == BOOT_PICK_WAIT); // path 1 can still appear on a later drive
    assert(PASS(3000) == BOOT_PICK_FOUND && !strcmp(found, okPath));

    // A damaged copy is reported and never started.
    okPath = NULL, badPath = "mass0:/OPL-EVOLUTION.ELF";
    bootSearchBegin(&s);
    PASS(0);
    assert(PASS(2000) == BOOT_PICK_FAILED && s.sawBadElf && !strcmp(s.badPath, badPath));
}

int main(int argc, char *argv[])
{
    testElf();
    testConfig();
    testSearch();

    // Optional: check real build output.
    for (int i = 1; i < argc; i++) {
        static unsigned char head[BOOT_ELF_HEAD];
        FILE *f = fopen(argv[i], "rb");
        size_t n;
        long size;

        assert(f);
        n = fread(head, 1, sizeof(head), f);
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fclose(f);
        assert(bootElfIsValid(head, n, size));
        assert(!bootElfIsValid(head, n, size / 2));
        printf("valid: %s (%ld bytes)\n", argv[i], size);
    }
    puts("boot_core: all tests passed");
    return 0;
}
