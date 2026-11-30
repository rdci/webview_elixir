

ROOT_DIR ?= $(shell elixir -e 'IO.puts(Path.join([:code.root_dir(), "usr", "include"]))')
PRIV_DIR ?= "@loader_path"

all:

ifeq ($(shell uname), Linux)
	make -f Makefile.linux
else
	g++ -O3 -fpic -dynamiclib c_src/include/webview.cc -I./include -DWEBVIEW_BUILD_SHARED  \
	-install_name @rpath/libwebview.dylib \
	-fvisibility=hidden -fvisibility-inlines-hidden -o priv/libwebview.dylib -framework WebKit -ldl
	
	gcc -O3 -fpic -shared -undefined dynamic_lookup -o priv/webview_nif.so c_src/webview_nif.c  \
	-I $(ROOT_DIR) -I c_src/include \
	-Wl,-rpath,$(PRIV_DIR) -L./priv -lwebview
endif

clean:
	rm -rf priv/*
