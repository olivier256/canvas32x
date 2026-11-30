# Notes de développement et de diagnostic

Ce fichier complète le [README](./README.md) avec les versions d'outils,
les problèmes rencontrés et les limites des tests. Les chemins sous `/tmp`
mentionnés ci-dessous sont temporaires et ne font pas partie du dépôt.

## Chaîne de compilation locale

`kit32x/build-cross.sh` construit dans `~/opt/cross` (ou `PREFIX`) :

- binutils 2.45.1 pour `sh-elf` et `m68k-elf` ;
- GCC 15.3.0 pour SH2 et 68000, sans bibliothèque C ; `libgcc` est aussi
  construite pour le SH2.

Sur macOS, il faut les outils en ligne de commande Xcode et Homebrew avec
`gmp`, `mpfr` et `libmpc` :

```sh
xcode-select --install
brew install gmp mpfr libmpc
kit32x/build-cross.sh
```

Sur Debian ou Ubuntu, les dépendances indiquées par le script s'installent
avec :

```sh
sudo apt install build-essential libgmp-dev libmpfr-dev libmpc-dev \
  zlib1g-dev curl xz-utils
kit32x/build-cross.sh
```

Le Makefile choisit les outils dans `~/opt/cross/bin` par défaut. Pour un
autre emplacement, utiliser `CROSS=/chemin/bin`. Le script construit les
outils depuis GNU ; prévoir environ 20 à 40 minutes selon la machine.

### Pièges déjà corrigés dans le script

- Les versions de zlib embarquées dans les sources GNU posaient problème
  avec les SDK récents de macOS. La configuration utilise `--with-system-zlib`.
- Certaines règles de `libgcc` SH omettent une dépendance d'en-tête. Le
  script construit cette cible sans parallélisme après la compilation GCC.
- Le `make` de macOS (3.81) ne prend pas toujours en compte un `PATH`
  modifié dans le Makefile. Les outils du préfixe local sont donc appelés
  par leur chemin complet.
- En cas d'échec, consulter les journaux sous `~/opt/cross-build` et ne
  supprimer que le répertoire `build-*` correspondant avant de relancer.
  Les archives sources téléchargées sont conservées.

Le code C 68000 est compilé sans runtime C avec `-m68000 -mpcrel`.
Après l'ICD, la cartouche est visible à `0x880000` : les références internes
doivent rester relatives au PC. L'image liée est complétée jusqu'à 64 Ko
avant l'ajout de l'image SH2.

## BlastEm instrumenté

Le banc utilise BlastEm 1.0.0 et
[`blastem-1.0.0-instrumentation.patch`](./kit32x/test/blastem-1.0.0-instrumentation.patch).
Le patch ajoute les journaux des VBlanks et des échanges de frame buffer,
des captures PPM et un état final des SH2, des registres COMM et du FBCR.

### Linux

Le script suivant installe les dépendances, télécharge l'archive officielle
du tag `v1.0.0`, applique le patch et compile BlastEm :

```sh
kit32x/test/setup_blastem.sh ~/emu
```

Il utilise les paquets SDL2, GLEW, OpenGL et zlib du système. La compilation
est faite avec `NONUKLEAR=1 NOZSTD=1 NOLZMA=1`.

### macOS Apple Silicon et binaire x86_64

Le paquet Homebrew installé ici était ARM64 : le jeu Mega Drive Sonic
s'affichait, mais *Virtua Racing Deluxe* et *Knuckles' Chaotix* restaient
noirs. Le lanceur Homebrew `bin/blastem` est un script ; vérifier
l'architecture du vrai exécutable plutôt que celle du lanceur :

```sh
file "$(brew --prefix blastem)/libexec/blastem"
```

Pour ces tests 32X, utiliser le BlastEm instrumenté x86_64 construit et
validé séparément. Le Makefile de BlastEm choisit `m68k_core_x86` sur
x86_64, mais `NEW_CORE` sur ARM64 ; cette différence est une piste, pas
une cause démontrée du problème.

La build x86_64 testée a été faite dans `/tmp/blastem-x86-instrumented`.
Elle n'est pas encore automatisée par un script du dépôt. Les éléments
validés lors de cette construction :

- dans l'arbre source v1.0.0 après application du patch, la commande de
  compilation est `make CPU=x86_64 NONUKLEAR=1 NOZSTD=1 NOLZMA=1 blastem` ;
- compiler pour `CPU=x86_64` avec OpenGL ; les dépendances SDL2 et GLEW
  doivent elles aussi être x86_64 ;
- `NOGL=1` a échoué dans `render_sdl.c` car `texture_buf` n'était pas présent
  dans `extra_window` ; conserver OpenGL évitait cet échec ;
- la build a utilisé GLEW 2.3.1 compilé localement en x86_64 et le
  `SDL2.framework` x86_64 fourni avec la distribution BlastEm standard ;
- le lien SDL2 a été ajusté vers
  `@executable_path/Frameworks/SDL2.framework/Versions/A/SDL2`, avec
  `Frameworks` pointant vers le framework x86_64.

Aucun Homebrew Intel global n'a été installé. Le binaire et les fichiers
temporaires sous `/tmp` ne sont pas une dépendance durable du projet. Pour
éviter de perdre la build au prochain redémarrage, une copie a été placée
dans `$HOME/emu/blastem-x86-instrumented`. Son lien `Frameworks` dépend du
`SDL2.framework` x86_64 de l'installation BlastEm standard ; conserver cette
installation ou réparer le lien si elle est déplacée.

La commande Make ci-dessus n'est pas une procédure macOS entièrement
autonome : il faut d'abord rendre disponibles les dépendances x86_64 ; leur
installation ou compilation est actuellement manuelle, pas scriptée dans
le dépôt.

Vérifier l'architecture avant de lancer un test :

```sh
file /chemin/vers/blastem
```

La sortie attendue contient `Mach-O 64-bit executable x86_64`. Le script
`run_rom.sh` utilise par défaut
`$HOME/emu/instrumented/blastem-v1.0.0/blastem`, qui peut être ARM64.
Sélectionner explicitement le binaire x86_64 :

```sh
BLASTEM="$HOME/emu/blastem-x86-instrumented/blastem" make test
```

Les BIOS sont cherchés à la racine du projet par défaut ; utiliser
`BIOS=/chemin/vers/BIOS` s'ils sont ailleurs.

## Interpréter les résultats headless

En mode headless, BlastEm compte chaque trame Mega Drive deux fois ; le
script compense ce comportement pour la durée demandée. La simulation ne
reproduit pas la FIFO du frame buffer : les mesures de vitesse sont donc
indicatives. Les journaux SH2 et les échanges FS montrent que le code
tourne, mais ne prouvent pas que l'image composite 32X est correctement
affichée dans une fenêtre.

Résultats de référence observés avec la build instrumentée x86_64, sur 601
VBlanks :

- *Virtua Racing Deluxe* : 171 échanges FS ; les SH2 atteignent la SDRAM
  utilisateur.
- *Knuckles' Chaotix* : 215 échanges FS ; les SH2 atteignent la SDRAM
  utilisateur.
- `canvas32x.32x` : 594 échanges FS ; Master à `PC=0x06000984`, Slave à
  `PC=0x060009AC`.

Ces tests ont établi un point de comparaison x86_64 pour le développement
32X. Ils n'établissent ni la cause exacte de l'échec ARM64, ni la validité
visuelle de l'image composite.
