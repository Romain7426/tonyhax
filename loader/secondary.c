
#include <stdbool.h>
#include <stdint-gcc.h>
#include <stddef.h>
#include "str.h"
#include "audio.h"
#include "bios.h"
#include "cdrom.h"
#include "cfgparse.h"
#include "crc.h"
#include "debugscreen.h"
#include "gpu.h"
#include "ap-bypass.h"
#include "integrity.h"
#include "io.h"
#include "memcardpro.h"
#include "gameid-psx-exe.h"
//#include "psxmc.h"

// To test ROM functionality in emulation via boot CD, uncomment the following 2 lines:
//#undef ROM
//#define ROM

// To test XSTATION ROM functionality in emulation via boot CD, uncomment the following 4 lines:
//#undef XSTATION
//#define XSTATION
//#undef ROM
//#define ROM

//To test behavior without any anti-piracy bypasses enabled (useful for testing D0 AP bypass codes via save game file gameshark functionality rather then internal activate_anti_piracy() function), uncomment:
//#define AP_BYPASS_DISABLE

// To test MCPro code path on an emulator, uncomment the line below. This must be commented out for releases.
//#define FAKE_MCPRO

#if defined XSTATION

enum { XSTATION_E = true };
#else
enum { XSTATION_E = false };
#endif

#if defined TOCPERFECT
enum { TOCPERFECT_E = true };
#else
enum { TOCPERFECT_E = false };
#endif

#if defined FREEPSXBOOT
enum { FREEPSXBOOT_E = true };
#else
enum { FREEPSXBOOT_E = false };
#endif

#if defined ROM
enum { ROM_E = true };
#else
enum { ROM_E = false };
#endif


static const char *p5_localized;
static const char *region_name;

bool is_beat_mania_append_gottamix = false; // Special handling for no-swap bypass needed for anti-piracy bypass system
static bool calibrate_laser = false; // Only Japanese VC2 and VC3 consoles need this so it is off by default
static bool bugged_setsession =
    false; // VC0 A, VC0 B, and VC1 A CDROM Controller BIOS versions all have a buggy SetSession command that requires a special work around to use
static bool enable_unlock =
    true; // Disabled on VC0A and VC0B Japanese CDROM Controller BIOS versions automatically. On VC1A+ the testregion command is run and if the region is Japan it is also disabled.
static bool installed_cheat_engine =
    false; // The cheat engine is installed when parse_memcard_save_gameshark_codes() completes. Some games may go on to set explicit anti-piracy bypass GameShark codes however, so to prevent the cheat engine from being installed twice (which is wasteful) we set a flag here.
static bool did_read_mc =
    false; // We need to set the GameShark codes AFTER the last bios_reintialize(). I want to call bios_reinitialize() after reading the memory card data to prevent anything screwy in booting games, so we can just parse the data later after the final bios_reinitialize since it's still in RAM.
static bool gameid_device =
    false; // We don't need to remove a mcpro with gameid, so we don't display the remove the freepsxboot card now message when it's detected. This also tells the code to handle gameid when true.

static uint16_t mc_base = 0x102; // start of gs code data in memory card buffer

static uint8_t
number_of_gameshark_code_lines; // part of my basic format to store codes, this tells us how many we will activate
static uint8_t *user_start = (uint8_t *) 0x80010000;

// Loading address of tonyhax, provided by the secondary.ld linker script
extern uint8_t __RO_START__, __BSS_START__, __BSS_END__;

// for controller input functions
static void *address;		// For Calculating BIOS Functions
static uint8_t j;			// Joypad
static volatile uint8_t padbuf[2][0x22];	// Joypad Buffers

static void try_boot_cd(void); // for access in memory card features

// re-usable strings for debug_write(). Due to compiler optimizations for size already being enabled, this isn't as black and white as just put any repeated strings here. It has to make sense (and visibly reduce the size of secondary.elf) which it does in the below cases.
#define memory_card_in_slot "memory card in slot"
#define press_triangle "Press TRIANGLE to"
#define press_circle "Press CIRCLE to"
#define press_square "Press SQUARE to"
#define press_cross "Press CROSS to"
#define press_start "Press START to"


static void run_shell(void) {
	// runs Sony BIOS. Can access CD Player/Memory Card Manager. Can not boot any discs, even ones that normally work without the flash cart inserted in the console. This has been adapted code from the SCPH-1001 decomp: https://github.com/ogamespec/psxdev/blob/97fbb2d03e5aff4449097afd2b59690002cb2341/reverse/Main.c#L395

	debug_write("Starting Sony BIOS...");
	memcpy((void *)0x80030000, (void *)0xBFC18000, 0x67FF0); // uses 0x80030000-0x80077FF0
	FlushCache();
	((void (*)(void))0x80030000)();
};



static void psx_wait_loop(const uint8_t duree) {
	for (volatile int j = 0; j < duree; j++) {
		for (volatile int i = 0; i < 0x100000; i++);
	};
};

static void attendre_dix_secondes(void) {
	_init_timer(2, CPU_HZ * 10, 0);
	_enable_timer_irq(2);
	_WaitEvent(2);
};



