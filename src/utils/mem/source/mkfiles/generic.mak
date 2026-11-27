# Perl is needed if you want to rebuild the mem_<lang>.exe binaries
PERL      = perl

UPX = true

COMPILER = watcom
#COMPILER  = turbocpp

!include "mkfiles\$(COMPILER).mak"
