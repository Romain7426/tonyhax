
#pragma once
#include <stdbool.h>
#include <stdint-gcc.h>

typedef struct exe_header exe_header_t;
typedef struct exe_offsets exe_offsets_t;
typedef struct handler_info handler_info_t;
typedef struct file_control_block file_control_block_t;

struct exe_offsets {
	void * initial_pc;          // 0x00
	void * initial_gp;          // 0x04
	void * load_addr;           // 0x08
	uint32_t load_size;         // 0x0C
	uint32_t _reserved0[2];     // 0x10
	void * memfill_start;       // 0x18
	uint32_t memfill_size;      // 0x1C
	void * initial_sp_base;     // 0x20
	uint32_t initial_sp_offset; // 0x24
};

struct exe_header {
    char signature[8];          // 0x00
	uint8_t _reserved0[8];      // 0x08
	exe_offsets_t offsets;      // 0x10
};

struct handler_info {
	handler_info_t * next;
	void (*handler)(int);
	int (*verifier)(void);
	uint32_t dummy;
};

struct file_control_block {
	uint32_t status;
	uint32_t media_id;
	uint32_t transfer_addr;
	uint32_t transfer_length;
	uint32_t cur_pos;
	uint32_t dev_flags;
	uint32_t last_error;
	void * dcb;
	uint32_t size;
	uint32_t start_lba;
	uint32_t fcb_id;
};

enum { BIOS_DEFAULT_EVCB = 0x10 };
enum { BIOS_DEFAULT_TCB = 0x4 };
#define BIOS_DEFAULT_STACKTOP ((void *) 0x801FFF00)

/*
 * EXTRAS.
 */

/**
 * BIOS version string. Not available on SCPH-1000 consoles.
 *
 * Example: "System ROM Version 4.1 12/16/97 E"
 */
static const char * const BIOS_VERSION = (const char *) 0xBFC7FF32;

/**
 * A0-table location.
 */
static void ** const BIOS_A0_TABLE = (void **) 0x200;

/**
 * FCB location.
 */
static file_control_block_t ** const BIOS_FCBS = (file_control_block_t **) 0x140;

/**
 * Executes a full reset of the console's BIOS, as if a WarmBoot was issued.
 */
extern void bios_reinitialize(void);

/**
 * Returns true if the console is running an original PS1 BIOS.
 *
 * @returns true if console is a PS1.
 */
extern bool bios_is_ps1(void);

/**
 * Returns true if the console has an European BIOS.
 * @returns true if console is European
 */
extern bool bios_is_european(void);

/**
 * Copies the relocated kernel code to its destination (0x500).
 */
extern void bios_copy_relocated_kernel(void);

/**
 * Copies the A call table to its destination (0x200).
 */
extern void bios_copy_a0_table(void);

/**
 * Returns a pointer to syscall handler information structure.
 * @returns pointer to the mutable structure.
 */
extern handler_info_t * bios_get_syscall_handler(void);

/**
 * Replaces the disc error handler with one that logs the code to the screen and returns.
 */
extern void bios_inject_disc_error(void);

/**
 * Restores the disc error handler.
 */
extern void bios_restore_disc_error(void);

/**
 * Fake version of the EnqueueCdIntr call that we'll use to skip the CD reinitialization in the
 * SetConf call during the BIOS reinitialization.
 */
extern void FakeEnqueueCdIntr(void);

/*
 * SYSCALLS
 */

/**
 * Enter critical section.
 *
 * Disables interrupts so code executes atomically.
 */
extern void EnterCriticalSection();

/**
 * Exit critical section.
 *
 * Re-enables interrupts.
 */
extern void ExitCriticalSection();

/*
 * A-FUNCTIONS
 */

/**
 * File for read access.
 */
#define FILE_READ     0x00000001

/**
 * File for write access.
 */
#define FILE_WRITE    0x00000002

/**
 * When reading from TTY, returns without waiting to read requested amount of bytes.
 */
#define FILE_TTY_LAZY 0x00000004

/**
 * Create a new file.
 */
#define FILE_CREATE   0x00000200

/**
 * Read asynchronously from memory card.
 */
#define FILE_MC_ASYNC 0x00008000

/**
 * Specify size of file in blocks for memory card.
 */
#define FILE_SIZE(blocks) ((blocks) << 16)

/**
 * No error.
 */
#define FILEERR_OK 0x00

/**
 * File not found
 */
#define FILEERR_NOT_FOUND 0x02

/**
 * Bad device port number (tty2 and up)
 */
#define FILEERR_BAD_DEVICE 0x06

