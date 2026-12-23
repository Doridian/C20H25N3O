C20H25N3O
============

C20H25N3O is a port of Future Cop: L.A.P.D. (Electronic Arts,
PlayStation, 1998), built from the game's decompilation:
https://github.com/Doridian/C20H25N3O

Nothing of the disc is in this package. You need your own copy, as an image:
Redump's .zip as it is, or its .cue and .bin together. All three releases
play:

  American  SLUS-00739
  European  SLES-01449 (English and French)
  German    SLES-01482

Starting it
-----------

Start c20h25n3o (c20h25n3o.exe on Windows, the app on macOS, the
AppImage on Linux). The first time, it asks for the disc (or opens a window
to drop it on, where there is no file dialog), and remembers it for the next.
Keep the files of the package together: c20h25n3o is the American
release's program, c20h25n3o-eu and c20h25n3o-de are the other two's,
and it starts the one your disc needs.

From a terminal, or to play another disc:

  c20h25n3o "Future Cop - L.A.P.D. (USA).zip"
  c20h25n3o --enhanced      (every enhancement; none is on by default)
  c20h25n3o --help

Keys: the arrows, X or Space (cross), C (circle), Z (square), S (triangle),
Q W A D (L1 R1 L2 R2), Return (start), right Shift or Backspace (select),
F11 (full screen). Game controllers work too.

Online matches
--------------

Two players, each with a disc of the same release and the same version of
C20H25N3O. Both name the same signaling server (there is none built in);
the host is told a code, and the other player joins with it:

  c20h25n3o --netplay host --net-server wss://HOST
  c20h25n3o --netplay join --net-server wss://HOST --net-code CODE

The host chooses in the menus. Either player's pause stops both.

Files
-----

The memory card (card1.mcd, which emulators read too), the options
(settings.txt) and a zip's disc unpacked are in

  Windows  %APPDATA%\C20H25N3O, %LOCALAPPDATA%\C20H25N3O (the disc)
  macOS    ~/Library/Application Support/C20H25N3O, ~/Library/Caches/C20H25N3O
  Linux    ~/.local/share, ~/.config and ~/.cache, each in c20h25n3o

macOS: the app is signed ad hoc, not notarized. If it is refused the first
time, allow it in System Settings, Privacy & Security.

Licences
--------

C20H25N3O is free software under the GNU Affero General Public License,
version 3 or later (LICENSE). NOTICES.md says what it is adapted from, and
the libraries it links (SDL2, libepoxy, libdatachannel, OpenSSL); their
licences are beside it.
Future Cop: L.A.P.D. is Electronic Arts'. This project isn't connected with
them.
