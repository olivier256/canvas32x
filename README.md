# canvas32x : socle de développement Sega 32X

Ce dépôt réunit le kit de démarrage (`kit32x/`), les primitives canvas SH2 et
un jeu d'exemple. Le canvas fournit le démarrage et la coordination des deux
SH2; le jeu définit le mode vidéo et son cycle de rendu.

Ce dépôt ne se modifie pas pour un jeu : on le copie (voir « Nouveau
projet »). Une amélioration du kit faite dans un projet est reportée ici.

Commandes de l'exemple :

| Commande       | Effet                              |
|----------------|------------------------------------|
| Croix          | déplace le vaisseau                |
| C (maintenu)   | plus vite                          |
| A (maintenu)   | arrête le défilement               |
| B (maintenu)   | défilement à l'envers              |

## Construire

Une fois pour toutes, sur le Mac (20 à 40 minutes) :

```sh
xcode-select --install          # si ce n'est pas déjà fait
brew install gmp mpfr libmpc
kit32x/build-cross.sh           # → ~/opt/cross/bin
```

Puis, dans le projet, avec `icd_mars.bin` (l'ICD 32X de Sega, 1040
octets, non versionné) à la racine :

```sh
make                 # → canvas32x.32x, à ouvrir dans BlastEm
make AUTOPAD=0x48    # manette simulée (A + droite) → canvas32x-autopad.32x
make clean
```

Options : `TITLE="MON JEU"` (nom dans l'en-tête), `ROM_SIZE=524288`,
`EXTRA_CFLAGS=...`, `CROSS=` (dossier des outils, `~/opt/cross/bin` par
défaut ; sinon ceux du `PATH`). Le Makefile marche avec le `make` de macOS (3.81).
Les versions des outils et les difficultés rencontrées lors de leur
construction sont consignées dans [DEVELOPMENT.md](./DEVELOPMENT.md).

## Le canvas SH2

Le canvas synchronise le Master et le Slave, fournit des primitives matérielles
et démarre `masterMain()` une fois la synchronisation initiale terminée. Il ne
choisit pas le mode vidéo ni le cycle de rendu : ces décisions appartiennent
au jeu, comme les méthodes abstraites d'une classe.

Le jeu implémente `masterMain()` et `canvasDraw(firstLine, lineStep)` déclarés
dans [`src/canvas.h`](./src/canvas.h). `start_slave()` appelle continuellement
`canvasDraw(1, 2)` après la publication d'une nouvelle image. Le Master peut
dessiner ses lignes, synchroniser les SH2 et échanger les frame buffers selon
les besoins du jeu. `initLineTable(width, lines)` construit la table Packed
Pixel; `swapFrameBuffer()` et `getPixelAddr(width, x, y)` sont les primitives
de base. L'état partagé entre SH2 reste à gérer avec `CACHE_THROUGH()` et les
barrières mémoire.

## Jeu d'exemple

[`src/example_game.c`](./src/example_game.c) et
[`src/example_game.h`](./src/example_game.h) contiennent la boucle Master, la
logique du vaisseau et sa structure `Scene`, séparées du canvas.
[`src/genesis.c`](./src/genesis.c) fournit l'entrée 68000 de l'exemple :
initialisation du VDP et transmission des deux manettes. La croix
directionnelle déplace le vaisseau; C accélère son déplacement, A arrête le
défilement du fond et B l'inverse.

L'exemple compose un plan de tiles qui boucle et un sprite. `plane.c/.h`
dessine les lignes du plan avec défilement; `sprite.c/.h` dessine le vaisseau
dans la zone overwrite, où l'index de couleur 0 est transparent. Ces modules
sont des outils de rendu de l'exemple, pas des exigences du canvas. Les images
sont décrites dans `assets/assets.txt` et converties à la compilation.

## Organisation

```
Makefile           make → <nom du dossier>.32x
src/               canvas SH2, application d'exemple et moteurs de rendu
  canvas.c/.h      synchronisation et primitives du canvas
  example_game.c/.h boucle Master, logique et rendu du vaisseau
  genesis.c        point d'entrée de l'exemple pour le 68000
  plane.c/.h       moteur d'exemple : lignes de plan de tiles 16x16
  sprite.c/.h      moteur d'exemple : sprites, index 0 transparent
assets/            images BMP 8 bits + assets.txt, convertis par make
kit32x/            identique d'un projet à l'autre
  sh2_start.S      démarrage des SH2 (vecteurs, initialisation CPU, BSS)
  sh2.ld           carte mémoire SH2 (tout en SDRAM, 224 Ko)
  md68k.s          côté 68000 : vecteurs, en-têtes, ICD, boucle VBlank/manette
  genesis.c        synchronisation 32X en C 68000
  hw32x.h          registres, frame buffer, palette, échange, COMM
  assets_types.h   types produits par img2c (Tileset, Tilemap, Sprite)
  img2c.c          conversion des images (outil hôte, compilé par make)
  build-cross.sh   construit les outils SH2 et 68000
  test/            banc BlastEm 1.0.0 instrumenté, en headless
icd_mars.bin       non versionné (code Sega)
```

## Nouveau projet

```sh
cp -R ~/dev/canvas32x ~/dev/monjeu && cd ~/dev/monjeu
rm -rf .git build *.32x && git init
make                                 # → monjeu.32x (le nom vient du dossier)
```

`icd_mars.bin` est copié avec le reste (il n'est pas versionné, mais il
est dans le dossier). Pour remplacer l'exemple, conserver `canvas.c/.h`,
remplacer `example_game.c/.h` par une application qui fournit `masterMain()`
et `canvasDraw()`, puis adapter `assets/`. Le jeu doit aussi fournir
`genesis_main()` dans `src/genesis.c` pour son code 68000. Retirer aussi
`plane.c/.h` ou
`sprite.c/.h` s'ils ne sont pas utilisés. `kit32x/` et le `Makefile` restent
tels quels.

## C et assembleur SH2

Pour le code SH2 de `src/`, une fonction déclarée dans un `.h` peut être
écrite en C (`.c`) ou en assembleur (`.S`, avec un S majuscule : il passe
par le préprocesseur). Le Makefile compile automatiquement les `.c` et `.S`
SH2 de `src/` (`src/genesis.c` est réservé au 68000), puis l'éditeur de liens
relie les appels. Règles :

- une seule définition par fonction : pour garder la version C comme
  référence, l'entourer de `#ifndef MA_FONCTION_ASM` (ou la sortir de
  `src/`) ;
