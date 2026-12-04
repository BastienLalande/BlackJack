# Blackjack en C

Jeu de Blackjack en C avec une interface graphique créée avec
[Raylib](https://www.raylib.com/). Le projet sépare les cartes, les règles du
jeu, l'interface et la sauvegarde en modules distincts.

## Sommaire

- [Fonctionnalités](#fonctionnalités)
- [Fonctionnement du programme](#fonctionnement-du-programme)
- [Règles implémentées](#règles-implémentées)
- [Organisation du projet](#organisation-du-projet)
- [Dépendances](#dépendances)
- [Compilation et lancement](#compilation-et-lancement)
- [Commandes en jeu](#commandes-en-jeu)
- [Déroulement d'une manche](#déroulement-dune-manche)
- [Sauvegarde](#sauvegarde)
- [Détails des modules](#détails-des-modules)

## Fonctionnalités

- Interface de casino inspirée d'une table de Blackjack, avec tapis vert en
  perspective, enseigne lumineuse et jetons décoratifs. Le rendu logique de
  1280 × 720 pixels s'adapte au redimensionnement de la fenêtre sans déformer
  les cartes ni les commandes.
- Paquet standard de 52 cartes, mélangé au début du jeu et renouvelé lorsqu'il
  ne reste pas suffisamment de cartes pour une manche.
- Mise réglable par pas de 1 ou 10 jetons, avec une commande « All In »,
  plafonnée au solde disponible.
- Affichage des cartes, des totaux, du solde et du bilan des manches.
- Dos des cartes dessiné par l'interface avec un motif géométrique.
- Carte cachée du croupier pendant le tour du joueur.
- Mode plein écran activable avec F11.
- Enregistrement du solde et des victoires/défaites dans `blackjack.sav`.
- Attribution de 100 jetons lorsque le joueur n'a plus de solde et démarre une
  nouvelle manche.

## Fonctionnement du programme

Le programme sépare l'état et les règles de la partie, l'affichage graphique et
la persistance. `Game`, défini dans `include/game.h`, est la source de vérité
pendant une session : l'interface lit cet état et transmet les actions du joueur
aux fonctions du moteur, sans calculer elle-même le résultat des manches.

### Démarrage

1. `main` appelle `save_load` pour lire `blackjack.sav`. Si le fichier n'existe
   pas encore, la partie commence avec 1 000 jetons et zéro victoire ou défaite.
   Une sauvegarde présente mais invalide empêche le démarrage et déclenche un
   message d'erreur.
2. Le générateur pseudo-aléatoire est initialisé avec l'heure système.
3. `game_init` remplit et mélange un nouveau paquet, initialise le solde, la
   mise initiale (10 jetons au maximum) et la phase de mise.
4. `ui_init` ouvre la fenêtre Raylib, charge la police de l'interface et prépare
   la texture de rendu logique. Si l'initialisation graphique échoue, le
   programme s'arrête avec une erreur.

### Boucle principale et responsabilités

À chaque image, `main` traite d'abord les entrées, sauvegarde les changements
acceptés, puis demande à l'interface de dessiner l'état courant :

```text
main
 ├─ ui_handle_input(Game *)
 │   └─ appelle le moteur ou prépare la manche suivante
 ├─ save_write(SaveData *)       si ui_handle_input renvoie true
 └─ ui_draw(const Game *)        dessine une image
```

Les clics et les touches sont convertis en actions par `ui_handle_input`.
L'interface ne modifie pas les règles : elle appelle le moteur et lui laisse
valider si l'action est permise dans la phase actuelle. Une action acceptée
renvoie `true`; `main` copie alors le solde et les compteurs vers `SaveData` et
les écrit dans le fichier. Les cartes et la phase ne sont pas sauvegardées :
une fermeture du jeu ne reprend donc pas une manche en cours.

### Déroulement d'une partie

1. **Mise** : le joueur ajuste sa mise. Le moteur la maintient entre 1 et le
   solde disponible. « All In » correspond au solde total.
2. **Distribution** : `game_start_round` vérifie la mise et mélange un nouveau
   paquet s'il reste moins de 24 cartes. Il débite la mise, puis distribue les
   cartes alternativement au joueur et au croupier. Les Blackjacks naturels
   sont réglés immédiatement.
3. **Tour du joueur** : `game_hit` ajoute une carte. Un dépassement de 21 fait
   perdre la manche ; atteindre exactement 21 déclenche le tour du croupier.
   `game_stand` passe directement au tour du croupier.
4. **Tour du croupier et résultat** : le croupier tire jusqu'à 17, sauf si sa
   main est complète ou si le paquet est épuisé. Le moteur compare les totaux,
   détermine l'issue et met à jour le solde et les statistiques.
5. **Manche suivante** : après le résultat, l'action suivante remet les mains
   à zéro et revient à la phase de mise. Si le solde est nul, le bouton prévu à
   cet effet attribue 100 jetons avant de reprendre.

La mise est retirée au début de la manche. Une victoire normale restitue deux
fois la mise, un Blackjack naturel restitue la mise et verse le gain de 3:2,
une égalité restitue la mise et une défaite ne verse rien. Les calculs de gain
sont faits par le moteur, pas par l'interface.

## Règles implémentées

- Les cartes numérotées valent leur valeur. Valet, dame et roi valent 10.
- Un as vaut 11, sauf si cela fait dépasser 21 : sa valeur est alors ramenée à 1.
  S'il y a plusieurs as, cette correction est appliquée autant de fois que
  nécessaire.
- Le joueur et le croupier reçoivent chacun deux cartes. La deuxième carte du
  croupier reste cachée pendant le tour du joueur.
- Le joueur peut tirer des cartes ou rester. Un total supérieur à 21 fait
  perdre la manche immédiatement.
- Le croupier tire tant que son total est inférieur à 17 et reste à partir de
  17.
- Lorsque les deux premières cartes du joueur totalisent 21, il s'agit d'un
  Blackjack naturel. Il paie 3:2 (la mise est rendue en plus d'un gain égal à
  une fois et demie la mise). Si le joueur et le croupier ont tous deux un
  Blackjack naturel, la manche est une égalité et la mise est rendue.
- À la comparaison finale, le total le plus élevé inférieur ou égal à 21 gagne.
  Une égalité rend la mise au joueur.

Le projet implémente un jeu simplifié : il ne propose pas de séparation de
paires, de doublement de mise, d'assurance ou de choix de règles du casino.

## Organisation du projet

```text
blackjack/
├── Makefile
├── README.md
├── assets/
│   └── yoshi-egg.png
├── include/
│   ├── card.h
│   ├── game.h
│   ├── save.h
│   └── ui.h
└── src/
    ├── card.c
    ├── game.c
    ├── main.c
    ├── save.c
    └── ui.c
```

Les fichiers `.h` déclarent les types et fonctions accessibles aux autres
modules : ils décrivent les contrats entre composants. Les fichiers `.c`
contiennent l'implémentation. Pour suivre le parcours du programme, commencer
par `src/main.c`, puis lire `src/game.c` pour les règles et `src/ui.c` pour la
traduction des clics et le rendu.

## Dépendances

- Un compilateur C compatible C11, par exemple GCC.
- Raylib et ses bibliothèques de développement.
- GNU Make.
- `pkg-config` est utilisé par le Makefile lorsqu'il est disponible pour
  récupérer les options de compilation et d'édition de liens de Raylib.

### Windows avec MSYS2 UCRT64

Ouvrez le terminal **MSYS2 UCRT64**, puis installez les paquets nécessaires :

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-raylib
```

Depuis le terminal UCRT64, placez-vous dans le dossier du projet puis compilez.
Par exemple, adaptez le chemin suivant à l'emplacement où se trouve votre
dossier :

```sh
cd "/c/chemin/vers/BlackJack"
make
```

Lancez le jeu depuis ce même terminal :

```sh
./blackjack.exe
```

Utilisez le terminal **UCRT64** et non le terminal MSYS standard : il configure
le compilateur et les bibliothèques de la bonne architecture.

### Linux

Installez GCC, GNU Make, Raylib et, si nécessaire, `pkg-config` avec le
gestionnaire de paquets de votre distribution. Par exemple, sur Debian ou
Ubuntu :

```sh
sudo apt install build-essential libraylib-dev pkg-config
```

Compilez et lancez depuis le dossier du projet :

```sh
make
./blackjack
```

## Compilation et lancement

La cible par défaut compile l'exécutable `blackjack` (ou `blackjack.exe` sous
Windows) :

```sh
make
```

Pour supprimer l'exécutable et les fichiers objets avant une nouvelle
compilation :

```sh
make clean
```

Puis lancez le fichier exécutable depuis un terminal ouvert dans le dossier du
projet. La sauvegarde est créée dans le répertoire courant au lancement.

Le Makefile accepte les variables habituelles de Make, notamment `CC`, `CFLAGS`,
`CPPFLAGS`, `LDFLAGS` et `LDLIBS`. Il demande à `pkg-config` les options Raylib
si `pkg-config` trouve le paquet `raylib`. Sinon, il utilise les bibliothèques
de liaison usuelles de la plateforme ; Raylib doit malgré tout être installée
et accessible au compilateur.

## Commandes en jeu

Les actions de jeu se font avec la souris :

1. Pendant la phase de mise, cliquez sur **-10** ou **+10** pour ajuster la mise
   de 10 jetons, sur **-1** ou **+1** pour l'ajuster d'un jeton, ou sur **All
   In** pour miser tout le solde disponible. La mise minimum est 1 jeton et la
   mise maximum est votre solde.
2. Cliquez sur **Distribuer** pour commencer la manche.
3. Pendant votre tour, cliquez sur **Tirer** pour recevoir une carte ou sur
   **Rester** pour laisser jouer le croupier.
4. Après le résultat, cliquez sur **Manche suivante** pour revenir à l'écran
   des mises.
5. Si le solde est nul, le bouton de manche suivante rétablit le solde à
   100 jetons avant de revenir aux mises.

Appuyez sur **F11** pour basculer en plein écran. Appuyez sur **Échap** ou
fermez la fenêtre pour quitter. La fenêtre peut être redimensionnée ; l'aire de
jeu conserve son format logique et est centrée dans la fenêtre.

## Déroulement d'une manche

Le jeu suit trois phases :

1. **Mise (`GAME_BETTING`)** : le joueur ajuste sa mise. Une manche ne commence
   que si la mise est supérieure ou égale à 1 et ne dépasse pas le solde.
2. **Tour du joueur (`GAME_PLAYER_TURN`)** : une carte est distribuée au joueur
   et au croupier, puis une deuxième à chacun. Le joueur tire ou reste. Un
   total de 21 obtenu après un tirage termine également son tour.
3. **Manche terminée (`GAME_ROUND_OVER`)** : le résultat et les cartes du
   croupier sont affichés. La prochaine action ramène à la phase de mise.

La mise est retirée du solde au début de la manche. En cas de victoire
ordinaire, le joueur reçoit deux fois sa mise (mise initiale incluse). Pour un
Blackjack naturel, il reçoit la mise plus son gain de 3:2. En cas d'égalité, il
récupère sa mise ; en cas de défaite, la mise est perdue. Les compteurs de
victoires et de défaites ne comptent pas les égalités.

## Sauvegarde

La progression est stockée dans `blackjack.sav`, dans le répertoire depuis
lequel le programme est lancé. Le fichier contient une signature, une version
de format, puis le solde et le nombre de victoires et de défaites. Exemple :

```text
BLACKJACK_SAVE 1
1000 0 0
```

Si le fichier n'existe pas, une nouvelle partie commence avec 1 000 jetons et
aucune victoire ni défaite. Un fichier mal formé, d'une version inconnue ou
contenant des valeurs négatives entraîne un message d'erreur au démarrage ; il
faut alors corriger ou supprimer ce fichier pour démarrer une nouvelle partie.

La sauvegarde est réécrite après chaque action qui modifie l'état du jeu
(modification de mise, distribution, tirage, résultat ou passage à la manche
suivante). Une erreur de lecture ou d'écriture est signalée dans le terminal.

## Détails des modules

### `include/card.h` et `src/card.c` — cartes et paquet

- `Suit` représente les quatre couleurs : `COEUR`, `CARREAU`, `PIQUE` et
  `TREFLE`.
- `Card` contient une couleur et une valeur de 1 à 13 : 1 représente l'as, 11
  le valet, 12 la dame et 13 le roi.
- `Deck` contient 52 cartes et l'indice de la prochaine carte à distribuer.
- `deck_init` construit le paquet complet dans l'ordre des couleurs et des
  valeurs.
- `deck_shuffle` mélange le paquet et remet l'indice de distribution à zéro.
  Le mélange utilise Fisher-Yates et le générateur pseudo-aléatoire est
  initialisé une fois par `main` avec l'heure système.
- `deck_draw` copie la carte suivante vers le paramètre de sortie et renvoie
  `false` si le paquet est épuisé. Il avance l'indice uniquement lorsqu'une
  carte est disponible.

### `include/game.h` et `src/game.c` — règles et état du jeu

- `Game` regroupe le paquet, les mains du joueur et du croupier, leurs nombres
  de cartes, le solde, la mise, les compteurs et l'état de la manche.
- Chaque main peut contenir jusqu'à `HAND_CAPACITY` cartes (12).
- `GamePhase` décrit les phases de mise, de tour du joueur et de fin de manche.
- `RoundResult` décrit les résultats possibles : victoire, défaite, égalité ou
  Blackjack.
- `game_init` initialise une nouvelle partie à partir du solde et des
  statistiques chargés, et prépare un paquet mélangé.
- `game_change_bet` modifie la mise uniquement pendant la phase de mise. Elle
  ne descend pas sous 1 et ne dépasse pas le solde.
- `game_start_round` vérifie la mise, renouvelle le paquet s'il reste moins de
  24 cartes, retire la mise, distribue les cartes de départ dans l'ordre joueur,
  croupier, joueur, croupier et traite les Blackjacks naturels.
- `game_hit` tire une carte pour le joueur et termine la manche en cas de
  dépassement de 21. Si le joueur atteint 21, le tour du croupier est résolu.
- `game_stand` termine le tour du joueur et résout le tour du croupier.
- `game_hand_value` calcule le total d'une main en ajustant la valeur des as
  pour éviter de dépasser 21 autant que possible.
- Les fonctions privées `draw_card`, `resolve_dealer_turn` et `finish_round`
  centralisent respectivement la protection contre le dépassement de capacité,
  le jeu automatique du croupier et le paiement de la manche.

Les fonctions d'action renvoient un booléen : `true` indique que l'action a été
acceptée et que l'état a pu changer ; `false` indique qu'elle n'est pas valide
dans la phase actuelle ou qu'une carte ne peut pas être distribuée.

### `include/ui.h` et `src/ui.c` — interface Raylib

- `ui_init` configure et ouvre la fenêtre Raylib ; elle renvoie `false` si
  l'initialisation échoue. Elle charge la police Lato depuis `assets/` et
  prépare une texture de rendu de 1280 × 720 pixels.
- `ui_should_close` indique si la fenêtre doit se fermer.
- `ui_handle_input` convertit les clics en coordonnées logiques, lit la touche
  Échap et appelle les fonctions du jeu appropriées. F11 bascule le plein écran.
- `ui_draw` affiche la table en perspective, l'enseigne, les cartes, les
  totaux, le solde, les boutons et le résultat de la manche. La deuxième carte
  du croupier est masquée pendant le tour du joueur. Le rendu est effectué
  dans une texture logique, puis centré et mis à l'échelle uniformément à la
  taille de la fenêtre.
- Chaque carte visible montre son rang (chiffre ou figure), une petite enseigne
  dans le coin et un grand symbole au centre, sans répétition des symboles
  correspondant à sa valeur.
- Les cartes, leur dos, les jetons décoratifs et l'enseigne sont dessinés avec
  les primitives Raylib. `assets/yoshi-egg.png` est présent dans le projet,
  mais n'est pas chargé par l'interface actuelle.
- `ui_close` décharge la texture de rendu et ferme la fenêtre Raylib.

Ce module est le seul à dépendre directement de Raylib pour le rendu et les
événements d'interface.

### `include/save.h` et `src/save.c` — sauvegarde

- `SaveData` regroupe les trois données persistantes : solde, victoires et
  défaites.
- `save_load` lit et valide la signature, la version, les trois entiers et
  l'absence de données supplémentaires. Si le fichier est absent, elle fournit
  les valeurs initiales d'une nouvelle partie ; les autres erreurs de lecture
  ne sont pas traitées comme une nouvelle sauvegarde.
- `save_write` refuse les pointeurs nuls ou les valeurs négatives, puis écrit
  l'en-tête versionné et les trois statistiques dans `blackjack.sav`.
- Les deux fonctions renvoient `false` lorsqu'une erreur empêche l'opération.

### `src/main.c` — point d'entrée

`main` charge la sauvegarde, initialise le générateur pseudo-aléatoire, crée
l'état du jeu, puis ouvre l'interface. Sa boucle principale appelle, dans cet
ordre, `ui_handle_input`, `save_write` si les données persistantes ont changé,
puis `ui_draw`. Elle reste active tant que Raylib ne signale pas la fermeture
de la fenêtre. Enfin, `ui_close` libère les ressources graphiques.

### `Makefile` — compilation

Le Makefile compile séparément les cinq fichiers source, puis les lie avec
Raylib pour produire l'exécutable. Les fichiers objets (`src/*.o`) sont
réutilisés tant que leurs sources n'ont pas changé. `make clean` les supprime
avec l'exécutable.

