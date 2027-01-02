// What Chip.c needs of the console's other modules
#include <intrman.h>
#include <irx.h>
#include <libsd.h>
#include <sifcmd.h>
#include <sysclib.h>
#include <thbase.h>

intrman_IMPORTS_start
I_CpuSuspendIntr
I_CpuResumeIntr
intrman_IMPORTS_end

libsd_IMPORTS_start
I_sceSdSetParam
I_sceSdGetParam
I_sceSdSetSwitch
I_sceSdSetAddr
I_sceSdVoiceTrans
I_sceSdVoiceTransStatus
libsd_IMPORTS_end

sifcmd_IMPORTS_start
I_sceSifInitRpc
I_sceSifRegisterRpc
I_sceSifSetRpcQueue
I_sceSifRpcLoop
sifcmd_IMPORTS_end

sysclib_IMPORTS_start
I_memcpy
I_memset
sysclib_IMPORTS_end

thbase_IMPORTS_start
I_CreateThread
I_StartThread
I_GetThreadId
I_DelayThread
I_GetSystemTime
thbase_IMPORTS_end
