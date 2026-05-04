# SPDX-FileCopyrightText: 2026 Nathan Williams <nathanwilliams@utexas.edu>
#
# SPDX-License-Identifier: MPL-2.0

.PHONY: all clean \
	install install-dyn-libs install-static-libs install-headers \
	uninstall uninstall-dyn-libs uninstall-static-libs uninstall-headers

V_MAJOR = 1
V_MINOR = 0
VERSION = $(V_MAJOR).$(V_MINOR)
# Override the following 
# NOTE: autoconf could be a better choice here, so we don't assume system dirs
LIB_DIR ?= /usr/lib64
INCLUDE_DIR ?= /usr/include

all: libpfloat.a libpfloat.so.$(VERSION)

clean: 
	$(RM) libpfloat.a libpfloat.so* pfloat.o

pfloat.o: pfloat.c pfloat.h
	$(CC) -c -o $@ -I. -flto -O3 pfloat.c -fPIC  -g

libpfloat.a: pfloat.o
	$(AR) -Prcs $@ $^

libpfloat.so.$(VERSION): pfloat.o
	$(CC) -shared -o $@ $^ -Wl,-soname,$@

install: install-dyn-libs install-headers

install-dyn-libs: libpfloat.so.$(VERSION) 
	cp libpfloat.so.$(VERSION) $(LIB_DIR)/libpfloat.so.$(VERSION)
	ln -s $(LIB_DIR)/libpfloat.so.$(VERSION) $(LIB_DIR)/libpfloat.so.$(V_MAJOR)
	ln -s $(LIB_DIR)/libpfloat.so.$(V_MAJOR) $(LIB_DIR)/libpfloat.so

install-static-libs: libpfloat.a
	cp $^ $(LIB_DIR)/$^

install-headers: pfloat.h
	cp pfloat.h $(INCLUDE_DIR)/pfloat.h

uninstall: uninstall-dyn-libs uninstall-headers

uninstall-dyn-libs:
	$(RM) $(LIB_DIR)/libpfloat.so*
	
uninstall-headers:
	$(RM) $(INCLUDE_DIR)/pfloat.h