/**
 * Invalid or unused file handle
 */
#define FILEERR_UNUSED_HANDLE 0x09

/**
 * General error (physical I/O error, unformatted, disk changed for old fcb)
 */
#define FILEERR_GENERAL 0x10

/**
 * File already exists
 */
#define FILEERR_ALREADY_EXISTS 0x11

/**
 * Cross device rename
 */
#define FILEERR_CROSS_DEV_RENAME 0x12

/**
 * Unknown device name
 */
#define FILEERR_UNKNOWN_DEV 0x13

/**
 * Alignment error
 */
#define FILEERR_ALIGN 0x16

/**
 * Too many open files
 */
#define FILEERR_TOO_MANY_HANDLES 0x18

/**
 * Device full
 */
#define FILEERR_DEV_FULL 0x1C

/**
 * Converts a digit to its numeric value:
 *
 * - '0' to '9' returns 0 to 9
 * - 'A' to 'Z' returns 10 to 35
 * - 'a' to 'z' returns 10 to 35 as well
 *
 * For other values, this returns 9,999,999 in decimal.
 *
 * Table A, call 0x0A.
 *
 * @param c the character
 * @returns parsed digit
 */
extern uint32_t todigit(char c);

/**
 * Starts a previously loaded executable.
 *
 * @param headerbuf executable offsets in header
 * @param param1 first argument sent to the executable
 * @param param2 second argument sent to the executable
 *
 * Table A, call 0x43.
 */
extern void __attribute__((noreturn)) DoExecute(const exe_offsets_t * offsets, uint32_t param1, uint32_t param2);

/**
 * Flushes the CPU cache. Should be called after modifying code in software.
 *
 * Table A, call 0x44.
 */
extern void FlushCache(void);

/**
 * Copies the three default four-opcode handlers for the A(NNh),B(NNh),C(NNh) functions to A00000A0h..A00000CFh.
 *
 * Table A, call 0x45.
 */
extern void init_a0_b0_c0_vectors(void);

/**
 * Copies the width*height 16-bit half words to Vram at x, y coords.
 *
 * width*height MUST be an even number, or else it'll lock up.
 *
 * @param x Vram coord X
 * @param y Vram coord Y
 * @param width texture width, in 16-bit pixels
 * @param height texture height, in lines
 * @param src texture data
 *
 * Table A, call 0x46.
 */
extern void GPU_dw(uint32_t x, uint32_t y, uint32_t width, uint32_t height, const uint16_t * src);

/**
 * Executes the given GPU GP1 command.
 *
 * @param gp1cmd the command
 *
 * Table A, call 0x48.
 */
extern void SendGP1Command(uint32_t gp1cmd);

/**
 * Synchronizes with the GPU and executes the given GPU GP0 command.
 *
 * @param gp0cmd the command
 * @returns 0 if succeeded, or -1 otherwise.
 *
 * Table A, call 0x49.
 */
extern int GPU_cw(uint32_t gp0cmd);

/**
 * Synchronizes with the GPU and sends the buffer to the GPU.
 *
 * @param src command + parameter list
 * @param num number of words in list
 *
 * Table A, call 0x4A.
 */
extern void GPU_cwp(uint32_t * src, uint32_t num);

/**
 * Loads and executes the given file.
 *
 * @param filename executable path
 * @param stackbase stack pointer base
 * @param stackoffset stack pointer offset
 *
 * Table A, call 0x51.
 */
extern bool LoadAndExecute(const char * filename, void * stack_base, uint32_t stack_offset);

/**
 * Initializes the CD drive and filesystem.
 *
 * @returns true if succeeded, else false
 *
 * Table A, call 0x54.
 */
extern bool CdInit(void);

/**
 * (Re-)initializes kernel resources.
 *
 * @param evcb max number of events
 * @param tcb max number of threads
 * @param stacktop stack top
 *
 * Table A, call 0x9C.
 */
extern void SetConf(uint32_t evcb, uint32_t tcb, void * stacktop);

/**
 * Configured the RAM size.
 *
 * @param size memory size in megabytes, either 2 or 8.
 *
 * Table A, call 0x9F.
 */
extern void SetMemSize(uint32_t size);

/**
 * Reads the requested amount of sectors from the CD.
 *
 * @param sector_count sector count
 * @param start_sector first sector to read
 * @param buffer destination buffer
 * @returns the amount of sectors read, or -1 on error
 *
 * Table A, call 0xA5.
 */
extern int32_t CdReadSector(uint32_t sector_count, uint32_t start_sector, void * buffer);