#include "secondary-gp.ci"


static void memory_card_and_controller_wait(void) {
	for (volatile int i = 0; i < 0x100000;
	        i++); // Pause to not spam a memory card read error message if a button is pressed down, and to ensure successful open/read of memory card which requires a waiting period in between calls
};




#include "secondary-mc.ci"

#include "secondary-gameshark.ci"

#include "secondary-cd.ci"



static void log_bios_version(void) {
	/*
	 * "System ROM Version 4.5 05/25/00 A"
	 * By adding 11 we get to Version, which we'll compare as a shortcut
	 */
	const char * version;

	if (0 == strncmp(BIOS_VERSION + 11, "Version", 7)) {
		version = BIOS_VERSION + 19;
	} else {
		version = "1.0 or older";
	};

	debug_write("Console: %s", bios_is_ps1() ? "PS1" : "PS2");
	debug_write("BIOS: v%s", version);
};


static bool exe_file_okay(const exe_header_t *exe_header) {
	/*
	 * Cannot assume this will be present. The first revision of
	 * Jikkyou Powerful Pro Yakyuu '95 (J) (SLPS-00016) does not have this present in the PSX.EXE.
	 *
	 * Just warn about it.
	 */
	if (strncmp(exe_header->signature, "PS-X EXE", 8)) {
		debug_write("Warning: header has invalid signature");
	}

	// Check that the address is within RAM
	uint32_t masked_load = (uint32_t) exe_header->offsets.load_addr & 0xFF800000;
	if (
	    masked_load != 0x00000000 &&
	    masked_load != 0x80000000 &&
	    masked_load != 0xA0000000
	) {
		debug_write("Error: header has an invalid load address");
		return false;
	}

	// Check that the PC is within RAM *and* aligned to a word
	uint32_t masked_pc = (uint32_t) exe_header->offsets.initial_pc & 0xFF800003;
	if (
	    masked_pc != 0x00000000 &&
	    masked_pc != 0x80000000 &&
	    masked_pc != 0xA0000000
	) {
		debug_write("Error: header has an invalid start address");
		return false;
	}

	// Maybe we could check if the load+size overlaps with the kernel-reserved area? Dunno.

	return true;
};








static void wait_lid_status(bool open) {
	if (!open)
		return;

	controller_input_start();

	for (;;) {
		const uint8_t j0 = padbuf[0][2] ^ 0xFF;
		j = padbuf[0][3] ^ 0xFF;
		debug_write(""); // Vblank wait for controller input

#if 0
#define HEXDIGIT(__m__) ("0123456789ABCDEF"[(__m__) & 0xF])
		//static volatile uint8_t padbuf[2][0x22];	// Joypad Buffers
		debug_write("0x20 = %d - 0x%c%c", 0x20, HEXDIGIT(0x20 >> 4), HEXDIGIT(0x20));
		debug_write("padbuf[0][2] = %d - 0x%c%c", padbuf[0][2], HEXDIGIT(padbuf[0][2] >> 4), HEXDIGIT(padbuf[0][2]));
		debug_write("padbuf[0][3] = %d - 0x%c%c", padbuf[0][3], HEXDIGIT(padbuf[0][3] >> 4), HEXDIGIT(padbuf[0][3]));


		for (volatile uint32_t i = 0; i < 600000; i++);
#endif



#if defined ROM
		if (j == 0x40) { // X button
			controller_input_stop();
			run_shell(); // launch Sony BIOS
		} else if (j == 0x20) { // Circle button
			read_memory_card_for_gameshark_codes();
		} else if (j == 0x10) { // Triangle button
			format_memcard();
		};
#else
		if (j == 0x20) { // Circle button
			read_memory_card_for_gameshark_codes();
		} else if (j == 0x10) { // Triangle button
			format_memcard();
		} else if (j == 0x80) { // Square button
			copy_mc_raw();
		} else if (j0 == 0x08) { // Start button
			// On démarre le CD.
			break;
		};
#endif

	};

	controller_input_stop();
};



















static void do_boot_cd(void);


