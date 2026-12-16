
#include "cdrom.h"
#include "bios.h"
#include "debugscreen.h"
#include <stddef.h>

const char *cd_cmd_cstr(const uint_fast8_t cmd) {
  switch (cmd) {
#define X(name, val) case val: return #name;
    CD_CMD_LIST(X)
#undef X
  default: return "CMD_INCONNUE";
  };
  assert(false);
  return NULL;
};


// Changed from 0x1F801800 to correct memory region (thanks Nicholas Noble), see https://psx-spx.consoledev.net/memorymap/#write-queue
static volatile uint8_t * const CD_REGS = (volatile uint8_t *) 0xBF801800;

/*
RÈgion	PrÈfixe		Cache
KUSEG	0x00000000	Oui (par dÈfaut)
KSEG0	0x80000000	Oui
KSEG1	0xA0000000	Non

On utilise KSEG1 (0xBF...) pour les accËs aux pÈriphÈriques (GPU, CD, SIO) ou quand on veut s'assurer que la lecture/Ècriture n'est pas optimisÈe par le cache. Pour une simple adresse RAM, c'est inutile mais pas dangereux.

Si vous avez rencontrÈ cette adresse dans du code, c'est probablement un accËs ‡ une variable du jeu ou du BIOS qui se trouve ‡ 0x0007FF32 en RAM.

0xBFC7FF32 est une adresse en KSEG1 (accËs non-cachÈ). L'adresse physique correspondante est :
0xBFC7FF32 & 0x1FFFFFFF = 0x0007FF32
*/
/*
KSEG0 vs KSEG1 (MIPS R3000A)
KUSEG (0x00000000ñ0x7FFFFFFF)
KSEG0 (0x80000000ñ0x9FFFFFFF)
KSEG1 (0xA0000000ñ0xBFFFFFFF)

Adresse physique	addr & 0x1FFFFFFF	

KUSEG pour le code/donnÈes en mode user, KSEG0 pour le mode kernel
KUSEG est utilisÈ quand le CPU est en mode user (C0.Status.ERL = 0)
KSEG0 est utilisÈ quand le CPU est en mode kernel (C0.Status.ERL = 1)

Le CPU tourne toujours en mode kernel (ERL=1). C'est pour Áa que :
Le code est chargÈ ‡ 0x80000000+ (KSEG0)
KUSEG (0x00000000+) existe mais n'est jamais utilisÈ
En pratique, sur PS1, KUSEG et KSEG0 sont Èquivalents ó la distinction user/kernel n'a pas de sens (pas de protection mÈmoire, pas de MMU). 

ERL = Exception Level (bit 15 de C0.Status).
Valeur	Mode	Effet
0	User	AccËs mÈmoire restreint (sur un MIPS avec MMU)
1	Kernel	AccËs mÈmoire complet


*/

/*
0x1F801800	CD Index/Status	Bits 0-1 : index de lecture/√©criture (R/W), Bits 2-7 : statut du lecteur (R)
0x1F801801	CD Response FIFO / Command	Lecture: FIFO r√©ponse. √âcriture : registre de commande
0x1F801802	CD Data FIFO / Parameter	Lecture: FIFO data.    √âcriture : FIFO param√®tres
0x1F801803	CD Interrupt	                Lecture: enable/flag.  √âcriture : request

Le 0xBF est simplement le pr√©fixe KSEG1 (acc√®s non-cach√©) ‚Äî c'est la m√™me r√©gion que 0x1F801800 (KUSEG, cach√©) ou 0x9F801800 (KSEG0, non-cach√©). La doc PSXSPX recommande d'utiliser 0xBF801800 pour les acc√®s au CD-ROM car c'est plus ¬´ correct ¬ª pour les p√©riph√©riques mat√©riels. ‚Å†

*/
/*
  Bits du registre de statut (lecture)
Bit	Nom
0	Play
1	Seek
2	Read
3	ShellOpen
4	SeekError
5	Standby
6	Error
7	(INT5 flag)
*/



static inline void cd_set_page(uint8_t page) {
  CD_REGS[0] = page;
};