/**
 * Gets LBA of file on disc
 *
 * @param filename filename without cdrom:\\, i.e. cdrom:\\tonyhax.exe needs to be tonyhax.exe:1
 *
 * Table A, call 0x9C.
 */
extern uint32_t CdGetLbn(const char * filename);

/*
 * B-FUNCTIONS
 */

/**
 * Restores the default exception exit handler.
 *
 * Table B, call 0x18.
 */
extern void SetDefaultExitFromException(void);

/**
 * Opens a file on the target device for I/O.
 *
 * Table B, call 0x32.
 *
 * @param path file path
 * @param access access flags
 * @returns file handle, or -1 on error.
 */
extern int32_t FileOpen(const char * filename, uint32_t accessmode);

/**
 * Reads the number of bytes from the specified open file.
 *
 * Must be a multiple of 128 bytes for memory card, and 2048 for CD-ROM.
 *
 * Table B, call 0x34.
 *
 * @param fd file handle
 * @param dst data buffer
 * @param length max data length
 * @returns number of bytes read
 */
extern int32_t FileRead(int32_t fd, void * dst, uint32_t length);

/**
 * Closes an open file.
 *
 * Table B, call 0x36.
 *
 * @param fd file handle
 */
extern void FileClose(int32_t fd);

/**
 * Formats the specified device.
 *
 * Table B, call 0x41.
 *
 * @param devname memory card device (bu00: or bu10:)
 */
extern uint32_t FormatDevice(char * devicename);

/**
 * Returns the error code for the last failed file operation.
 *
 * @returns the error code for the last failed file operation.
 *
 * Table B, call 0x54.
 */
extern uint32_t GetLastError(void);

/**
 * Returns the address of the C call table.
 *
 * @returns the address of the C call table.
 *
 * Table B, call 0x56.
 */
extern void ** GetC0Table(void);

/**
 * Returns the address of the B call table.
 *
 * @returns the address of the B call table.
 *
 * Table B, call 0x57.
 */
extern void ** GetB0Table(void);

/*
 * C-FUNCTIONS
 */

/**
 * Copies the default four-opcode exception handler to the exception vector at 0x80000080h~0x8000008F.
 *
 * Table C, call 0x07.
 */
extern void InstallExceptionHandlers(void);

/**
 * Initializes the default device drivers for the TTY, CDROM and memory cards.
 *
 * The flags controls whether the TTY device should be a dummy (retail console) or an actual UART (dev console).
 * Note this will call will freeze if the UART is enabled but there is no such device.
 *
 * @param enable_tty 0 to use a dummy TTY, 1 to use a real UART.
 *
 * Table C, call 0x12.
 */
extern void InstallDevices(uint32_t enable_tty);

/**
 * Fixes the A call table, copying missing entries from the C table.
 *
 * Table C, call 0x1C.
 */
extern void AdjustA0Table(void);




extern int _card_load(int chan);
extern int _card_info(int chan);
extern int _card_status(int chan);
extern int _card_wait(int chan);
extern int _card_clear(int chan);
extern int _card_chan(void);
extern int _card_read(int chan, int sector, uint8_t *buf);
extern int _card_write(int chan, int sector, uint8_t *buf);
extern int _new_card(void);


extern void DesactiverIRQs(void);
extern void ReactiverIRQs(void);


/*
Les adresses des dispatchers sont fixes et identiques sur toutes les PS1 (toutes régions, toutes versions de BIOS) :

Table	Adresse
A0	0xA0
B0	0xB0
C0	0xC0

Elles sont codées en dur dans le BIOS (qui est lui-même en ROM). Ce sont les 3 premières instructions exécutées au boot — le CPU saute à 0x00000000 (KSEG0) où le BIOS a placé un saut vers le code d'initialisation, et les tables sont à ces adresses absolues.

Chaque table possède 192 entrées (pas toutes utilisées). 

Il n'y a pas de table à 0xD0. L'architecture MIPS R3000A de la PS1 ne prévoit que ces trois points d'entrée.

*/
/*
  Le BIOS PS1 a deux descripteurs pré-ouverts au boot, pas trois :

FD	Nom	Device
0	std_in	tty00: (input clavier via DUART)
1	std_out	tty00: (output texte via DUART)

Il n'y a pas de stderr (pas de fd=2).
*/
/*
  Le BIOS désactive le TTY au boot en écrivant 0 dans [A000B9B0h] (mode Dummy-TTY). ⁠ Concrètement :

std_out (fd=1) → va nulle part (dummy)
std_in (fd=0) → ne lit rien
Pour activer le TTY réel (DUART sur le port d'expansion), il faut appeler :

_KernelRedirect(1);  // C(1Bh) : monte le device DUART-TTY
*/
/*
  Les devices installés par le BIOS (via C(12h) InstallDevices) sont :

Device	Nom	Usage
cdrom:	CD-ROM	Lecture de fichiers sur disque
bu00:	Carte mémoire slot 0	Sauvegardes
bu10:	Carte mémoire slot 1	Sauvegardes
tty00:	TTY (DUART)	Debug console
*/

