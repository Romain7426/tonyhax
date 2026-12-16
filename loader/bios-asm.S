
.text
.align 4

##########
# EXTRAS #
##########

.global FakeEnqueueCdIntr
FakeEnqueueCdIntr:
	lw $31, 0x14($29)
	addi $29, 0x18
	jr $31

############
# SYSCALLS #
############

.global EnterCriticalSection
EnterCriticalSection:
	li $4, 0x01
	syscall
	jr $31

.global ExitCriticalSection
ExitCriticalSection:
	li $4, 0x02
	syscall
	jr $31

###############
# A-FUNCTIONS #
###############

.global todigit
todigit:
	li $9, 0x0A
	j 0xA0

.global strcmp
strcmp:
	li $9, 0x17
	j 0xA0

.global strncmp
strncmp:
	li $9, 0x18
	j 0xA0

.global strcpy
strcpy:
	li $9, 0x19
	j 0xA0

.global strlen
strlen:
	li $9, 0x1B
	j 0xA0

.global strchr
strchr:
	li $9, 0x1E
	j 0xA0

.global memcpy
memcpy:
	li $9, 0x2A
	j 0xA0

.global DoExecute
DoExecute:
	# Pepsiman (J) crashes if $21 is not zero
	# The BIOS leaves them $17-s6 zeroed, so we'll do the same
	li $17, 0
	li $18, 0
	li $19, 0
	li $20, 0
	li $21, 0
	li $22, 0
	li $9, 0x43
	j 0xA0

.global FlushCache
FlushCache:
	li $9, 0x44
	j 0xA0

.global init_a0_b0_c0_vectors
init_a0_b0_c0_vectors:
	li $9, 0x45
	j 0xA0

.global GPU_dw
GPU_dw:
	li $9, 0x46
	j 0xA0

.global SendGP1Command
SendGP1Command:
	li $9, 0x48
	j 0xA0

.global GPU_cw
GPU_cw:
	li $9, 0x49
	j 0xA0

.global GPU_cwp
GPU_cwp:
	li $9, 0x4A
	j 0xA0

.global LoadAndExecute
LoadAndExecute:
	li $9, 0x51
	j 0xA0

.global CdInit
CdInit:
	li $9, 0x54
	j 0xA0

.global SetConf
SetConf:
	li $9, 0x9C
	j 0xA0

.global CdReadSector
CdReadSector:
	li $9, 0xA5
	j 0xA0

.global CdGetLbn
CdGetLbn:
	li $9, 0xA4
	j 0xA0

.global SetMemSize
SetMemSize:
	li $9, 0x9F
	j 0xA0






	
###############
# B-FUNCTIONS #
###############

.global SetDefaultExitFromException
SetDefaultExitFromException:
	li $9, 0x18
	j 0xB0

.global FileOpen
FileOpen:
	li $9, 0x32
	j 0xB0

.global FileRead
FileRead:
	li $9, 0x34
	j 0xB0

.global FileClose
FileClose:
	li $9, 0x36
	j 0xB0

.global FormatDevice
FormatDevice:
	li $9, 0x41
	j 0xB0

.global GetLastError
GetLastError:
	li $9, 0x54
	j 0xB0

.global GetC0Table
GetC0Table:
	li $9, 0x56
	j 0xB0

.global GetB0Table
GetB0Table:
	li $9, 0x57
	j 0xB0



	
###############
# C-FUNCTIONS #
###############

.global InstallExceptionHandlers
InstallExceptionHandlers:
	li $9, 0x07
	j 0xC0

.global InstallDevices
InstallDevices:
	li $9, 0x12
	j 0xC0

.global AdjustA0Table
AdjustA0Table:
	li $9, 0x1C
	j 0xC0
































	.global DesactiverIRQs
DesactiverIRQs:
mfc0 $2, $12        # Charger C0.Status
and $2, $2, 0xFFFD  # Effacer bit 1 (IE)
mtc0 $2, $12        # Réécrire   

	.global ReactiverIRQs
ReactiverIRQs:
mfc0 $2, $12
ori $2, $2, 0x2     # Set bit 1 (IE)
mtc0 $2, $12   