static void try_boot_cd(void) {
	//bool is_psx_exe = false;
	//int32_t read;
	goto label__start;



label__start:

	// we don't use freepsxboot patches for maximum game compatibility
#if defined FREEPSXBOOT
	if (!gameid_device) { // GameID switches off of 0.MCR (freepsxboot memory card) automatically!
		debug_write("REMOVE THE FREEPSXBOOT MEMORY CARD FROM YOUR CONSOLE...");
		debug_write("BEFORE BOOTING ANY GAME!");
	};
#endif

	debug_write("");

#if defined ROM
	if (enable_unlock) {
		debug_write("%s with the CD drive open to boot the Sony BIOS", press_cross);
	} else {
		debug_write("%s boot the Sony BIOS",
		            press_cross); // japanese consoles don't necessarily need the drive open at this point to do this behavior, it could be in a lid-sensor block state
	};
#endif


repl_loop:
	debug_write("%s load GameShark codes from a memory card", press_circle);
	debug_write("%s FORMAT A MEMORY CARD", press_triangle);
	debug_write("Appuyer sur carre pour faire une copie brute ");
	debug_write("     de la carte memoire 1 vers la carte memoire 2.");
	debug_write("");

#if defined XSTATION
	debug_write("Open and then close the CD drive lid to continue");
	wait_lid_status(
	    true); // doesn't wait during the ROM method, unsure why but it is what we want as it allows us to auto-boot with the ROM boot method
	wait_lid_status(false);
	goto booting_cd;


#else // XSTATION not DEFINED
	uint8_t cbuf[4]; // CD Command Buffer

#if defined TOCPERFECT
#else // TOCPERFECT not DEFINED
	if (enable_unlock) {
		//debug_write("Put in a backup/import disc, then close the drive to boot");
		debug_write("Appuyer sur le bouton start pour demarrer le CD.");
		wait_lid_status(
		    true); // doesn't wait during the ROM method, unsure why but it is what we want as it allows us to auto-boot with the ROM boot method
		wait_lid_status(false);
		goto label__start_cd;
	};

	//assert(!enable_unlock);
	{
		if (is_lid_open()
		        || !licensed_drive() ) {	// If lid is open drive is not licensed, and if lid is closed we check if it is licensed (if it is not licensed but not open then the drive is closed and the user can open it and license it)
			debug_write("To begin boot:");
			debug_write("Put in a real NTSC-J PSX game disc, then block the lid sensor");
			wait_lid_status(true);
			wait_lid_status(false); // Blocking lid sensor = 'closing lid'

			debug_write("CD init");	// Drive will be in licensed state after this is successful
			if (!CdInit()) {
				debug_write("CD Init failed");
				debug_write("Try unblocking then blocking the lid sensor again");
				return;
			}
		}; // Drive is licensed and the lid is 'closed' at this point
		debug_write("Drive is licensed");

		debug_write("Stopping motor");
		cd_command(CD_CMD_STOP, 0, 0);
		cd_wait_int();
		cd_wait_int();

		controller_input_start(); // stopped by wait_lid_status() previously. It still makes sense to accept controller input before finally confirming you want to boot the disc

		debug_write("(Keep the lid sensor blocked until turning off the console)");
		debug_write("Remove the real NTSC-J PSX game disc");
		debug_write("Put in a backup/import disc, then press CROSS to boot"); // Thanks MottZilla!

		while (1) {
			j = padbuf[0][3] ^ 0xFF;

			if (j == 0x40) {
				break; // X button boots disc
			} else if (j == 0x20) { // Circle button enables codes
				read_memory_card_for_gameshark_codes(); // this allows Japanese console users to enable user supplied GameShark codes without having to unblock the lid sensor, resetting authentication which would just be more unnecessary steps.
			} else if (j == 0x10) { // Triangle button formats memory card
				format_memcard();
			}

			//debug_write("Button: %x", j);
			debug_write(""); // Vblank wait for controller input
		}

		controller_input_stop(); // stop MC/controller input at this point
	}


	goto label__start_cd;
#endif // TOCPERFECT






label__start_cd:
	debug_write("On demarre le CD.");
	if (is_lid_open()) {
		debug_write("Couvercle ouvert");
		goto repl_loop;
	};
	goto label__bugged_setsession_huh;





label__bugged_setsession_huh:

	if (enable_unlock)
		goto booting_cd;

	if (!bugged_setsession) {
		debug_write("Sending SetSession 1");
		int8_t session = 1;
		cd_command(CD_CMD_SET_SESSION, (unsigned char *)&session, 1);
		cd_wait_int();
		cd_wait_int();

		if (!calibrate_laser)
			goto booting_cd;

		// VC2 and VC3s do auto Bias/Gain calibration when reading a newly inserted real NTSC-J PS1 disc. A swapped in CD-R or just a different disc in general needs this to be updated
		debug_write("Calibrating laser");
		cbuf[0] = 0x50;
		cbuf[1] = 0x38;
		cbuf[2] = 0x15;
		cbuf[3] = 0x0A;	// ModeCompensateTrackingAutoGain
		cd_command(CD_CMD_TEST, &cbuf[0], 4);
		cd_wait_int();
		goto booting_cd;
	};


	debug_write("Bugged SetSession");
	debug_write("Sending SetSessionSuperUltraCommandSmash v2, please wait"); // DuckStation can get stuck here if you swap the disc and don't wait a few seconds (DuckStation auto starts the motor on disc swap which is actually super annoying since if this executes while it is doing the emulated motor on it will lock up, and it doesn't even need to work like that since real hardware doesn't and game code always starts up a swap disc for i.e. multi-disc games). DuckStation also always emulates a VC1A which triggers this code path with any Japanese BIOS.

	int8_t session = CD_SET_SESSION_2;
	cd_command(CD_CMD_SET_SESSION, (unsigned char *)&session, 1);
	cd_wait_int();
	cd_wait_int(); // There is a 3rd response we are ignoring by sending SetSession 1 next ASAP after SetSession 2.

	session = 1;
	cd_command(CD_CMD_SET_SESSION, (unsigned char *)&session, 1);
	cd_wait_int();
	cd_wait_int();

	goto booting_cd;
#endif // XSTATION

	goto booting_cd;









booting_cd:
	do_boot_cd();
};




