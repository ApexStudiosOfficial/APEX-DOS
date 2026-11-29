APEX-DOS 1.0
============

APEX-DOS is a small text-based operating system, a companion to ApexOS.
It's built on FreeDOS: the FreeDOS kernel and command interpreter (FreeCOM)
and the FreeDOS utilities, with APEX-DOS's own Setup, TREE, HELP and ScanDisk.

The disks
---------
  APEXDOS1.IMG   Disk 1: the startup disk, with Setup (1.44 MB)
  APEXDOS2.IMG   Disk 2: the rest of the programs (1.44 MB)

Installing
----------
1. Make a virtual machine (or use a real or emulated PC):
     VirtualBox: Other / DOS, 32 MB RAM or less is plenty, a 500 MB hard disk.
     VMware:     Other / MS-DOS.
     PCem/86Box: any 386 or 486 machine with a 1.44 MB drive A: and an IDE hard disk.
     Apex Internal PC (in ApexOS): a new machine with a floppy drive and a hard disk.
   APEX-DOS was made for a PC like an i486 with 8 MB of RAM, but it runs on a 386.
2. Put APEXDOS1.IMG in floppy drive A: and start the computer from it.
3. Setup starts by itself. Press ENTER and follow the screens:
     - a new hard disk is set up for you, and the computer restarts once
       (leave Disk 1 in the drive);
     - drive C is formatted;
     - Setup asks for Disk 2 (APEXDOS2.IMG) when it needs it.
4. Take the disk out of drive A: and restart. APEX-DOS starts from drive C.

Type HELP at the C:\> prompt for the list of commands, and EDIT to write
text files. Disk 1 also works as a rescue disk: press F3 to leave Setup.

Credits and licence
-------------------
The FreeDOS kernel (Pat Villani and the FreeDOS project), FreeCOM (Tim Norman
and others), FDISK, FORMAT, EDIT, XCOPY, MEM, FIND, MORE, SORT, FC, COMP,
CHOICE, LABEL, MOVE, ATTRIB, DELTREE, HIMEMX and CTMOUSE are FreeDOS programs
by their authors (www.freedos.org). APEX-DOS is free software under the GNU
General Public License, version 2 or later; the source is at
https://github.com/ApexStudiosOfficial/APEX-DOS.