void cd_command(uint_fast8_t cmd, const uint8_t * params, uint_fast8_t params_len) {

	// Wait for previous command to finish, if any
  debug_write("J'attends que la precedente commande finisse.");
	while (CD_REGS[0] & 0x80);
  debug_write("La precedente commande est terminee.");

	// Switch to page 0
	debug_write("cd_set_page(0);");
	cd_set_page(0);

	// Clear read and write FIFOs
	debug_write("CD_REGS[3] = 0xC0;");
	CD_REGS[3] = 0xC0;

	// Copy request
	debug_write("while (params_len != 0)");
	while (params_len != 0) {
		CD_REGS[2] = *params;
		params++;
		params_len--;
	}

	// Switch to page 1
	debug_write("cd_set_page(1);");
	cd_set_page(1);

	// Disable interrupts as we'll poll
	debug_write("CD_REGS[3] = 0xC0;");
	CD_REGS[3] = 0xC0;

	// Acknowledge interrupts, if there were any
	debug_write("CD_REGS[3] = 0x07;");
	CD_REGS[3] = 0x07;

	// Switch to page 0
	debug_write("cd_set_page(0);");
	cd_set_page(0);

	// Finally write command to start
	debug_write("CD_REGS[1] = %s;", cd_cmd_cstr(cmd));
	CD_REGS[1] = cmd;
	debug_write("CD_REGS[1] = %s -- terminee;", cd_cmd_cstr(cmd));
};

void cd_command_race(uint_fast8_t cmd, const uint8_t * params, uint_fast8_t params_len) {

	// Wait for previous command to finish, if any
	//while (CD_REGS[0] & 0x80);

	// Switch to page 0
	cd_set_page(0);

	// Clear read and write FIFOs
	CD_REGS[3] = 0xC0;

	// Copy request
	while (params_len != 0) {
		CD_REGS[2] = *params;
		params++;
		params_len--;
	}

	// Switch to page 1
	cd_set_page(1);

	// Disable interrupts as we'll poll
	CD_REGS[2] = 0x00;

	// Acknowledge interrupts, if there were any
	CD_REGS[3] = 0x07;

	// Switch to page 0
	cd_set_page(0);

	// Finally write command to start
	CD_REGS[1] = cmd;
}

uint_fast8_t cd_wait_int(void) {

	// Wait for command to finish, if any
	while (CD_REGS[0] & 0x80);

	// Switch to page 1
	cd_set_page(1);

	// Wait until an interrupt happens (int != 0)
	uint_fast8_t interrupt;
	do {
		interrupt = CD_REGS[3] & 0x07;
	} while (interrupt == 0);

	// Acknowledge it
	CD_REGS[3] = 0x07;

	// Return it
	return interrupt;
};

uint_fast8_t cd_wait_int_race(void) {

	// Wait for command to finish, if any
	//while (CD_REGS[0] & 0x80);

	// Switch to page 1
	cd_set_page(1);

	// Wait until an interrupt happens (int != 0)
	uint_fast8_t interrupt;
	do {
		interrupt = CD_REGS[3] & 0x07;
	} while (interrupt == 0);

	// Acknowledge it
	CD_REGS[3] = 0x07;

	// Return it
	return interrupt;
}


uint_fast8_t cd_read_reply(uint8_t * reply_buffer) {

	// Switch to page 1
	cd_set_page(1);

	// Read reply
	uint_fast8_t len = 0;
	while (CD_REGS[0] & 0x20) {
		*reply_buffer = CD_REGS[1];
		reply_buffer++;
		len++;
	}

	// Return length
	return len;
}

//we can't trust this due to a race condition. If the actual BIOS executes a CD command (affects the Tonyhax International ROM), or a game is in the middle of executing a CD command when Tonyhax International starts (affects GSHAX), and this is executed close enough in the Tonyhax International loader code itself, it will get stuck if done like below:

/*
bool cd_drive_init() {
	cd_command(CD_CMD_INIT, NULL, 0);

	// Should succeed with 3
	if (cd_wait_int() != 3) {
		return false;
	}

	// Should then return a 2
	if (cd_wait_int() != 2) {
		return false;
	}

	return true;
}
*/

void cd_drive_init(void) {
	cd_command_race(CD_CMD_INIT, NULL, 0);

	cd_wait_int_race();
	cd_wait_int_race();
};

void cd_drive_reset() {
	// Issue a reset (looses authentication and or unlock when completed, so do an unlock after this)
	cd_command(CD_CMD_RESET, NULL, 0);

	// Should succeed with 3 but doesn't sometimes so we can't check the return value
	cd_wait_int();

	// Need to wait for some cycles before it springs back to life
	for (volatile int i = 0; i < 0x400000; i++); // unmodifiable compiler code when using -Os optimizations
}