/* ============================================================
   Table A0 - dispatcher Ã  0xA0
   ============================================================ */


	.global _open
_open:
li $9,0x00
j 0xA0
.global _lseek
_lseek:
li $9,0x01
j 0xA0
.global _read
_read:
li $9,0x02
j 0xA0
.global _write
_write:
li $9,0x03
j 0xA0
.global _close
_close:
li $9,0x04
j 0xA0
.global _ioctl
_ioctl:
li $9,0x05
j 0xA0
.global _exit
_exit:
li $9,0x06
	j 0xA0
.global _isatty
_isatty:
li $9,0x07
j 0xA0
.global _getc
_getc:
li $9,0x08
j 0xA0
.global _putc
_putc:
li $9,0x09
j 0xA0
.global _todigit
_todigit:
li $9,0x0A
j 0xA0
.global _strtoul
_strtoul:
li $9,0x0C
j 0xA0
.global _strtol
_strtol:
li $9,0x0D
j 0xA0
.global _abs
_abs:
li $9,0x0E
j 0xA0
.global _labs
_labs:
li $9,0x0F
j 0xA0
.global _atoi
_atoi:
li $9,0x10
j 0xA0
.global _atol
_atol:
li $9,0x11
j 0xA0
.global _strcat
_strcat:
li $9,0x15
j 0xA0
.global _strncat
_strncat:
li $9,0x16
j 0xA0
.global _strcmp
_strcmp:
li $9,0x17
j 0xA0
.global _strncmp
_strncmp:
li $9,0x18
j 0xA0
.global _strcpy
_strcpy:
li $9,0x19
j 0xA0
.global _strncpy
_strncpy:
li $9,0x1A
j 0xA0
.global _strlen
_strlen:
li $9,0x1B
j 0xA0
.global _index
_index:
li $9,0x1C
j 0xA0
.global _rindex
_rindex:
li $9,0x1D
j 0xA0
.global _strchr
_strchr:
li $9,0x1E
j 0xA0
.global _strrchr
_strrchr:
li $9,0x1F
j 0xA0
.global _strpbrk
_strpbrk:
li $9,0x20
j 0xA0
.global _strspn
_strspn:
li $9,0x21
j 0xA0
.global _strcspn
_strcspn:
li $9,0x22
j 0xA0
.global _strtok
_strtok:
li $9,0x23
j 0xA0
.global _strstr
_strstr:
li $9,0x24
j 0xA0
.global _toupper
_toupper:
li $9,0x25
j 0xA0
.global _tolower
_tolower:
li $9,0x26
j 0xA0
.global _bcopy
_bcopy:
li $9,0x27
j 0xA0
.global _bzero
_bzero:
li $9,0x28
j 0xA0
.global _bcmp
_bcmp:
li $9,0x29
j 0xA0
.global _memcpy
_memcpy:
li $9,0x2A
j 0xA0
.global _memset
_memset:
li $9,0x2B
j 0xA0
.global _memmove
_memmove:
li $9,0x2C
j 0xA0
.global _memcmp
_memcmp:
li $9,0x2D
j 0xA0
.global _memchr
_memchr:
li $9,0x2E
j 0xA0
.global _rand
_rand:
li $9,0x2F
j 0xA0
.global _srand
_srand:
li $9,0x30
j 0xA0
.global _qsort
_qsort:
li $9,0x31
j 0xA0
.global _malloc
_malloc:
li $9,0x33
j 0xA0
.global _free
_free:
li $9,0x34
j 0xA0
.global _lsearch
_lsearch:
li $9,0x35
j 0xA0
.global _bsearch
_bsearch:
li $9,0x36
j 0xA0
.global _InitHeap
I_InitHeap:
li $9,0x39
j 0xA0
.global _CdlInit
_CdlInit:
li $9,0x62
j 0xA0
.global _CdlInit2
_CdlInit2:
li $9,0x63
j 0xA0
.global _CdlInit3
_CdlInit3:
li $9,0x64
j 0xA0
.global _CdlMain
_CdlMain:
li $9,0x65
j 0xA0
.global _CdlStop
_CdlStop:
li $9,0x66
j 0xA0
.global _CdlPause
_CdlPause:
li $9,0x67
j 0xA0
.global _CdlNop
_CdlNop:
li $9,0x68
j 0xA0
.global _CdlGetCdlstat
_CdlGetCdlstat:
li $9,0x69
j 0xA0
.global _CdlGetToc
_CdlGetToc:
li $9,0x6A
j 0xA0
.global _CdlReadTOC
_CdlReadTOC:
li $9,0x6B
j 0xA0
.global _CdlReadN
_CdlReadN:
li $9,0x6C
j 0xA0
.global _CdlRead
_CdlRead:
li $9,0x6D
j 0xA0
.global _CdlRead2
_CdlRead2:
li $9,0x6E
j 0xA0
.global _CdlReadC
_CdlReadC:
li $9,0x6F
j 0xA0
.global _CdlSearch
_CdlSearch:
li $9,0x70
j 0xA0
.global _CdlStandby
_CdlStandby:
li $9,0x71
j 0xA0
.global _CdlSetMain
_CdlSetMain:
li $9,0x72
j 0xA0
.global _WarmBoot
_WarmBoot:
li $9,0xA0
	j 0xA0
