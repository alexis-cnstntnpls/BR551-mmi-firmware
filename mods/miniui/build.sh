#!/bin/sh
# build.sh QT ROOTFS SPSDK SORTIE : recompile libminiui.so (inutile pour simplement construire un firmware).
# -z now : la resolution tardive des symboles corrompt les arguments de certains appels Qt avec cette glibc.
#   QT      : include/ produit par syncqt sur les sources de Qt 5.3.2, avec le qconfig.h de ce dossier dans QtCore/
#   ROOTFS, SPSDK : partitions extraites, pour lier avec les bibliotheques exactes de la box
set -eu
cd "$(dirname "$0")"
arm-linux-gnueabihf-g++ -std=gnu++11 -O2 -s -shared -fPIC -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -mthumb -w \
  -U_TIME_BITS -U_FILE_OFFSET_BITS -fno-stack-protector -DQT_NO_DEBUG \
  -I"$1" -I"$1/QtCore" -I"$1/QtGui" -I"$1/QtWidgets" ${SRC:-miniui.cpp} -o "$4" -nostdlib -L"$3/qt/lib" -L"$2/lib" \
  -Wl,-z,now -Wl,--allow-shlib-undefined -l:libQt5Widgets.so.5 -l:libQt5Gui.so.5 -l:libQt5Core.so.5 \
  -l:libstdc++.so.6 -l:libgcc_s.so.1 -l:libc.so.6 -l:libdl.so.2 -l:libm.so.6
