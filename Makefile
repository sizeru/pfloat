# SPDX-FileCopyrightText: 2026 Nathan Williams <nathanwilliams@utexas.edu>
#
# SPDX-License-Identifier: MPL-2.0

.PHONY: all clean
V_MAJOR=1
V_MINOR=0
VERSION=$(V_MAJOR).$(V_MINOR)
#NOTE: autoconf could be a better choice here, so we don't assume system dirs
LIB_DIR=/usr/lib64
INCLUDE_DIR=/usr/include

all: libpfloat.a libpfloat.so.$(VERSION)

clean: 
	$(RM) libpfloat.a libpfloat.so* pfloat.o

pfloat.o: pfloat.c pfloat.h
	$(CC) -c -o $@ -I. -flto -O3 pfloat.c -fPIC  -g

libpfloat.a: pfloat.o
	$(AR) -Prcs $@ $^

libpfloat.so.$(VERSION): pfloat.o
	$(CC) -shared -o $@ $^ -Wl,-soname,$@

install: libpfloat.so.$(VERSION) pfloat.h
	cp pfloat.h $(INCLUDE_DIR)/pfloat.h
	cp libpfloat.so.$(VERSION) $(LIB_DIR)/libpfloat.so.$(VERSION)
	ln -s $(LIB_DIR)/libpfloat.so.$(VERSION) $(LIB_DIR)/libpfloat.so.$(V_MAJOR)
	ln -s $(LIB_DIR)/libpfloat.so.$(V_MAJOR) $(LIB_DIR)/libpfloat.so

uninstall:
	$(RM) $(LIB_DIR)/libpfloat.so* $(INCLUDE_DIR)/pfloat.h

