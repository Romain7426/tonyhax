
#pragma once
#include <stdint-gcc.h>

#define _REG32(x) (*((volatile uint32_t *) x))
#define _REG16(x) (*((volatile uint16_t *) x))

#define I_STAT _REG32(0x1F801070)
#define I_MASK _REG32(0x1F801074)

enum { INT_VBLANK = (1 << 0) };
enum { INT_GPU = (1 << 1) };
enum { INT_CDROM = (1 << 2) };
enum { INT_DMA = (1 << 3) };
enum { INT_TMR0 = (1 << 4) };
enum { INT_TMR1 = (1 << 5) };
enum { INT_TMR2 = (1 << 6) };
enum { INT_JOYPAD = (1 << 7) };
enum { INT_SIO = (1 << 8) };
enum { INT_SPU = (1 << 9) };
enum { INT_LIGHTGUN = (1 << 10) };

/*
0x1F801070 est I_STAT — le registre de statut des interruptions (16 bits). 

Quand une interruption survient, le périphérique met à 1 le bit correspondant dans I_STAT.

I_MASK (0x1F801074) - Les interruptions à zéro sont ignorées.

Pour que une interruption soit prise en compte, il faut I_STAT & I_MASK.
Ensuite, il faut que les interruptions soient actives dans le registre C0 (via le bit 10 de C0.Cause ; C0.Status.IE).

C'est ce que le BIOS vérifie à chaque instruction fetch.

Alors le CPU saute à l'exception vector.

Le CPU sauve automatiquement :                              ¦
¦    - PC + 4  ?  $EPC (EPC = 0x80100000)                       ¦
¦    - C0.Status.IE ? 0 (désactive les IRQs pendant le handler)  ¦
¦    - Set le bit 10 de C0.Cause (code d'exception = 0x80)      ¦
¦                                                                 ¦
¦    Saut à l'exception vector :                                 ¦
¦      - Vector 0 (interrupt) : 0x80100080                       ¦
¦      - Vector 2 (TLB) : 0x80100180  


Le handler BIOS (à 0x80100080) :                            ¦
¦    a) Sauve les registres sur la pile                           ¦
¦    b) Lit I_STAT pour savoir quelle IRQ c'est                  ¦
¦    c) Acknowledge : écrit le bit dans I_STAT (clear)           ¦
¦    d) Appelle le handler correspondant (VBlank, CD, pad, etc.) ¦
¦    e) Restaure les registres                                    ¦
¦    f) Saut à $EPC (reprend le code qui était en cours)


*/


/*
C0.Status.IE (bit 1)
Une seule question : « Les interruptions sont-elles autorisées ? »

Valeur	Effet
0	Aucune IRQ ne sera traitée (même si I_STAT et I_MASK disent que c'est le moment)
1	Les IRQs peuvent être traitées (si I_STAT & I_MASK ? 0)

C'est un interrupteur global on/off.

C0.Cause
Une autre question : « Qu'est-ce qui s'est passé ? »

C'est le registre qui décrit l'exception/IRQ en cours :

Bits	Champ	Rôle
6–2	EXCCODE	Type d'exception (0=reset, 1=undefined instr, 2=EBUSY, 3=Interrupt, 4=AdEL, 5=AdES, 6=Load, 7=Store, 8=Syscall, …)
10	EXCCODE bit 10	Set si c'est une IRQ (code = 0x800)
4–0	IP	Masque des IRQs pending (mirror de I_STAT)
11	BM	Bad Memory (erreur de type)
12	BD	Branch Delay (l'exception est dans un slot de branch delay)
13	CE	Coprocessor Exception
14	EXL	Exception Level (1 = on est déjà dans un handler)


C0.Status.IE = 0 ne désactive que les IRQs. 
C0.Cause.EXL = 1 désactive toutes les exceptions.

*/

#define GPU_STAT _REG32(0x1F801814)











/*
SYSCALL

Dans EXCCODE, il est écrit que "8=Syscall". Quid?

L'instruction syscall est une instruction MIPS standard (code 0x0C, opcode 0x00) qui déclenche une exception synchrone de type 8.

li $4, 0x01      # Numéro du syscall dans $a0
syscall          # ? Exception 8 (Syscall)   


Le CPU saute à l'exception vector (comme pour une IRQ)
Le CPU écrit dans C0.Cause : EXCCODE = 8
Le handler (installé par le BIOS) lit $a0 pour savoir quel syscall c'est
Le handler dispatche dans sa table



La table des syscalls PS1 contient trois entrées:

Num	Fonction	Comportement
SYS(00h)	NoFunction()	Ne fait rien (retour immédiat)
SYS(01h)	EnterCriticalSection()	Désactive les IRQs (clear bits 2 et 10 de C0.Status). Retourne 1 si les deux bits étaient set, 0 sinon
SYS(02h)	ExitCriticalSection()	Réactive les IRQs (set bits 2 et 10 de C0.Status). Pas de valeur de retour
SYS(04h)–SYS(FFFFFFFFh)	—	Appelle DeliverEvent(F0000010h, 4000h) (comportement pour numéro invalide)


*/

