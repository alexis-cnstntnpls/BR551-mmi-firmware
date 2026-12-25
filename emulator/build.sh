#!/bin/sh
# Build the ARM helper library against the box's own glibc 2.30.
# usage: build.sh ROOTFS_DIR SPSDK_DIR OUT_DIR
set -e
here=$(cd "$(dirname "$0")" && pwd); lib=$1/lib; sdk=$2/lib; out=$3
X=${CROSS:-arm-linux-gnueabihf-}

# Client classes that assert when their daemon is absent. Every method returns
# 0, or an empty std::string for the [abi:cxx11] ones.
stub() { # stub LIB CLASS
    ${X}nm -D --defined-only "$sdk/$1" | awk '{print $3}' | grep "$2" |
        grep -vE '4self|[CD][0-9]Ev$|^_ZT[VTIS]N' |
        while read -r s; do
            case $s in *B5cxx11*) t=ret_str ;; *) t=ret_zero ;; esac
            printf '.global %s\n.thumb_set %s,%s\n' "$s" "$s" "$t"
        done
}
{
    printf '.syntax unified\n.thumb\n.text\n.type ret_zero,%%function\nret_zero: movs r0, #0\n bx lr\n'
    printf '.type ret_str,%%function\nret_str: add r2, r0, #8\n str r2, [r0]\n movs r2, #0\n str r2, [r0, #4]\n str r2, [r0, #8]\n bx lr\n'
    stub libwifi_client.so 7network11WifiManager
    stub libnetwork_client.so 7network14NetworkManager
    printf '.section .note.GNU-stack,"",%%progbits\n'
} > "$out/stubs.s"

${X}gcc -O1 -Wall -fPIC -shared -fno-stack-protector -U_FORTIFY_SOURCE \
    -U_TIME_BITS -U_FILE_OFFSET_BITS -nostdlib -o "$out/hwshim.so" \
    "$here/hwshim.c" "$out/stubs.s" "$lib/libc.so.6" "$lib/ld-linux-armhf.so.3" "$lib/libdl.so.2" "$lib/libpthread.so.0" -lgcc
rm "$out/stubs.s"
