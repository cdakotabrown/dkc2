#!/bin/sh
# gcc with the address and undefined behaviour sanitizers for everything but the translated code (packaging/compare_builds.py)
case "$*" in
*build/pc/gen/*) exec gcc "$@" ;;
*) exec gcc -fsanitize=address,undefined -fno-omit-frame-pointer "$@" ;;
esac
