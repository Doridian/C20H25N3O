# Notices

This project's own code is licensed under the GNU Affero General Public
License, version 3 or later: see [LICENSE](LICENSE).

Nothing of the game's data, and nothing of Sony's, is in the repository:
the discs are the user's own, and Psy-Q's library signatures are fetched by
`make setup` into a directory git ignores (docs/LIBRARIES.md).

| Component | Where it is | Terms |
| --- | --- | --- |
| FutureTankSR (a decompilation and port of Steel Reign) and MechaJudgeLA (Future Cop: L.A.P.D.): the disc, split, link and library tools, the picture, sound and movie codecs (`images.py`, `vag.py`, `movie.py`) | adapted in `tools/`, `Makefile` | AGPL-3.0, same author |
| PCSX-ReARMed: `tools/pcsx_*.patch` change its source, which `tools/get_psx_core.sh` fetches and builds into `build/tools/` for the shift check | the patches in `tools/`; the core isn't in the repository | GPL-2.0 or later |
| asm-differ, m2c, decomp-permuter, maspsx | submodules in `tools/` | their own licences |
