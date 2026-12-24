# Wizards & Warriors (PC, 2000): the source, rebuilt

C, C++ and assembler source for Heuristic Park's role-playing game *Wizards & Warriors*. Built with
the compiler, assembler, linker and DirectX SDK the developers used in 2000, it produces a
`deep6.exe` that is **byte-identical** to the one in their patch 1.00 of 8 December 2000: all
2,304,147 bytes, SHA-256 `0bd076969fd9ab78c74cb6a31972c892e67a2b0dcd7fd97721660fa2d58f27c3`.

This is not a port, a remaster or a mod. Nothing is fixed or modernised, and the game's own bugs
are kept, because they are part of the bytes. The repository holds no game data and no compiler: to
build it you need the period tools, and to play what you build you need your own copy of the game.

| | |
|---|---|
| Source files | 189 C, 2 C++ and 19 assembler files, one per object of the original link |
| Functions | 4,435, each with the same code as in the original |
| Names | files, functions and global variables have the developers' own names |
| Lines | about 167,000 in C and C++, 14,000 in headers, 5,000 in assembler |
| Result | `deep6.exe` 1.00, identical to the original, debug information included |

## Where things are

`d6/work` holds the whole game in one flat folder, as the developers had it (`D:\d6\work`):

| Subject | Main files in `d6/work` |
|---|---|
| Start-up and main loop | `winmain.c`, `deep6.c` (loading, menus, game states), `d6spoke.c` (the game loop of a region), `menu.c`, `config.c`, `sr_game.c` (saved games) |
| Characters | `pccreate.c`, `d6pc.c`, `pcstats.c`, `pcskill.c`, `pcspell.c`, `pcinvent.c`, `treasure.c`, `enchants.c` |
| Monsters and combat | `monster.c`, `combat.c`, `missile.c`, `spelleff.c` (spells), `pathai.c`, `genenc.c` (random encounters), `traps.c` |
| Towns | `townhub.c`, `townsmit.c`, `townmage.c`, `towntmpl.c`, `towndojo.c`, `townpawn.c`, `towntvrn.c`, `townhall.c`, `townyard.c`, `guild.c` |
| Talk, quests, events | `npc.c`, `dialog.c`, `events.c`, `textmsg.c`, `journal.c`, `jentry.c` |
| World | `bspfile.c`, `bsp.c`, `bspmodel.c` (levels), `terrain.c`, `tnew.c`, `tpoly2.c` (outdoors), `scenload.c`, `segwrite.c` (state of a region), `atmos.c`, `rain.c`, `stars.c` |
| Movement and collision | `collide.c`, `collisio.c`, `bsp_phys.c`, `obj_phys.c`, `wcoll.c`, `rotobj.c`, `pushy.c` |
| Drawing | `cardctrl.c`, `cardutil.c` (Direct3D), `runtime.c`, `d_span.c`, `swcache.c` (software renderer), `model.c`, `particle.c`, `jhp_part.c`, `canvas.c`, `font.c`, and most of the `.asm` files |
| Maps | `automap.c`, `levelmap.c`, `jhpmap.c` |
| Network | `network.c`, `mpconn.c`, `dpcon.c` |
| Sound, music, films | `audioc.c`, `soundefx.c`, `sfxcache.c`, `MP3Play.c`, `BinkVid.c` |
| Keyboard and mouse | `d6iosys.c`, `cmd.c`, `conlex.c`, `mouse.c`, `mousetim.c` |

Beside it:

