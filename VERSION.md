# Historique

## 0.1 : canvas32x, le kit32x et sa mini-démo

Modèle de projet Sega 32X, à copier pour chaque nouveau projet : premier
environnement de développement 32X simple et réutilisable, tiré du portage
d'AMB96 (qui, lui, reste tel quel).

- `kit32x/` : démarrage des SH2 (`sh2_start.S`), carte mémoire
  (`sh2.ld`), programme 68000 (`md68k.s` : démarrage 32X, manette dans
  COMM0, option `AUTOPAD`), accès au matériel (`hw32x.h`, `hw32x.c` :
  registres, frame buffer, palette, échange au VBlank, `memcpy`/`memset`),
  conversion des images BMP 8 bits (`img2c.c`, outil hôte compilé par
  make), construction des compilateurs (`build-cross.sh`, sh-elf-gcc
  15.3.0 et binutils 2.45.1 dans `~/opt/cross`), banc BlastEm headless
  (`test/`).
- `Makefile` : `make` → `<projet>.32x`, compatible avec le make de macOS ;
  les `.S` de `src/` sont optionnels.
- README : nouveau projet, C et assembleur, travailler avec Claude.
- Mini-démo (`src/`) : un plan qui défile, un sprite, la manette ; les deux
  SH2 se partagent les lignes. Le plan est dessiné en mots longs (lectures
  alignées, décalage selon `scrollX & 3`), en C seul.
- Résultat dans BlastEm 1.0.0 : 60 images/s, dessin fini vers la ligne 40
  à 75 de la trame suivante ; captures identiques au rendu attendu pour
  les quatre phases du défilement.

## 0.2 : construction sur macOS récent

Corrections trouvées en construisant les outils sur un Mac Apple Silicon.

- binutils et gcc utilisent la zlib du système (`--with-system-zlib`) : la
  copie qu'ils embarquent est trop ancienne pour le SDK des macOS récents
  (`fdopen` redéfini, erreur dans `zutil.c`).
- libgcc est compilée sans `-j` : certaines règles propres au SH
  (`unwind-dw2-Os-4-200.o`) ne dépendent pas de `libgcc_tm.h` et échouent
  si make les lance trop tôt, ce qui arrive avec beaucoup de cœurs.
- Makefile : les outils de `~/opt/cross/bin` (variable `CROSS`) sont
  appelés par leur chemin complet. Le make de macOS (3.81) lance les
  commandes simples sans tenir compte du `PATH` modifié dans le Makefile :
  `sh-elf-gcc` restait introuvable.

## 0.3 : première initialisation 68000 en C

- `kit32x/genesis.c` prend en charge une première partie du démarrage
  Mega Drive : configuration du Z80 et du VDP, puis synchronisation avec
  les SH2 via COMM0 et le bit FM.
- `kit32x/build-cross.sh` construit maintenant aussi `m68k-elf-gcc`, sans
  bibliothèque C ; le Makefile compile ce fichier avec `-m68000 -mpcrel`
  et le lie à l'image 68000.
- `md68k.s` conserve les vecteurs, les en-têtes ROM, l'ICD et le code de
  transition. La boucle VBlank/manette et `read_pad` restent en assembleur.
- L'image 68000 liée est vérifiée puis complétée à 64 Ko avant l'image SH2,
  qui commence toujours à l'offset `0x10000` dans la ROM.