.global _card_info
_card_info:
li $9,0xAB
j 0xA0
.global _card_load
_card_load:
li $9,0xAC
j 0xA0
.global _card_save
_card_save:
li $9,0xAD
j 0xA0
.global _card_delete
_card_delete:
li $9,0xAE
j 0xA0
.global _card_read
_card_read:
li $9,0xAF
j 0xA0
.global _card_write
_card_write:
li $9,0xB0
j 0xA0
.global _card_status
_card_status:
li $9,0xB1
j 0xA0
.global _card_wait
_card_wait:
li $9,0xB2
j 0xA0

	
/* ============================================================
   Table B0 - dispatcher Ã  0xB0
   ============================================================ */

.global _alloc_kernel_memory
_alloc_kernel_memory:
li $9,0x00
j 0xB0
.global _free_kernel_memory
_free_kernel_memory:
li $9,0x01
j 0xB0
.global _init_timer
_init_timer:
li $9,0x02
j 0xB0
.global _get_timer
_get_timer:
li $9,0x03
j 0xB0
.global _enable_timer_irq
_enable_timer_irq:
li $9,0x04
j 0xB0
.global _disable_timer_irq
_disable_timer_irq:
li $9,0x05
j 0xB0
.global _restart_timer
_restart_timer:
li $9,0x06
j 0xB0
.global _DeliverEvent
_DeliverEvent:
li $9,0x07
j 0xB0
.global _OpenEvent
_OpenEvent:
li $9,0x08
j 0xB0
.global _CloseEvent
_CloseEvent:
li $9,0x09
j 0xB0
.global _WaitEvent
_WaitEvent:
li $9,0x0A
j 0xB0
.global _TestEvent
_TestEvent:
li $9,0x0B
j 0xB0
.global _EnableEvent
_EnableEvent:
li $9,0x0C
j 0xB0
.global _DisableEvent
_DisableEvent:
li $9,0x0D
j 0xB0
.global _OpenThread
_OpenThread:
li $9,0x0E
j 0xB0
.global _CloseThread
_CloseThread:
li $9,0x0F
j 0xB0
.global _ChangeThread
_ChangeThread:
li $9,0x10
j 0xB0
.global _InitPad
_InitPad:
li $9,0x12
j 0xB0
.global _StartPad
_StartPad:
li $9,0x13
j 0xB0
.global _StopPad
_StopPad:
li $9,0x14
j 0xB0
.global _OutdatedPadInitAndStart
_OutdatedPadInitAndStart:
li $9,0x15
j 0xB0
.global _PAD_dr
_PAD_dr:
li $9,0x16
j 0xB0
.global _ReturnFromException
_ReturnFromException:
li $9,0x17
j 0xB0
.global _ResetEntryInt
_ResetEntryInt:
li $9,0x18
j 0xB0
.global _HookEntryInt
_HookEntryInt:
li $9,0x19
j 0xB0
.global _UnDeliverEvent
_UnDeliverEvent:
li $9,0x20
	j 0xB0

	/*
.global _open
_open:
li $9,0x32
j 0xB0
.global _lseek
_lseek:
li $9,0x33
j 0xB0
.global _read
_read:
li $9,0x34
j 0xB0
.global _write
_write:
li $9,0x35
j 0xB0
.global _close
_close:
li $9,0x36
j 0xB0
.global _ioctl
_ioctl:
li $9,0x37
j 0xB0
.global _isatty
_isatty:
li $9,0x39
j 0xB0
.global _getc
_getc:
li $9,0x3A
	j 0xB0
	*/