static bool integrity_ok = false;

void main(void) {
	uint8_t cd_controller_version[4];

	// Undo all possible fuckeries during exploiting
	bios_reinitialize(); // Equivalent � un WarmReboot

	// Mute the audio
	audio_halt();

	// Initialize debug screen
	debug_init();

	debug_write("Romain");

	debug_write("Attendre dix secondes");
	attendre_dix_secondes();
	debug_write("Attendu");

	debug_write("Integrity check %sed", integrity_ok ? "pass" : "fail");
	if (!integrity_ok) {
		return;
	}
	debug_write("github.com/alex-free/tonyhax");

	bios_inject_disc_error();
	log_bios_version();

	debug_write("Resetting Drive");
	cd_drive_init();

	const int8_t version = CD_TEST_VERSION;
	cd_command(CD_CMD_TEST, (unsigned char *)&version, 1);
	cd_wait_int();
	cd_read_reply(cd_controller_version);	// Test Command $19,$20 gets the CDROM BIOS
	debug_write("CD BIOS: %x", *(uint32_t *) cd_controller_version);
	if (cd_controller_version[0] == 0x94) {
		bugged_setsession = true;
		enable_unlock =
		    false; // VC0 A and VC0 B are both from 1994 and don't support the getregion command to figure out if it is unlockable or not.
	} else if (cd_controller_version[1] == 0x05 && cd_controller_version[2] == 0x16 && cd_controller_version[0] == 0x95
	           && cd_controller_version[3] == 0xC1) {
		bugged_setsession =
		    true; // NOTE I don't think this will ever be triggered but just in case. Earliest SCPH-3000s and late SCPH-1000s are VC0B and later SCPH-3000s are VC1B. Only unlockable systems have VC1A it seems.
	} else if ((cd_controller_version[3] == 0xC2) || (cd_controller_version[3] == 0xC3)) {
		calibrate_laser = true;
	};


#if defined XSTATION
	debug_write("XSTATION defined");
#else
	debug_write("XSTATION not defined");
#endif

#if defined TOCPERFECT
	debug_write("TOCPERFECT defined");
#else
	debug_write("TOCPERFECT not defined");
#endif

#if defined FREEPSXBOOT
	debug_write("FREEPSXBOOT defined");
#else
	debug_write("FREEPSXBOOT not defined");
#endif

#if defined ROM
	debug_write("ROM defined");
#else
	debug_write("ROM not defined");
#endif


	debug_write("enable_unlock: %s", enable_unlock ? "true" : "false");



#if defined XSTATION
// On ne fait rien.
#else
	do {
		if (!enable_unlock)
			break;

		uint8_t cd_reply[16];
		// Run "GetRegion" test
		uint8_t test = CD_TEST_REGION;
		cd_command(CD_CMD_TEST, &test, 1);

		// Should succeed with 3
		if (cd_wait_int() != 3) {
			debug_write("Region read failed");
			return;
		}

		// Read actual region text and null terminate it
		int len = cd_read_reply(cd_reply);
		cd_reply[len] = 0;

		// Compare which is the fifth string we have to send to the backdoor
		if (strcmp((char *) cd_reply, "for Europe") == 0) {
			region_name = "European";
			p5_localized = "(Europe)";
		} else if (strcmp((char *) cd_reply, "for U/C") == 0) {
			region_name = "American";
			p5_localized = "of America";
		} else if (strcmp((char *) cd_reply, "for NETEU") == 0) {
			region_name = "NetYaroze (EU)";
			p5_localized = "World wide";
		} else if (strcmp((char *) cd_reply, "for NETNA") == 0) {
			region_name = "NetYaroze (US)";
			p5_localized = "World wide";
		} else if (strcmp((char *) cd_reply, "for Japan") == 0) {
			enable_unlock = 0;
		} else {
			// +4 to skip past "for "
			debug_write("Unsupported region: %s", (char *) (cd_reply + 4));
			return;
		};

		if (enable_unlock) { // Check again, this could be false now
#if defined TOCPERFECT // Get TOC via reset + unlock instead of unlock + opening/closing the drive lid for auto loading in TOCPerfect, thanks MottZilla!
			debug_write("Resetting drive");
			cd_drive_reset();
#endif
			debug_write("Unlocking drive");
			if (!unlock_drive())
				return;
		};

		break;
	} while (false);
#endif // XSTATION

	if (mcpro_check(MCPRO_PORT_0) == 0) {
		debug_write("GameID device detected in slot 1");
		gameid_device = true;
	};

	for (;;) {
		try_boot_cd();

		debug_write("Romain: Nous sommes revenus dans main()?");

		debug_write("BIOS re-init");
		bios_reinitialize();
		bios_inject_disc_error();
	};
};



