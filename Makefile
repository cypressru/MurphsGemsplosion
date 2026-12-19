GDK ?= /opt/toolchains/mars/m68k-elf

include $(GDK)/makefile.gen

# rescomp generates res/resources.h; without this, make -j can compile C files before it exists.
$(filter $(OUT)/$(SRC)/%,$(OBJS)): | $(OUT)/$(RES)/resources.o
