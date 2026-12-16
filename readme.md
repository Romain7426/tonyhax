

Fork de https://github.com/alex-free/tonyhax/



non fonctionnel



À fin de le relire





Doc officiel: 



https://psx.arthus.net/sdk/Psy-Q/DOCS/Devrefs/



En particulier:



https://psx.arthus.net/sdk/Psy-Q/DOCS/Devrefs/os.pdf





==================



Éventuellement:



https://archive.org/details/net-yaroze-software-development-disc-pc-sony-playstation-europe



<<

La Net Yaroze (ネットやろうぜ) est le kit de développement officiel Sony pour la PS1, destiné aux développeurs amateurs. ⁠ Lancé en 1996 au Japon, 1997 en Europe/US. ⁠ Prix : \~$750 US / £550 EU.

PC requis : 486DX2 66 MHz, 4 Mo RAM, 10 Mo disque, modem 14.4 kbps ⁠

>>



https://en.wikipedia.org/wiki/List\_of\_Net\_Yaroze\_games



==================



Sony ne documente pas leur BIOS/KERNEL. Sony veut que les programmeurs utilisent leur libc.



Néanmoins, par désassemblage de la libkernel, il fut trouvé que:



le BIOS/KERNEL de la PS1 expose trois tables de fonctions et deux syscalls:

&#x20;- la table A0 à l'adresse 0x200

&#x20;- la table B0 à l'adresse 0x400

&#x20;- la table C0 à l'adresse 0x600



Chaque table fait 192 entrées × 4 octets = 768 octets (0x300).



Et les deux syscalls:

&#x20;- extern void EnterCriticalSection();

&#x20;- extern void ExitCriticalSection();



pour désactiver et réactiver les IRQ de façon atomique (sinon la désactivation et la réactivation pourrait être interrompue).



==================



La mémoire est divisée en trois régions (MIPS R3000A):



Région	Préfixe		Cache

KUSEG	0x00000000	Oui (par défaut)

KSEG0	0x80000000	Oui

KSEG1	0xA0000000	Non



NB: 0x80000000 est une taille de 512Mo.



KUSEG est utilisé quand le CPU est en mode user (C0.Status.ERL = 0)

KSEG0 est utilisé quand le CPU est en mode kernel (C0.Status.ERL = 1)



Le mode  user est limité dans son accès mémoire et aux registres.



Le CPU de la PS1 tourne toujours en mode kernel (ERL=1). 

KUSEG (0x00000000+) existe mais n'est jamais utilisé



De fait, le code est chargé à 0x80000000+ (KSEG0)



On utilise KSEG1 (0xBF...) pour les accès aux périphériques (GPU, CD, SIO) ou quand on veut s'assurer que la lecture/écriture n'est pas optimisée par le cache. Pour une simple adresse RAM, c'est inutile mais pas dangereux.



==================



Ainsi, pour accèder au lecteur de CD, on peut utiliser l'adresse: 0xBF801800



==================



La PS1 n'a pas de MMU.



Le BIOS de la PS1 propose des threads coopératifs.



La mémoire vive de la PS1 s'élève à 2 Mo.



La mémoire du GPU s'élève à 1 Mo.



==================



Au boot, le BIOS PS1 a deux descripteurs pré-ouverts au boot, pas trois :



FD	Nom	Device

0	std\_in	tty00: (input clavier via DUART)

1	std\_out	tty00: (output texte via DUART)



Il n'y a pas de stderr (pas de fd=2).





Le BIOS désactive le TTY au boot en écrivant 0 dans \[A000B9B0h] (mode Dummy-TTY). ⁠ Concrètement :



std\_out (fd=1) → va nulle part (dummy)

std\_in (fd=0) → ne lit rien



Donc pour écrire sur l'écran, il faut se coltiner des polices et de la gestion d'écran.



==================



















