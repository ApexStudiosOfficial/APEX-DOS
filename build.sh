#!/bin/bash
# build.sh - builds APEX-DOS: the kernel, the command interpreter, the utilities and Setup, then
# the floppy disk images and a zip of them.
#
#   ./tools/get-toolchain.sh      once: OpenWatcom, JWasm and UPX into ./toolchain
#   ./build.sh                    everything, into build/
#   ./build.sh clean
#
# The sources are copied to build/obj and built there, so src/ stays as it is.
set -e
ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"
VERSION=1.0
if [ "$1" = clean ]; then rm -rf build; exit 0; fi

TOOLS="${TOOLS:-$ROOT/toolchain}"
export WATCOM="$TOOLS/ow"
export PATH="$WATCOM/binl64:$TOOLS/upx:$TOOLS/jwasm:$PATH"
export INCLUDE="$WATCOM/h"
JWASM="$TOOLS/jwasm/jwasm"
for t in wcc wlink nasm upx python3; do command -v $t >/dev/null || { echo "build.sh: $t is missing (run tools/get-toolchain.sh)"; exit 1; }; done
[ -x "$JWASM" ] || { echo "build.sh: JWasm is missing (run tools/get-toolchain.sh)"; exit 1; }

OBJ="$ROOT/build/obj"
OUT="$ROOT/build/files"          # every file that goes on the disks
rm -rf "$OBJ" "$OUT" && mkdir -p "$OBJ" "$OUT"
cp -r src/. "$OBJ/"
log() { echo "  $1"; }
q() { "$@" >"$OBJ/last.log" 2>&1 || { cat "$OBJ/last.log" | tail -30; echo "build.sh: failed: $*"; exit 1; }; }
WCL="wcl -q -bt=dos -os -s"

echo "APEX-DOS $VERSION"
# ------------------------------------------------------------ the kernel (FreeDOS), SYS and the boot sectors
log "kernel"
( cd "$OBJ/kernel" && q make all COMPILER=owlinux XCPU=386 XFAT=32 XUPX="upx --8086 --best" )
cp "$OBJ/kernel/bin/kernel.sys" "$OUT/KERNEL.SYS"
cp "$OBJ/kernel/bin/sys.com" "$OUT/SYS.COM"
# ------------------------------------------------------------ the command interpreter (FreeCOM)
log "command interpreter"
( cd "$OBJ/command" && [ -f config.mak ] || cp config.std config.mak; q env COMPILER=watcom ./build.sh )
cp "$OBJ/command/command.com" "$OUT/COMMAND.COM"
# ------------------------------------------------------------ the utilities
log "utilities"
U="$OBJ/utils"
for t in find more choice label sort move fc; do
    ( cd "$U/$t" && sed -i 's/^export UPXARGS=.*/export UPXARGS=true/' build.sh && q env COMPILER=watcom sh build.sh )
    cp "$U/$t/src/$t.exe" "$OUT/$(echo $t | tr a-z A-Z).EXE"
done
( cd "$U/fdisk/source/fdisk" && q wmake -h ) && cp "$U/fdisk/source/fdisk/fdisk.exe" "$OUT/FDISK.EXE"
( cd "$U/mem/source" && q $WCL -ms -j -oahls -fe=mem.exe mem.c prf.c kitten.c ) && cp "$U/mem/source/mem.exe" "$OUT/MEM.EXE"
( cd "$U/xcopy/source" && q $WCL -ms -fe=xcopy.exe xcopy.c prf.c kitten.c ) && cp "$U/xcopy/source/xcopy.exe" "$OUT/XCOPY.EXE"
( cd "$U/format" && q $WCL -wx -0 -mc -fpc -zp1 -fe=format.exe createfs.c floppy.c hdisk.c main.c savefs.c bcread.c \
      prf.c userint.c driveio.c getopt.c init.c recordbc.c uformat.c msghlpr.c kitten.c ) && cp "$U/format/format.exe" "$OUT/FORMAT.EXE"
( cd "$U/attrib" && for f in *.H *.INC; do ln -sf $f $(echo $f | tr A-Z a-z); done && q $WCL -ms -fe=attrib.exe ATTRIB.C ) \
    && cp "$U/attrib/attrib.exe" "$OUT/ATTRIB.EXE"
( cd "$U/comp" && q nasm -O2 -o comp.com comp.asm ) && cp "$U/comp/comp.com" "$OUT/COMP.COM"
( cd "$U/deltree" && q nasm -f bin -o deltree.com deltree.asm ) && cp "$U/deltree/deltree.com" "$OUT/DELTREE.COM"
( cd "$U/himemx" && q "$JWASM" -mz -nologo -Fo=himemx.exe HimemX.asm ) && cp "$U/himemx/himemx.exe" "$OUT/HIMEMX.EXE"
# CTMOUSE keeps some of its variables in its PSP, below 100h: JWasm's raw output starts at the lowest
# of them, so the zeros before the program's first instruction (its jump at 100h) are cut off
( cd "$U/mouse" && q "$JWASM" -mt -bin -nologo -Fo=ctmouse.bin ctmouse.asm \
    && python3 -c "import sys; d=open('ctmouse.bin','rb').read(); open('ctmouse.com','wb').write(d[len(d)-len(d.lstrip(b'\\0')):])" ) \
    && cp "$U/mouse/ctmouse.com" "$OUT/CTMOUSE.COM"
