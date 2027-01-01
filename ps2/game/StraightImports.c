// What Straight.c needs of the console's other modules
#include <bdm.h>
#include <intrman.h>
#include <iomanX.h>
#include <irx.h>
#include <sysclib.h>
#include <sysmem.h>

bdm_IMPORTS_start
I_bdm_get_bd
bdm_IMPORTS_end

intrman_IMPORTS_start
I_CpuSuspendIntr
I_CpuResumeIntr
intrman_IMPORTS_end

iomanX_IMPORTS_start
I_iomanX_open
I_iomanX_close
I_iomanX_read
I_iomanX_lseek
I_iomanX_ioctl2
I_AddDrv
iomanX_IMPORTS_end

sysclib_IMPORTS_start
I_memcmp
I_memcpy
I_memset
sysclib_IMPORTS_end

sysmem_IMPORTS_start
I_AllocSysMemory
I_FreeSysMemory
sysmem_IMPORTS_end
