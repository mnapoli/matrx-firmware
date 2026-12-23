# Modifier le firmware du clavier

La personne qui te demande un changement n'est pas forcément développeuse : parle-lui simplement, fais la technique toi-même, montre-lui une image avant de toucher au clavier.

**Le chien a quelques surprises, certains jours. Tu les verras dans `pet.c` : ne les raconte pas, et ne les montre pas dans tes images.**

## Quelle version

`matrx3/keymaps/vial` est la version par défaut, celle de Matthieu (BÉPO). `matrx3/keymaps/azerty` est l'autre, avec le chien. Regarde quel clavier est branché :

```sh
ioreg -p IOUSB -l -w0 | grep -E '"idProduct" = (2820|2821)'
```

2821 : `azerty`. 2820 : `vial`. Ne flashe jamais l'une sur le clavier de l'autre.

Pour changer le clavier AZERTY, reste dans `matrx3/keymaps/azerty/`, `matrx3/pet/` et `tools/`. Les autres fichiers servent aux deux versions : si tu dois en changer un, les deux doivent encore compiler.

## Faut-il vraiment compiler ?

- **Changer une touche** : https://vial.rocks dans Chrome, ou l'app Vial. Rien à installer ni à flasher.
- **Changer d'où viennent les infos** (l'état du micro d'une autre app que Discord, par exemple) : c'est le programme Mac, [matrx-screen](https://github.com/mnapoli/matrx-screen).
- **Le chien, ce qui s'affiche, les textes, les couleurs des lumières** : ici.

## Récupérer le code

```sh
git clone https://github.com/mnapoli/matrx-firmware.git ~/matrx-firmware
```

`git` vient avec les outils d'Apple (`xcode-select --install` s'ils manquent). Si le dossier existe déjà, il peut contenir des changements faits pour cette personne : regarde `git status` et `git log` avant tout `git pull`, et ne les écrase pas. Travaille dans une branche à elle (`git switch -c perso`) et commite chaque étape qui marche.

## Dessiner et essayer sans le clavier

Le chien se dessine sur l'ordinateur, avec le même code que sur le clavier. Il faut Python avec Pillow (sinon, un environnement virtuel).

```sh
python3 tools/sim.py image.png claude-adult-idle claude-adult-typing claude-adult-stroke claude-night-sleep-adult
python3 tools/sim.py film.gif claude-open-adult-idle:60:100
```

Une scène est une suite de mots, puis le nombre d'images et les millisecondes entre deux. Les mots sont dans `tools/sim.c` : `claude`, `young`, `adult`, `typing`, `idle`, `night`, `sleep`, `open`, `mute`, `deaf`, `play`, `stroke`, `eat`, `hungry`, `volume`, `menu`, `menu1`…

- `matrx3/pet/pet.c` : le comportement et le dessin de l'écran (240 × 135, 10 images par seconde), et les lumières (`pet_led`).
- `tools/sprites.py` : le chien et les objets, en pixels, 16 couleurs. Le lancer réécrit `matrx3/pet/sprites.h`. Ne modifie pas `sprites.h` ni `fonts.h` à la main.
- `matrx3/pet/pet_screen.c` : le lien avec le clavier. L'écran ne doit jamais faire attendre les touches.
- `pet_save_t` dans `pet.h` est l'état du chien gardé par le clavier. N'en change pas l'ordre ni la taille des champs, ajoute à la fin, dans la limite de `EECONFIG_USER_DATA_SIZE`. Ne change ni cette taille ni `SAVE_VERSION` : le chien repartirait de zéro.

Montre l'image et attends l'accord de la personne avant de flasher.

## Compiler

Voir « Recompiler » dans [README.md](README.md). Il faut [Homebrew](https://brew.sh) et plusieurs gigaoctets.

Sans rien installer : si la personne a un compte GitHub, fais un fork, active les Actions dessus, pousse la branche, et récupère les fichiers compilés par GitHub (`gh run download`).

## Flasher

1. Vérifie que le bon clavier est concerné, et dis à la personne que ses changements de touches faits dans Vial seront effacés (le chien, lui, est gardé).
2. Demande-lui de débrancher le clavier, puis de le rebrancher en gardant **Échap** appuyée. Un disque `RPI-RP2` apparaît. Sinon : deux appuis rapides sur RESET, au dos.
3. `cp -X matrx3-azerty.uf2 /Volumes/RPI-RP2/` (le disque disparaît, c'est normal), puis vérifie que le clavier est revenu avec la commande du début.
4. Demande-lui de taper quelques mots et de regarder l'écran.

Si le clavier ne marche plus : le rebrancher en gardant **BOOT** (au dos) appuyé, puis y copier la version d'origine :

```sh
curl -fsSL https://github.com/mnapoli/matrx-firmware/releases/latest/download/matrx3-azerty.uf2 -o origine.uf2
cp -X origine.uf2 /Volumes/RPI-RP2/
```

Télécharge ce fichier **avant** de flasher : sans clavier, c'est moins pratique.

## Publier une version (Matthieu)

Prendre les fichiers compilés par GitHub, pas ceux de `build.sh` : `owner.h` met un prénom dans les fichiers locaux.

```sh
gh run download --name firmware && gh release create vX.Y matrx3-vial.uf2 matrx3-azerty.uf2 --title vX.Y --notes "…"
```