- en assembleur, le nom porte le `_` de gcc : `SYMBOL(nom)`, voir
  `kit32x/sh2_start.S` ; `#include "assets_types.h"` donne la position
  des champs des structures ;
- convention d'appel de gcc : arguments dans R4 à R7 (la suite sur la
  pile), résultat dans R0, R8 à R14 rendus intacts, PR sauvegardé si la
  routine en appelle une autre ;
- instructions SH2 seulement (`-Wa,--isa=sh2` les vérifie).

## C 68000

`kit32x/genesis.c` et `src/genesis.c` sont compilés séparément pour le 68000,
sans bibliothèque C, avec `-m68000 -mpcrel`. Après l'ICD, la cartouche est
visible à l'adresse `0x880000` : le code C doit donc garder ses références
internes relatives au PC. `md68k.s` conserve les vecteurs, en-têtes, l'ICD,
le trampoline et les routines matérielles `init_pad()` et `read_pad(pad)`
(0 pour P1, 1 pour P2). `start_genesis()` initialise les ports manette,
effectue la synchronisation COMM0/FM avec les SH2, puis appelle le
`genesis_main()` fourni par le jeu.

## Ce que fournit le kit

- **Démarrage** : l'initialisation 32X copie l'image SH2 (ROM 10000h) en
  SDRAM (0600 0000h). `_start` initialise chaque CPU ; le Master efface
  la BSS avant d'appeler `start_master()`. Le canvas synchronise les deux
  SH2 puis appelle `masterMain()`; le jeu gère le rendu, l'échange des frame
  buffers et le partage du travail. Pas d'interruptions.