// La première fonction exécutée. (Le nom de la fonction est défini dans secondary.ld par ENTRY).
void __attribute__((section(".start"))) start(void) {
	// Clear BSS
	bzero(&__BSS_START__, &__BSS_END__ - &__BSS_START__);

	// Calcule un auto CRC32 du programme et le compare avec celui calculé à la compilation.
	integrity_ok = integrity_test();

	main();

	_exit(0);
};




static void do_boot_cd(void) {
	bool is_psx_exe = false;
	int32_t read;

	/*
	We have to re-initialize the BIOS, stop, and init in that order to prevent the process from possibly freezing at this point on Japanese consoles.

	The first reason this is required is because the SetSessionSuperUltraCommandSmash screws up interrupts since we are sending the 2nd SetSession command before the possible 3rd interrupt (which is a second INT5 response sent if session 2 does not actually exist).

	The second reason is because of how we are using the BIOS controller functions, to go back to a clean state a bios re-initialization also accomplishes that.
	*/

	re_cd_init();

	/*
	 * Use the space the BIOS has allocated for reading CD sectors.
	 *
	 * The English translation of Mizzurna Falls (J) (SLPS-01783) depends on the header being
	 * present here (see issue #95 in GitHub).
	 *
	 * This address varies between PS1 and PS2.
	 */
	uint8_t * data_buffer = (uint8_t *) (bios_is_ps1() ? 0xA000B070 : 0xA000A8D0);

	debug_write("Checking game region");
#if defined TOCPERFECT
	if (CdReadSector(1, 15, data_buffer) !=
	        1) { // Real license data sector is copied to sector 15 by TOCPerfect Patch before it writes Japanese license data to sector 4 to allow booting via CD Player Swap Trick on early SCPH-3000 models
		debug_write("Failed to read sector");
		return;
	}
#else
	if (CdReadSector(1, 4, data_buffer) != 1) {
		debug_write("Failed to read sector");
		return;
	}
#endif

	const char * game_region;
	bool game_is_pal = false;
	/*
	 * EU: "          Licensed  by          Sony Computer Entertainment Euro pe   "
	 * US: "          Licensed  by          Sony Computer Entertainment Amer  ica "
	 * JP: "          Licensed  by          Sony Computer Entertainment Inc.",0x0A
	 *                                                                  |- character we use, at 0x3C
	 */
	switch (data_buffer[0x3C]) {
		case 'E':
			game_region = "European";
			game_is_pal = true;
			break;

		case 'A':
			game_region = "American";
			break;

		case 'I':
			game_region = "Japanese";
			break;

		default:
			game_region = "unknown";
	}

	// PS2s in PS1 mode can't switch video modes (at least like this from what we know), see https://github.com/socram8888/tonyhax/issues/25
	if ((bios_is_ps1() == true) && (game_is_pal != gpu_is_pal())) {
		debug_write("Switching video mode to %s for game region %s", game_is_pal ? "PAL" : "NTSC", game_region);
		debug_switch_standard(game_is_pal);
	} else {
		debug_write("Game region is %s", game_region);
	}

	// Defaults if no SYSTEM.CNF file exists
	uint32_t tcb = BIOS_DEFAULT_TCB;
	uint32_t event = BIOS_DEFAULT_EVCB;
	void * stacktop = BIOS_DEFAULT_STACKTOP;
	char * bootfile = "cdrom:PSX.EXE;1";

	char bootfilebuf[32];
	debug_write("Loading SYSTEM.CNF");

#if !defined(XSTATION)
	uint32_t system_cnf_lba = CdGetLbn("SYSTEM.CNF;1");
	if (system_cnf_lba != 0) {
		debug_write("SYSTEM.CNF LBA: %d", system_cnf_lba);
		cdr_80_min_assist(system_cnf_lba, data_buffer);
	}
#endif

	int32_t cnf_fd = FileOpen("cdrom:SYSTEM.CNF;1", FILE_READ);
	if (cnf_fd >= 0) {
		read = FileRead(cnf_fd, data_buffer, 2048);

		if (read < 0) {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
			const int32_t last_error = BIOS_FCBS[cnf_fd]->last_error;
#pragma GCC diagnostic pop
			debug_write("Failed to read. Error %d.", read, last_error);
			FileClose(cnf_fd);
			return;
		}
		FileClose(cnf_fd);

		// Null terminate
		data_buffer[read] = '\0';

		config_get_hex((char *) data_buffer, "TCB", &tcb);
		config_get_hex((char *) data_buffer, "EVENT", &event);
		config_get_hex((char *) data_buffer, "STACK", (uint32_t *) &stacktop);

#if defined TOCPERFECT
		if (config_get_string((char *) data_buffer, "BOOY", bootfilebuf)) {
			bootfile = bootfilebuf;
		} else {
			uint32_t errorCode = GetLastError();
			if (errorCode != FILEERR_NOT_FOUND) {
				debug_write("Open error %d", errorCode);
				return;
			}

			debug_write("Not found");
		}
	} // Always has SYSTEM.CNF
#else
		if (config_get_string((char *) data_buffer, "BOOT", bootfilebuf)) {
			bootfile = bootfilebuf;
		} else {
			uint32_t errorCode = GetLastError();
			if (errorCode != FILEERR_NOT_FOUND) {
				debug_write("Open error %d", errorCode);
				return;
			}

			debug_write("Not found");
		}
	} else {
		debug_write("No SYSTEM.CNF");
	}
