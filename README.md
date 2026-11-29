# APEX-DOS

A small text-based operating system, a companion to [ApexOS](https://github.com/ApexStudiosOfficial/ApexOS).
APEX-DOS is built on FreeDOS: its kernel, command interpreter (FreeCOM) and utilities, renamed and set up the
way MS-DOS 6.22 was: two 1.44 MB floppy disks and a blue text-mode Setup.

It's meant for the PCs of the mid-1990s (an i486 with 8 MB of RAM), and runs in VirtualBox, VMware, PCem/86Box,
QEMU and ApexOS's Apex Internal PC. Apex97, a 16-bit desktop in the style of Windows 95, runs on top of it.

## The disks

| Disk | What's on it |
| --- | --- |
| `APEXDOS1.IMG` | Disk 1, the startup disk: the kernel, COMMAND.COM, Setup, FDISK, FORMAT, SYS, HIMEMX, EDIT, MEM, HELP |
| `APEXDOS2.IMG` | Disk 2: SCANDISK, XCOPY, MORE, FIND, SORT, FC, COMP, ATTRIB, CHOICE, DELTREE, LABEL, MOVE, TREE, CTMOUSE |

Start the PC from Disk 1 and Setup runs by itself: it partitions a new hard disk (restarting once), formats
drive C, copies the files to `C:\APEXDOS` (asking for Disk 2), makes C: bootable and writes `CONFIG.SYS` and
`AUTOEXEC.BAT`. Disk 1 is also a rescue disk: press F3 to leave Setup.

## Building

On Linux (x86-64), with NASM, Python 3, gcc, make, git and curl:

```sh
./tools/get-toolchain.sh   # once: OpenWatcom v2, JWasm and UPX into ./toolchain
./build.sh                 # build/disks/APEXDOS1.IMG, APEXDOS2.IMG and build/APEX-DOS-1.0-Floppies.zip
```

## What's where

| Folder | |
| --- | --- |
| `src/kernel` | the FreeDOS kernel (KERNEL.SYS, SYS.COM, the boot sectors); APEX-DOS starts quietly ("Starting APEX-DOS...") |
| `src/command` | FreeCOM, the command interpreter; `VER` says APEX-DOS |
| `src/utils` | the FreeDOS utilities; EDIT is built with OpenWatcom through `edit/source/tccompat.h`, FORMAT gets the `msghlpr` file its source is missing |
| `src/apex` | APEX-DOS's own: SETUP, TREE, HELP and SCANDISK (Apex ScanDisk: checks and fixes FAT12/16/32 drives) |
| `disks` | Disk 1's CONFIG.SYS and AUTOEXEC.BAT, and the README on the disks |
| `tools` | `mkfloppy.py` (makes the FAT12 disk images), `get-toolchain.sh` |

## Licence

APEX-DOS is free software under the GNU General Public License, version 2 or later (see `COPYING`). The FreeDOS
parts are by their authors: the kernel by Pat Villani and the FreeDOS project, FreeCOM by Tim Norman and others,
and each utility by the people named in its folder. See <https://www.freedos.org>.