- **COMM** : COMM0 sert à la synchronisation initiale. La démo utilise COMM1
  et COMM2 pour échanger le numéro d'image entre les SH2 et COMM4/COMM5 pour
  les manettes (octet SACBRLDU, 1 = appuyé, `HW_PAD_*`). Le protocole de
  rendu et les autres registres restent au choix du jeu.
- **Vidéo** : mode Packed Pixel, affichage de 320 x 224 lignes (240 en PAL
  si le mode 240 lignes est actif). `hw32x.h` expose la palette et les vues
  du frame buffer ; `swapFrameBuffer()` demande l'échange et attend son
  acquittement.
- **Mémoire partagée entre SH2** : `CACHE_THROUGH(&x)` et `barrier()`.
- **Images** (`assets/assets.txt`) : `plane nom fichier.bmp` (découpé en
  tiles 16 x 16 dédupliquées, dimensions en tiles puissances de 2) et
  `sprite nom fichier.bmp`. make produit `build/assets.h` : variables
  `asset_<nom>`, `asset_tiles`, `asset_palette` (celle de la première
  image).

## Règles à connaître

- Frame buffer et palette : accès 16 ou 32 bits seulement, jamais
  `memcpy`/`memset`. `-fno-tree-loop-distribute-patterns` empêche gcc d'en
  mettre de lui-même.
- Palette : en mode Blank ou pendant les blanks.
- Les octets nuls sont ignorés dans la zone overwrite (2402 0000h).
- Un échange de frame buffer n'a lieu qu'au VBlank : ne jamais le supposer
  immédiat, même à l'initialisation.
- Une donnée écrite par un SH2 et lue par l'autre passe par
  `CACHE_THROUGH()` ; le signal qui l'annonce (COMM) est écrit après
  `barrier()`.
- Image SH2 + BSS : 224 Ko au plus (l'éditeur de liens s'arrête sinon).

## Tester sans console (banc BlastEm headless)

```sh
kit32x/test/setup_blastem.sh ~/emu      # Linux : BlastEm 1.0.0 instrumenté
make test                               # 300 trames, résultats dans build/test
```

Sur Apple Silicon, préciser le chemin du BlastEm x86_64 instrumenté validé
pour les tests 32X :

```sh
BLASTEM=/chemin/vers/blastem-x86_64-instrumente make test
```

Le montage BlastEm, ses limites et les résultats de référence sont décrits
dans [DEVELOPMENT.md](./DEVELOPMENT.md).

`run_rom.sh` donne les images/s et la ligne où le Master demande
l'échange (fin du dessin). BlastEm compte chaque trame deux fois en
headless (le script compense) et n'émule pas la FIFO du frame buffer : ses
mesures de vitesse sont un minimum, seule la console donne la vraie
vitesse. Le test headless confirme l'exécution des SH2 et les échanges de
frame buffer, mais ne valide pas à lui seul l'image composite 32X affichée.
Dans les captures, la dernière ligne (223) montre déjà l'image suivante :
c'est l'instant de la capture, pas un défaut du dessin.

## Travailler avec Claude

La compétence « portage-32x » (compte Claude) décrit la méthode, cette
organisation et les pièges connus. Dans un nouveau chat, joindre :

- le projet en zip, sans `build/` ni ROM : `git archive -o monjeu.zip HEAD` ;
- les trois BIOS 32X (`32X_G_BIOS.bin`, `32X_M_BIOS.bin`,
  `32X_S_BIOS.bin`) et `icd_mars.bin` (1040 octets) : Claude repart d'un
  espace vide à chaque chat et ne peut pas les garder ;
- une phrase d'objectif (« porter le moteur de SuperVDP dans ce
  projet »).

Claude construit alors le banc BlastEm 1.0.0 instrumenté
(`kit32x/test/`), compile avec les paquets Ubuntu `gcc-sh-elf`,
`binutils-sh-elf` et `binutils-m68k-linux-gnu`, et vérifie la ROM en
headless.