#endif

	// Use string format to reduce ROM usage
	debug_write(" * %s = %x", "TCB", tcb);
	debug_write(" * %s = %x", "EVENT", event);
	debug_write(" * %s = %x", "STACK", stacktop);
	debug_write(" * %s = %s", "BOOT", bootfile);

	if (
	    (strcmp(bootfile, "cdrom:\\psx.exe") == 0) ||
	    // Cool Boarder's 3 (USA) (Beta) - http://redump.org/disc/75375/. Game does have save functionality, but we currently don't support betas.

	    (strcmp(bootfile, "cdrom:\\PSX.EXE;1") == 0) ||
	    // Dead Or Alive (USA) (Beta) (1-09-1998) - http://redump.org/disc/73759/. Game does not have save functionality yet implemented. We don't currently support betas either.
	    // Gokuu Densetsu: Magic Beast Warriors (Japan) - http://redump.org/disc/24258/.

	    (strcmp(bootfile, "cdrom:\\psx.exe;1") == 0) ||
	    // The Great Battle IV (Japan) - https://psxdatacenter.com/games/J/T/SLPS-00719.html.

	    (strcmp(bootfile, "cdrom:PSX.EXE;1") == 0)
	    // Tokimeki Memorial: Forever with You (Japan) (Shokai Genteiban) - http://redump.org/disc/6788/.
	    // Tokimeki Memorial: Forever with You (Japan) (Rev 1) - http://redump.org/disc/6789/.
	    // Tokimeki Memorial: Forever with You (Japan) (Rev 2) - http://redump.org/disc/33338/.
	    // Tokimeki Memorial: Forever with You (Japan) (Rev 4) - http://redump.org/disc/6764/.
	    // Gussun Oyoyo (Japan) - http://redump.org/disc/11336/
	    // All other PSX.EXE games without a system.cnf also match here ;)
	) {
		is_psx_exe = true;
	}

#if defined FAKE_MCPRO
	debug_write("DEBUG: forcing MCPro code path");
#else
	if (gameid_device) {
#endif
	int8_t bootfile_len = strlen(bootfile);
	//debug_write("Bootfile len: %d", bootfile_len);
	const char * base = "cdrom:"; // Device exe is loaded from.
	const char * slps = "SLPS_"; // Sony Licensed Product Serial.
	const char * scps = "SCPS_"; // Sony Computer Product Serial.
	const char * end = ";1";
	char * send_as_gameid_tmp = bootfile;

	char send_as_gameid[20];
	// c // 0
	// d // 1
	// r // 2
	// o // 3
	// m // 4
	// : // 5
	// S // 6
	// L or C // 7
	// P // 8
	// S // 9
	// _ // 10
	// #?? // 11
	// #?? // 12
	// #?? // 13
	// . // 14
	// #?? // 15
	// #?? // 16
	// ; // 17
	// 1 // 18
	// termination '\0' // 19

	if (is_psx_exe) {
		re_cd_init(); // Reset before next read.

		if (CdReadSector(1, 16, data_buffer) !=
		        1) { // No chance of overseek for PS2s because it is a very early sector at the inner part of the disc.
			debug_write("Failed to read sector 16");
			return;
		}

		unsigned char volume_creation_timestamp[17]; // 16 bytes for Volume Creation Timestamp + termination.

		for (int i = 0; i < 16; i++) {
			volume_creation_timestamp[i] = data_buffer[0x32D + i];
		}

		volume_creation_timestamp[16] = '\0';
		debug_write("PSX.EXE ID: %s", (char *)volume_creation_timestamp);
		const char * serial = get_psx_exe_gameid(volume_creation_timestamp); // See gameid-psx-exe.c.

		// Build full bootfile.
		if (is_scps) { // Returned by gameid-psx-exe.c. Since there are so few SCPS PSX.EXE games in comparison to the massive amount of SLPS, we default to SLPS unless we are told not to.
			mini_sprintf(send_as_gameid, "%s%s%s%s", base, scps, serial, end);
		} else {
			mini_sprintf(send_as_gameid, "%s%s%s%s", base, slps, serial, end);
		}

		/*
		Tests Arc The Lad Japan Rev 0/Rev 1
		if(strcmp(psx_exe_gameid, "cdrom:SCPS_100.08;1") != 0) {
		    debug_write("Mismatch");
		}
		*/

		if (strcmp(serial, "0") == 0) { // The library sends back a literal string containing '0' for no match.
			debug_write("Unknown PSX.EXE ID, unique GameID unavailable."); // As a last resort, we send PSX.EXE for gameid.
		}
	} else {
		if (bootfile_len >
		        19) { // Don't count termination. We got crazy shit like 'TEKKEN3\SLUS_004.02;1' to deal with, that looks ugly in the pico memcard index.txt file that we need to clean up. I think it is too large so the pico memcard does stuff like TEKKEN3\SLUS_004.02<invalid character><invalid character>, when it should be 'TEKKEN3\SLUS_004.02;1'. Anyways, the idea is to make it shorter without the parent dir to avoid this.
			// Strip everything except the executable name (last 13 bytes). I.e. 'SLPS_123.45;1<termination>'.
			send_as_gameid_tmp = &send_as_gameid_tmp[bootfile_len - 13];
			//debug_write("Stripped: %s", send_as_gameid_tmp);
			mini_sprintf(send_as_gameid, "%s%s", base, send_as_gameid_tmp); // Build it back, 'cdrom:XXXX_XXX.XX;1<termination>'.
		} else { // is 19 (20 including termination) or less so is safe. If it is less, then terminator will get copied anyways cutting it short.
			strcpy(send_as_gameid,
			       send_as_gameid_tmp); // Note that send_as_gameid_tmp was previously assigned to the bootfile string.
		}
	}

	debug_write("Sending %s as gameid", send_as_gameid);
	mcpro_sendid(
	    send_as_gameid); // Sends the bootfile string as-is if the bootfile string itself is not greater then 20, or if there isn't a PSX.EXE GameID match. Otherwise, this got modified from the bootile string.
#if !defined FAKE_MCPRO
}
#endif