| | |
|---|---|
| `rad/` | Headers and import libraries that stand for the Bink and Miles SDKs, written for this project |
| `build.bat` | The build |
| `clock.c` | Shows the linker the date and time of the original link, which it writes into the file |
| `toolchain.sha256` | Every file of the period tools that the build reads, with its hash |
| `watcom/`, `tasm/`, `dxsdk/` | Not in the repository: your own copies of the tools, see [Building](#building) |

## Things the code shows

- **Quake inside** ([`bspfile.c`](d6/work/bspfile.c), [`runtime.c`](d6/work/runtime.c),
  [`dynlight.c`](d6/work/dynlight.c)). The levels are Quake BSP files with changes, and the code that
  loads them, sorts their edges and lights them follows id Software's own, partly word for word.
- **Special attacks in network games** ([`network.c`](d6/work/network.c)). `NetMsg_SPECOP` marks its
  message as `D6sys_hide` instead of `D6sys_specop`. Host and single player never notice, because
  there the order is carried out directly. When a client uses dragon fire, evil eye or vampire
  breath, the host receives an order to hide.
- **Packets that come too early** ([`network.c`](d6/work/network.c)). `Network_Receive` keeps a
  packet that is ahead of its turn, but it has already taken the four bytes of the header off the
  length. The copy includes the header, so the last four bytes of the message are lost.
- **The mouse pointer in Direct3D** ([`mousetim.c`](d6/work/mousetim.c)). `D3D_MouseDraw` moves the
  picture up by the pointer's horizontal hot spot. All other drawing functions use the vertical one.
- **Sun and moon in 15-bit colour** ([`menu.c`](d6/work/menu.c)).
  `D6_Bitmap_ScaleStencilSunMoon555` takes the colours apart as 5-6-5, like its sister for 16 bit.
- **The command line** ([`winmain.c`](d6/work/winmain.c)). The game understands `-GDI`, `-DD`, `-D3D`
  and `-SOFT` (how it draws), `-555`, `-LIGHT=` with a number, `-QS` (no sound), `-QM` (no music),
  `-Q` (neither), `-XAMB` (no ambient sounds) and `-XTALK` (no speech).

## Reading the code

- The executable still contains its debug information, so files, functions and global variables have
  their original names. Everything else is reconstructed: types, structure members, constants,
  macros, parameters, local variables and all header files. 7,100 of these names were traced: 695
  stand in an original text, such as a message, a data file or a published source. The others say
  what the thing seems to do.
- The order of declarations matters. The compiler places uninitialised variables by a rule that
  counts every name declared before them, so one more prototype in a header can change the SHA-256
  without changing a single instruction. That is why some files declare a variable themselves, or
  include a header they do not need.
- The executable names file and line of every `assert`. The assertions stand in exactly these lines,
  which is the reason for the blank lines in a few files.
- Inline assembler occurs in three tiny helpers only ([`fixed.h`](d6/work/fixed.h),
  [`breakpoint.h`](d6/work/breakpoint.h)). The 19 `.asm` files were assembler in the original too.

## How this was made

Each function was written to compile to the same bytes as the original and checked instruction by
instruction, each object was compared with its part of the executable, and the linked file is
checked byte for byte. No machine code is copied from the original and nothing is patched after the
link. That part is proven.

The wording is not. Different C can give the same bytes, and comments leave no trace at all. The
wording, the types and most names below the level of functions were inferred, mostly with the help
of AI tools, from what the code does, the game's own texts, id Software's published sources and
later games on the same engine. Some of it is surely wrong. Corrections with evidence are welcome.

## Building

You need a 32-bit Windows, because the assembler is a DOS program, and the period tools, which this
repository cannot ship. Put your own copies into three folders next to `build.bat`:

| Folder | Contents |
|---|---|
| `watcom/` | The folders `BINNT`, `BINW`, `H` and `LIB386` of Watcom C/C++ **10.6a**. The linker of 10.6 without the "a" is another one |
| `tasm/` | `TASM.EXE`, the DOS version from Borland's Turbo Assembler 5.0 (136,018 bytes, calls itself 4.1) |
| `dxsdk/` | The folders `INCLUDE` and `LIB` of Microsoft's DirectX **6.0** SDK (July 1998). The libraries of the 6.1 SDK give a different file |

[`toolchain.sha256`](toolchain.sha256) lists every file the build reads, with its hash. Then run

```bat
build.bat
```

It compiles the 191 C and C++ files, assembles the other 19 and links `d6\work\deep6.exe`. The place
and the name of the main folder do not matter. Compare the result with your own `deep6.exe`
(`fc /b`), or its SHA-256 with the one at the top of this page.

`TASM.EXE` does not start on a 64-bit Windows. There, assemble the 19 `.asm` files in DOSBox first,
with the command of the makefile and the names in lower case (in `d6\work`:
`..\..\tasm\tasm /mx blast`), and run `build.bat` afterwards.

So far the build has been tested with Wine on Linux, reporting Windows XP to the tools, with the
assembler in a DOS emulator.

## Credits

- [id Software](https://github.com/id-Software/Quake), for publishing the source of *Quake* and its
  [tools](https://github.com/id-Software/Quake-Tools).
- Michael Abrash, whose *Graphics Programming Black Book* and articles in *Dr. Dobb's Journal*
  contain the programs that `runtime.c` and `poly.c` started from.
- Microsoft's D3DApp sample, which `cardutil.c` follows.

## Legal

*Wizards & Warriors* and all its code, names and assets belong to their owners. This project is not
affiliated with or endorsed by them. It contains no game data and no files of Watcom, Borland,
Microsoft or RAD Game Tools; you need your own copies.

Parts of `adivtab.h`, `bspfile.c`, `bspmodel.c`, `collisio.c`, `dynlight.c`, `mathlib.c`, `mpoly.c`,
`obj_phys.c` and `runtime.c` follow the text of id Software's *Quake* and its tools, which id
Software published under the GNU General Public License, version 2.
