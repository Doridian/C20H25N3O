C20H25N3O
=========

C20H25N3O is a port of N2O: Nitrous Oxide (Gremlin Interactive and Fox
Interactive, PlayStation, 1998), built from the game's decompilation:
https://github.com/Doridian/C20H25N3O

Nothing of the disc is in this package. You need your own copy, as an image:
Redump's .zip as it is, or its .cue and all its .bin files together. Both
releases play:

  American  SLUS-00637
  European  SLES-00809 (six languages)

Starting it
-----------

Start c20h25n3o (c20h25n3o.exe on Windows, the app on macOS, the AppImage on
Linux). The first time, it asks for the disc (or opens a window to drop it
on, where there is no file dialog), checks it, and remembers it for the next.
An image it can't play is refused, with the reason, and it asks again.
Keep the files of the package together: c20h25n3o is the American release's
program, c20h25n3o-eu the European one's, and it starts the one your disc
needs.

From a terminal, or to play another disc:

  c20h25n3o "N2O - Nitrous Oxide (USA).zip"
  c20h25n3o --help

A zip is unpacked once, some 600 MB.

Files
-----

The memory card (card1.mcd, which emulators read too), the options
(settings.txt; it says what can be in it) and a zip's disc unpacked are in

  Windows  %APPDATA%\C20H25N3O, %LOCALAPPDATA%\C20H25N3O (the disc)
  macOS    ~/Library/Application Support/C20H25N3O, ~/Library/Caches/C20H25N3O
  Linux    ~/.local/share, ~/.config and ~/.cache, each in c20h25n3o

macOS: the app is signed ad hoc, not notarized. If it is refused the first
time, allow it in System Settings, Privacy & Security.

Licences
--------

C20H25N3O is free software under the GNU Affero General Public License,
version 3 or later (LICENSE). NOTICES.md says what it is adapted from, and
the libraries it links (SDL2, libepoxy); their licences are beside it.
N2O: Nitrous Oxide is its owners'. This project isn't connected with them.