/* Table A - prototypes (dispatcher 0xA0) */

/* --- I/O Fichier --- */
extern int _open(const char *filename, int mode);
extern int _lseek(int fd, int offset, int whence);
extern int _read(int fd, void *buf, int count);
extern int _write(int fd, const void *buf, int count);
extern int _close(int fd);
extern int _ioctl(int fd, int cmd, void *arg);
__attribute__((noreturn)) extern void _exit(int code);
extern int _isatty(int fd);
extern int _getc(int fd);
extern int _putc(int c, int fd);

#define assert(__b__) ((__b__)?(void)0:_exit(1))


/* --- String / Conversion --- */
extern int _todigit(int c);
extern unsigned long _strtoul(const char *s, char **end, int base);
extern long _strtol(const char *s, char **end, int base);
extern int _abs(int val);
extern long _labs(long val);
extern int _atoi(const char *s);
extern long _atol(const char *s);
extern char *_strcat(char *dst, const char *src);
extern char *_strncat(char *dst, const char *src, int maxlen);
extern int _strcmp(const char *a, const char *b);
extern int _strncmp(const char *a, const char *b, int maxlen);
extern char *_strcpy(char *dst, const char *src);
extern char *_strncpy(char *dst, const char *src, int maxlen);
extern int _strlen(const char *s);
extern char *_index(const char *s, int c);
extern char *_rindex(const char *s, int c);
extern char *_strchr(const char *s, int c);
extern char *_strrchr(const char *s, int c);
extern char *_strpbrk(const char *s, const char *list);
extern int _strspn(const char *s, const char *list);
extern int _strcspn(const char *s, const char *list);
extern char *_strtok(char *s, const char *list);
extern char *_strstr(const char *s, const char *sub);
extern int _toupper(int c);
extern int _tolower(int c);
   
/* --- Mémoire --- */
extern void _bcopy(const void *src, void *dst, int len);
extern void _bzero(void *dst, int len);
extern int _bcmp(const void *a, const void *b, int len);
extern void *_memcpy(void *dst, const void *src, int len);
extern void *_memset(void *dst, int c, int len);
extern void *_memmove(void *dst, const void *src, int len);
extern int _memcmp(const void *a, const void *b, int len);
extern void *_memchr(const void *s, int c, int len);
extern int _rand(void);
extern void _srand(int seed);
extern void _qsort(void *base, int nel, int width, int (*cmp)(const void *, const void *));
extern void *_malloc(int size);
extern void _free(void *ptr);
extern void *_lsearch(const void *key, void *base, int *nel, int width, int (*cmp)(const void *, const void *));
extern void *_bsearch(const void *key, const void *base, int nel, int width, int (*cmp)(const void *, const void *));
extern int _InitHeap(void *addr, int size);

/* --- CD-ROM --- */
extern void _CdlInit(void);
extern void _CdlInit2(void);
extern void _CdlInit3(void);
extern void _CdlMain(void);
extern void _CdlStop(void);
extern void _CdlPause(void);
extern void _CdlNop(void);
extern int _CdlGetCdlstat(void);
extern int _CdlGetToc(void);
extern int _CdlReadTOC(void);
extern int _CdlReadN(int lsn, int sectors, void *buf);
extern int _CdlRead(int lsn, void *buf);
extern int _CdlRead2(void);
extern int _CdlReadC(void);
extern int _CdlSearch(const char *filename, int lsn);
extern void _CdlStandby(void);
extern void _CdlSetMain(void);

/* --- Boot --- */
__attribute__((noreturn)) extern void _WarmBoot(void);

/* --- Carte mémoire --- */
extern int _card_info(int port);
extern int _card_load(int port);
extern int _card_save(int port);
extern int _card_delete(int port);
extern int _card_read_B0(int port, int sector, void *dst);
extern int _card_write_B0(int port, int sector, const void *src);
extern int _card_status_B0(int port);
extern int _card_wait_B0(int port);