re_cd_init(); // Reset one last time to avoid potential lockups (here be dragons)

/*
 * SetConf is run by BIOS with interrupts disabled.
 *
 * If an interrupt happens while the BIOS is reinitializing the TCBs (thread control blocks),
 * the interrupt handler will store the current thread state in the zero address, wiping
 * vital data, like the interrupt trampoline at 0x80.
 *
 * We do not need to reenable the interrupts because SetConf already does it for us.
 */
debug_write("Configuring kernel");
EnterCriticalSection();
SetConf(event, tcb, stacktop);

#if !defined TOCPERFECT
	if (did_read_mc) // before clearing RAM (which contains our mem card buffer if applicable) but after last bios_reinitalize/setconf()
	parse_memcard_save_gameshark_codes();
#endif

debug_write("Clearing RAM");
bzero(user_start, &__RO_START__ - user_start);

char *append_bypass_bootfile = "cdrom:\\APPEND.EXE;1";

// Only 2 known no-swap bypass games that work with the Append No Swap Bypass (By mdmdj) method
if ((strcmp("cdrom:\\SLPM_861.84;1", bootfile)) == 0) { // BeatMania Append 3rdMix
	bootfile = append_bypass_bootfile;
	//debug_write("Append No Swap Bypass detected");
	// no anti-piracy other then key disc in this one
}

if ((strcmp("cdrom:\\SLPM_862.29;1", bootfile)) == 0) { // BeatMania Append GottaMix
	bootfile = append_bypass_bootfile;
	is_beat_mania_append_gottamix = true; // used for anti-piracy bootfile match replacement
	//debug_write("Append No Swap Bypass detected");
}

debug_write("Reading executable header");

#if !defined(XSTATION)
// CdGetLbn() needs any cdrom:\\, cdrom:\, or cdrom: in the bootfile string from SYSTEM.CNF to be stripped out. The function below is by Nicholas Noble
char *bootfile_for_CdGetLbn = 0;
uint32_t hash = 5381;
for (unsigned i = 0; i < 8; i++) {
	hash = ((hash << 5) + hash) ^ bootfile[i];

	switch (hash) {
		case 0x5b730b88:
		case 0xc9d47cd4:
		case 0x04641708:
			bootfile_for_CdGetLbn = bootfile + i + 1;
			break;
	}
}

//debug_write("CdGetLbn BOOTFILE NAME: %s", bootfile_for_CdGetLbn);
const uint32_t bootfile_lba = CdGetLbn(bootfile_for_CdGetLbn);

if (bootfile_lba > 0) {
	debug_write("BOOTFILE LBA: %d", bootfile_lba);
	cdr_80_min_assist(bootfile_lba, data_buffer);
}

#endif

