#!/bin/sh
# sdl2-config for the Linux package (pc/window.mk): the static SDL2 that packaging/linux/build_sdl2.sh puts into build/sdl2-linux
S=${SDL2_LINUX:-build/sdl2-linux}
case "$1" in
--cflags) echo "-I$S/include/SDL2 -D_REENTRANT" ;;
--libs) echo "$S/lib/libSDL2.a -pthread -ldl" ;;
esac
