include ../../VERSION

CC = g++

DESTDIR ?= /usr
prefix = $(DESTDIR)

RM= rm -f
CP= cp
MKDIR = mkdir -p

appdir= ${prefix}/share/applications/
execdir= ${prefix}/bin/
sharedir= ${prefix}/share/picsimlab/

# Suppose lxrad-config may be installed locally in DESTDIR
export PATH := $(abspath ${execdir}):$(PATH)

ifeq ($(shell uname -s),Darwin)
    LDFLAGS := -Wl,-rpath,@executable_path/../lib
else
    LDFLAGS :=
endif

#lxrad automatic generated block start, don't edit below!

FLAGS =  -D_VERSION_=\"$(VERSION)\" -Wall -g -O2 `lxrad-config --cxxflags` -I../../src/lib

LIBS = `lxrad-config --libs`  

OBJS = ppsterm.o psterm1.o  

#lxrad automatic generated block end, don't edit above!

VPATH = ../../src/lib
OBJS += serial_port.o

exp: all

all: $(OBJS)
	@$(CC) $(FLAGS) $(LDFLAGS) $(OBJS) -opsterm $(LIBS)

%.o: %.cpp 
	@echo "Compiling $<"
	@$(CC) -c $(FLAGS) $< -o $@

run: all
	./psterm

install_app: all
	install -d ${execdir}
	install -m 755 psterm ${execdir}

install: install_app
ifneq ($(shell uname),Darwin)
	install -d ${appdir}
	install -m 644 ../../share/psterm.desktop ${appdir}
endif

uninstall:
	$(RM) -dvf ${execdir}psterm
ifneq ($(shell uname),Darwin)
	$(RM) -dvf ${appdir}psterm.desktop
endif

clean:
	rm -f psterm $(OBJS) core