int32_t exe_fd = FileOpen(bootfile, FILE_READ);
if (exe_fd < 0) {
	debug_write("Open error %d", GetLastError());
	return;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
file_control_block_t *exe_fcb = *BIOS_FCBS + exe_fd;
#pragma GCC diagnostic pop

read = FileRead(exe_fd, data_buffer, 2048);
if (read < 0) {
	debug_write("Failed to read. Error %d.", exe_fcb->last_error);
	FileClose(exe_fd);
	return;
}

/*
 * Patch executable header like stock does. Fixes issue #153 with King's Field (J) (SLPS-00017).
 * https://github.com/grumpycoders/pcsx-redux/blob/a072e38d78c12a4ce1dadf951d9cdfd7ea59220b/src/mips/openbios/main/main.c#L380-L381
 */
exe_header_t *exe_header = (exe_header_t *) data_buffer;
exe_header->offsets.initial_sp_base = stacktop;
exe_header->offsets.initial_sp_offset = 0;

/*
 * Patch executable load size, capping it to the file size.
 *
 * According to https://github.com/socram8888/tonyhax/issues/161,
 * Kileak, The Blood (J) (SLPS-00027) specifies in its header a an invalid load size, larger
 * than the actual executable.
 *
 * While the BIOS does not validate this, we do to ensure the file could be read in its
 * entirety and detect possible CD read errors.
 */
uint32_t actual_exe_size = exe_fcb->size - 2048;
if (actual_exe_size < exe_header->offsets.load_size) {
	exe_header->offsets.load_size = actual_exe_size;
}

if (!exe_file_okay(exe_header)) {
	FileClose(exe_fd);
	return;
}

/*
uint32_t sum;
uint8_t prev = 0;
uint8_t next;
uint8_t * ce = (uint8_t *) 0xC000;

for (int i = 0; i < 0x100; i++)
{
    //debug_write("%x: @ %x", &ce[i], ce[i]);
    next = ce[i];
    sum = prev + next;
    sum &= 0xFF;
    prev = sum;
}
debug_write("Cheat engine checksum: %x", sum);
for (volatile int i = 0; i < 0x100000; i++);  // won't be optimized out by -Os, pause

uint8_t * codes = (uint8_t *) 0xD000;

for (int i = 0; i < 0x1FFB; i++)
{
    //debug_write("%x: @ %x", &codes[i], codes[i]);
    next = codes[i];
    sum = prev + next;
    sum &= 0xFF;
    prev = sum;
}
debug_write("Cheat engine enabled codes Checksum: %x", sum);
for (volatile int i = 0; i < 0x100000; i++);  // won't be optimized out by -Os, pause
*/

// If the file overlaps tonyhax, we will use the unstable LoadAndExecute function
// since that's all we can do.
if ((uint8_t *) exe_header->offsets.load_addr + exe_header->offsets.load_size >= &__RO_START__) {
	debug_write("Executable won't fit. Using buggy BIOS call.");
	// Restore original error handler
	bios_restore_disc_error();

#if !defined XSTATION
#if !defined AP_BYPASS_DISABLE
	activate_anti_anti_piracy(bootfile, (int32_t) exe_header->offsets.load_addr);
#endif
#endif

	if ((did_read_mc) && (!cheat_engine_installed)) {
		install_cheat_engine();
	}

	LoadAndExecute(
	    bootfile,
	    exe_header->offsets.initial_sp_base,
	    exe_header->offsets.initial_sp_offset
	);
	return;
}

debug_write(
    "Loading executable (%d bytes @ %x)",
    exe_header->offsets.load_size,
    exe_header->offsets.load_addr
);

/*
https://github.com/socram8888/tonyhax/issues/161

Kileak, The Blood (Japan) - http://redump.org/disc/14371/ specifies the wrong executable filesize (offset 0x1C in PSX.EXE). The filesize given (643072) includes the PSX.EXE header sector, when it is mandated to NOT include it in the total filesize.

From No $ PSX SPX:
===============================
000h-007h ASCII ID "PS-X EXE"
008h-00Fh Zerofilled
010h Initial PC (usually 80010000h, or higher)
014h Initial GP/R28 (usually 0)
018h Destination Address in RAM (usually 80010000h, or higher)
01Ch Filesize (must be N*800h) (excluding 800h-byte header) THIS RIGHT HERE
020h Data section Start Address (usually 0)
024h Data Section Size in bytes (usually 0)
028h BSS section Start Address (usually 0) (when below Size=None)
02Ch BSS section Size in bytes (usually 0) (0=None)
030h Initial SP/R29 & FP/R30 Base (usually 801FFFF0h) (or 0=None)
034h Initial SP/R29 & FP/R30 Offs (usually 0, added to above Base)
038h-04Bh Reserved for A(43h) Function (should be zerofilled in exefile)
04Ch-xxxh ASCII marker
"Sony Computer Entertainment Inc. for Japan area"
"Sony Computer Entertainment Inc. for Europe area"
"Sony Computer Entertainment Inc. for North America area"
(or often zerofilled in some homebrew files)
(the BIOS doesn't verify this string, and boots fine without it)
xxxh-7FFh Zerofilled
800h... Code/Data (loaded to entry[018h] and up)
===============================
*/

read = FileRead(exe_fd, exe_header->offsets.load_addr, exe_header->offsets.load_size);
if (read < 0) {
	debug_write("Failed to read. Error %d.", exe_fcb->last_error);
	return;
}

FileClose(exe_fd);

debug_write("Starting");

// Restore original error handler
bios_restore_disc_error();

#if !defined XSTATION
	#if !defined AP_BYPASS_DISABLE
		activate_anti_anti_piracy(bootfile, (int32_t) exe_header->offsets.load_addr);
	#endif
#endif

if ((did_read_mc) && (!cheat_engine_installed)) {
	install_cheat_engine();
}

// Games from WarmBoot start with interrupts disabled
EnterCriticalSection();

// FlushCache needs to be called with interrupts disabled
FlushCache();

DoExecute(&exe_header->offsets, 0, 0);
};