/*
Event	Source
0	Timer 0
1	Timer 1
2	Timer 2
3	VBlank = 1 frame / Attendre un affichage de l'écran CRT (50Hz pour PAL, 59,94Hz pour NTSC) 
4	CD-ROM
5	DMA
6	Pad / Carte mémoire (SIO)
7	SPU / SPU = Sound Processing Unit — la puce audio de la PS1 (Sony SPC700 + DSP).
*/


/* Table B - prototypes (dispatcher 0xB0) */

/* --- Kernel / BIOS --- */
// Pas pour nous, mais pour le BIOS.
extern void *_alloc_kernel_memory(int size);
extern int _free_kernel_memory(void *buf);

/* --- Timer & Events --- */
// Le CPU PS1 tourne à 33 868 800 Hz (33.8688 MHz). Les timers décomptent à cette fréquence.
enum { CPU_HZ = 33868800 };
enum { CPU_HZ_10MS = 338688 };
extern int _init_timer(int t, int reload, int flags);
extern int _get_timer(int t);
extern int _enable_timer_irq(int t);
extern int _disable_timer_irq(int t);
extern int _restart_timer(int t);

extern int _DeliverEvent(int class, int spec);
extern int _OpenEvent(int class, int spec, int mode, void (*func)(void));
extern int _CloseEvent(int event);
extern int _WaitEvent(int event);
extern int _TestEvent(int event);
extern int _EnableEvent(int event);
extern int _DisableEvent(int event);
extern int _UnDeliverEvent(int class, int spec);

/* --- Threads --- */
// Threads coopératifs.
// Sauvegarde de trois registres: PC, SP, et GP (GP = variables globales)
/* 
uint8_t thread_stack[2048]; 
int handle = _OpenThread(
    (int)thread_entry,       // PC : pointeur vers la fonction
    (int)(thread_stack + sizeof(thread_stack)),  // SP : haut du buffer
    (int)__global_pointer__  // GP : même que le code principal; obligatoire que ce soit le même.
);
*/
// Taille de la RAM du CPU: 2 Mo
// Taille de la RAM du GPU: 1 Mo
extern int _OpenThread(int pc, int sp, int gp);
extern int _CloseThread(int handle);
extern int _ChangeThread(int handle);

/* --- ? --- */
extern void _ReturnFromException(void);
extern void _ResetEntryInt(void);
extern void _HookEntryInt(void);

/* --- Pad --- */
extern void _InitPad(void *buf1, int size1, void *buf2, int size2);
extern void _StartPad(void);
extern void _StopPad(void);
extern void _OutdatedPadInitAndStart(int type, void *buf, int unused1, int unused2);
extern int _PAD_dr(void);


/* --- I/O Fichier --- */
/*
extern int _open(const char *filename, int mode);
extern int _lseek(int fd, int offset, int whence);
extern int _read(int fd, void *buf, int count);
extern int _write(int fd, const void *buf, int count);
extern int _close(int fd);
extern int _ioctl(int fd, int cmd, void *arg);
extern int _isatty(int fd);
extern int _getc(int fd);
*/
extern int _putchar(int c);
extern int _getchar(void);
extern int _printf(const char *fmt, ...);
extern int _vprintf(const char *fmt, void *args);
extern int _puts(const char *str);

/* --- Carte mémoire --- */
extern void _InitCARD2(void);
extern void _StartCARD2(void);
extern void _StopCARD2(void);
extern int _new_card(void);

/* --- Autres --- */
extern void *_GetC0Table(void);
extern void *_GetB0Table(void);













/* Table C - prototypes (dispatcher 0xC0) */
// Essentiellement pour le BIOS, donc nous ne les utilisons pas.
extern void _EnqueueTimerAndVblankIrqs(int priority);
extern void _EnqueueSyscallHandler(int priority);
extern void _SysEnqIntRP(int priority, void *struc);
extern void _SysDeqIntRP(int priority, void *struc);
extern int _get_free_EvCB_slot(void);
extern int _get_free_TCB_slot(void);
extern void _ExceptionHandler(void);
extern void _InstallExceptionHandlers(void);
extern void _SysInitMemory(void *addr, int size);
extern void _SysInitKernelVariables(void);
extern int _ChangeClearRCnt(int t, int flag);
extern void _SystemError(void);
extern void _InitDefInt(int priority);
extern void _SetIrqAutoAck(int irq, int flag);
extern void _InstallDevices(void);
extern void _AdjustA0Table(void);
extern void _ioabort(const char *txt1, const char *txt2);
extern void _set_card_find_mode(int mode);
extern void _KernelRedirect(int ttyflag);
extern int _get_card_find_mode(void);
   
