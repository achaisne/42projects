# ft_kfs

Système d'exploitation minimal développé dans le cadre du projet 42. Ce projet inclut un bootloader, un noyau simple, une gestion basique du clavier, de l'affichage et une interface shell rudimentaire.

## Prérequis

- **make** (outil de compilation)
- **gcc** (compilateur C, version recommandée : GCC 9+)
- **nasm** (assembleur, version recommandée : 2.14+)
- **grub** (pour générer l'image bootable, version recommandée : 2.04+)
- **qemu** (pour tester l'ISO sans matériel réel, version recommandée : 4.2+)
- **i686-elf-binutils** et **i686-elf-gcc** (toolchain cross-compilation pour générer le noyau)

### Installation des dépendances sur macOS

```sh
brew tap nativeos/i686-elf-toolchain
brew install gcc nasm qemu grub i686-elf-binutils i686-elf-gcc
```

## Compilation

Pour compiler le projet et générer l'image ISO bootable :

```sh
make
```

Le fichier `kfs.iso` sera généré à la racine du projet.

## Lancement

### Builder et installer GRUB dans ~/.local sur macOS arm64

Pour générer et installer GRUB localement (sans sudo) sur macOS arm64, utilisez le script fourni :

```sh
cd tools/macos_arm64
./build_grub.sh
```

Ce script :

- Vérifie que les outils nécessaires (`i686-elf-gcc`, `i686-elf-binutils`, `nasm`, etc.) sont installés
- Clone le dépôt GRUB (via SSH ou HTTPS)
- Configure la compilation pour une cible x86 (i386) avec le toolchain cross-compilation
- Installe GRUB dans le dossier `$HOME/.local` (les binaires seront dans `$HOME/.local/bin`)

Après installation, le binaire `i386-pc-grub-mkrescue` sera disponible dans `$HOME/.local/bin` et utilisable pour générer une image ISO bootable sans droits root.

Exemple d'utilisation après build :

```sh
$HOME/.local/bin/i386-pc-grub-mkrescue -o kfs.iso iso/
```

### Sur macOS arm64 (Apple Silicon)

Sur Apple Silicon, QEMU peut émuler x86_64 mais les performances sont limitées. Installez QEMU via Homebrew :

```sh
brew install qemu
```

Pour lancer l'ISO :

```sh
qemu-system-x86_64 -cdrom kfs.iso
```

### Sur Linux x86_64

Si vous n'avez pas les droits sudo, vous pouvez :

- Télécharger QEMU en AppImage : [QEMU AppImage releases](https://github.com/probonopd/qemu-appimage/releases)
- Installer QEMU et GRUB via [Homebrew](https://brew.sh/) (installation dans votre dossier utilisateur, sans sudo) :

```sh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
brew tap nativeos/i686-elf-toolchain
brew install qemu grub i686-elf-binutils i686-elf-gcc
```

- Extraire et utiliser GRUB localement (ou demander à un administrateur de l'installer)

#### Installation locale dans `$HOME/.local/bin`

Vous pouvez aussi installer des outils dans le dossier `$HOME/.local/bin` sans sudo. Par exemple, placez les binaires AppImage ou compilés dans ce dossier :

```sh
mkdir -p $HOME/.local/bin
mv qemu-system-x86_64.AppImage $HOME/.local/bin/
# Pour le toolchain, téléchargez ou compilez i686-elf-binutils et i686-elf-gcc, puis placez-les dans $HOME/.local/bin
```

Ensuite, ajoutez ce dossier à votre `PATH` (à mettre dans votre `.bashrc` ou `.zshrc`) :

```sh
export PATH="$HOME/.local/bin:$PATH"
```

Rechargez le shell ou sourcez le fichier pour que le changement soit pris en compte :

```sh
source ~/.bashrc   # ou source ~/.zshrc
```

#### Vérification de l'installation du toolchain

Vérifiez que les outils sont bien installés et accessibles dans le PATH :

```sh
which i686-elf-gcc
which i686-elf-ld
```

Si la commande ne retourne rien, il faut installer ou ajouter le binaire dans le PATH.

Exemple pour lancer l'ISO (émulation pure, sans KVM) :

```sh
qemu-system-x86_64 -cdrom kfs.iso
```

Note : Sans KVM, les performances seront limitées car QEMU fonctionne en mode émulation logicielle.

### Sur une machine réelle

Gravez l'image `kfs.iso` sur un CD/clé USB bootable et démarrez votre machine dessus.

## Structure du projet

- `src/` : sources C et assembleur du noyau et des modules
- `include/` : headers du projet
- `boot/` : bootloader et configuration GRUB
- `iso/` : structure de l'image ISO générée
- `obj/` : fichiers objets générés lors de la compilation

## Liens utiles

- [Documentation GRUB](https://www.gnu.org/software/grub/manual/grub/grub.html)
- [QEMU](https://www.qemu.org/)