.global _putchar
_putchar:
li $9,0x3B
j 0xB0
.global _getchar
_getchar:
li $9,0x3C
j 0xB0
.global _printf
_printf:
li $9,0x3D
j 0xB0
.global _vprintf
_vprintf:
li $9,0x3E
j 0xB0
.global _puts
_puts:
li $9,0x3F
j 0xB0
.global _InitCARD2
_InitCARD2:
li $9,0x4A
j 0xB0
.global _StartCARD2
_StartCARD2:
li $9,0x4B
j 0xB0
.global _StopCARD2
_StopCARD2:
li $9,0x4C
j 0xB0
.global _card_write_B0
_card_write_B0:
li $9,0x4E
j 0xB0
.global _card_read_B0
_card_read_B0:
li $9,0x4F
j 0xB0
.global _new_card
_new_card:
li $9,0x50
j 0xB0
.global _GetC0Table
_GetC0Table:
li $9,0x56
j 0xB0
.global _GetB0Table
_GetB0Table:
li $9,0x57
j 0xB0
.global _card_status_B0
_card_status_B0:
li $9,0x5C
j 0xB0
.global _card_wait_B0
_card_wait_B0:
li $9,0x5D
j 0xB0   





	
	
/* ============================================================
   Table C0 - dispatcher Ã  0xC0
   ============================================================ */

.global _EnqueueTimerAndVblankIrqs
_EnqueueTimerAndVblankIrqs:
li $9,0x00
j 0xC0
.global _EnqueueSyscallHandler
_EnqueueSyscallHandler:
li $9,0x01
j 0xC0
.global _SysEnqIntRP
_SysEnqIntRP:
li $9,0x02
j 0xC0
.global _SysDeqIntRP
_SysDeqIntRP:
li $9,0x03
j 0xC0
.global _get_free_EvCB_slot
_get_free_EvCB_slot:
li $9,0x04
j 0xC0
.global _get_free_TCB_slot
_get_free_TCB_slot:
li $9,0x05
j 0xC0
.global _ExceptionHandler
_ExceptionHandler:
li $9,0x06
j 0xC0
.global _InstallExceptionHandlers
_InstallExceptionHandlers:
li $9,0x07
j 0xC0
.global _SysInitMemory
_SysInitMemory:
li $9,0x08
j 0xC0
.global _SysInitKernelVariables
_SysInitKernelVariables:
li $9,0x09
j 0xC0
.global _ChangeClearRCnt
_ChangeClearRCnt:
li $9,0x0A
j 0xC0
.global _SystemError
_SystemError:
li $9,0x0B
j 0xC0
.global _InitDefInt
_InitDefInt:
li $9,0x0C
j 0xC0
.global _SetIrqAutoAck
_SetIrqAutoAck:
li $9,0x0D
j 0xC0
.global _InstallDevices
_InstallDevices:
li $9,0x12
j 0xC0
.global _AdjustA0Table
_AdjustA0Table:
li $9,0x1C
j 0xC0
.global _get_card_find_mode
_get_card_find_mode:
li $9,0x1D
	j 0xC0
	
.global _ioabort
_ioabort:
li $9,0x19
j 0xC0
.global _set_card_find_mode
_set_card_find_mode:
li $9,0x1A
j 0xC0
.global _KernelRedirect
_KernelRedirect:
li $9,0x1B
	j 0xC0
	