# EDIT (FreeDOS Edit, a Turbo C program, built with OpenWatcom through tccompat.h)
(
    cd "$U/edit/source" && mkdir -p ../o
    for f in *.c; do
        case $f in huffc.c|htree.c|fixhelp.c) continue;; esac
        q wcc -q -bt=dos -ml -os -zp1 -DBUILD_FULL_DFLAT -DWATCOM=1 -DMSC=0 -fi=tccompat.h -fo=../o/${f%.c}.obj $f
    done
    cd ../o
    q wlink system dos option quiet option stack=8k name edit.exe file { $(ls *.obj | tr '\n' ' ') }
) && cp "$U/edit/o/edit.exe" "$OUT/EDIT.EXE"
# ------------------------------------------------------------ APEX-DOS's own: Setup, TREE, HELP
log "Setup, TREE, HELP and ScanDisk"
( cd "$OBJ/apex" && q $WCL -ms -fe=setup.exe setup.c && q $WCL -ms -fe=tree.exe tree.c && q $WCL -ms -fe=help.exe help.c && q $WCL -ml -fe=scandisk.exe scandisk.c )
cp "$OBJ/apex/setup.exe" "$OUT/SETUP.EXE"; cp "$OBJ/apex/tree.exe" "$OUT/TREE.EXE"; cp "$OBJ/apex/help.exe" "$OUT/HELP.EXE"; cp "$OBJ/apex/scandisk.exe" "$OUT/SCANDISK.EXE"
# ------------------------------------------------------------ smaller programs (not the drivers, the kernel or COMMAND.COM)
log "compressing"
for f in "$OUT"/*.EXE; do
    case $(basename $f) in HIMEMX.EXE) continue;; esac
    upx -qq --8086 --best "$f" >/dev/null 2>&1 || true
done
# ------------------------------------------------------------ the disks
log "floppy disks"
DISKS="$ROOT/build/disks"
rm -rf "$DISKS" && mkdir -p "$DISKS"
STAGE="$OBJ/stage" && rm -rf "$STAGE" && mkdir -p "$STAGE"
cp disks/* "$STAGE/"
cp "$OUT"/* "$STAGE/"
echo "APEX-DOS $VERSION Disk 1" > "$STAGE/DISK1.TAG"
echo "APEX-DOS $VERSION Disk 2" > "$STAGE/DISK2.TAG"
# which disk each program is on; Setup copies them in this order (R: the root of C:, D: C:\APEXDOS)
DISK1="FDISK.EXE FORMAT.EXE SYS.COM HIMEMX.EXE EDIT.EXE MEM.EXE HELP.EXE"
DISK2="SCANDISK.EXE XCOPY.EXE MORE.EXE FIND.EXE SORT.EXE FC.EXE COMP.COM ATTRIB.EXE CHOICE.EXE DELTREE.COM LABEL.EXE MOVE.EXE TREE.EXE CTMOUSE.COM README.TXT"
{
    echo "; SETUP.INF - the APEX-DOS $VERSION files: disk,name,R (root of C:) or D (the APEX-DOS folder),size"
    echo "[files]"
    for f in $DISK1; do echo "1,$f,D,$(stat -c %s "$STAGE/$f")"; done
    for f in $DISK2; do echo "2,$f,D,$(stat -c %s "$STAGE/$f")"; done
} | sed 's/$/\r/' > "$STAGE/SETUP.INF"
( cd "$STAGE" && for f in CONFIG.SYS AUTOEXEC.BAT README.TXT; do sed -i 's/\r*$/\r/' $f; done )
S="$STAGE"
python3 tools/mkfloppy.py "$DISKS/APEXDOS1.IMG" --label "APEXDOS 1" --boot "$OBJ/kernel/boot/fat12com.bin" \
    "$S/KERNEL.SYS" "$S/COMMAND.COM" "$S/CONFIG.SYS" "$S/AUTOEXEC.BAT" "$S/DISK1.TAG" "$S/SETUP.EXE" "$S/SETUP.INF" \
    $(for f in $DISK1; do echo "$S/$f"; done)
python3 tools/mkfloppy.py "$DISKS/APEXDOS2.IMG" --label "APEXDOS 2" "$S/DISK2.TAG" $(for f in $DISK2; do echo "$S/$f"; done)
( cd "$DISKS" && cp "$ROOT/disks/README.TXT" README.TXT && sed -i 's/\r$//' README.TXT && rm -f "../APEX-DOS-$VERSION-Floppies.zip" \
    && python3 -c "import zipfile,sys; z=zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED); [z.write(f) for f in sys.argv[2:]]" \
       "../APEX-DOS-$VERSION-Floppies.zip" APEXDOS1.IMG APEXDOS2.IMG README.TXT )
echo "Done: build/disks/APEXDOS1.IMG, APEXDOS2.IMG and build/APEX-DOS-$VERSION-Floppies.zip"
