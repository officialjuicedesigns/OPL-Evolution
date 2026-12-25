# OPL-EVO-BOOT.ELF: starts OPL Evolution from external storage.
#   make -C boot        build (needs PS2SDK)
#   make -C boot test   host tests (needs only a C compiler). TEST_ELFS="a.ELF" also checks packed files.

BOOT_VERSION = 0.1.0
OUT = OPL-EVO-BOOT.ELF

IRX_SRC_iomanx = iomanX
IRX_SRC_filexio = fileXio
IRX_SRC_sio2man = freesio2
IRX_SRC_padman = freepad
IRX_SRC_mcman = mcman
IRX_SRC_mcserv = mcserv
IRX_SRC_bdm = bdm
IRX_SRC_bdmfs_fatfs = bdmfs_fatfs
IRX_SRC_usbd = usbd_mini
IRX_SRC_usbmass_bd = usbmass_bd_mini
IRX_SRC_mx4sio_bd = mx4sio_bd_mini
IRXS = iomanx filexio sio2man padman mcman mcserv bdm bdmfs_fatfs usbd usbmass_bd mx4sio_bd

EE_BIN = boot.elf
EE_OBJS = main.o boot_core.o $(IRXS:%=irx_%.o)
EE_LIBS = -lelf-loader-nocolour -lfileXio -lpadx -lpatches -ldebug
EE_OPTFLAGS = -Os
EE_CFLAGS = -DBOOT_VERSION=\"$(BOOT_VERSION)\" -ffunction-sections -fdata-sections
EE_LDFLAGS = -Wl,--gc-sections
NEWLIB_NANO = 1

.PHONY: all clean test
all: $(OUT)

$(OUT): $(EE_BIN)
	$(EE_STRIP) -o boot_stripped.elf $<
	ps2-packer boot_stripped.elf $@ > /dev/null

main.o boot_core.o: boot_core.h

.SECONDEXPANSION:
irx_%.c: $(PS2SDK)/iop/irx/$$(IRX_SRC_$$*).irx
	$(PS2SDK)/bin/bin2c $< $@ $*_irx

test:
	cc -std=gnu11 -Wall -Wextra -Werror -fsanitize=address,undefined -g -o tests/test_boot_core tests/test_boot_core.c boot_core.c
	./tests/test_boot_core $(TEST_ELFS)

clean:
	rm -f $(EE_BIN) boot_stripped.elf $(OUT) $(EE_OBJS) irx_*.c tests/test_boot_core

ifdef PS2SDK
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
endif
