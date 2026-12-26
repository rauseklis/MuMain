# Item viewer

`ItemViewer.exe` shows one item at a time on a player mannequin, without a server and without logging in, so a
change to how an item looks can be checked before it is merged or deployed. It is built from the same code as
`Main.exe`, so an item looks in it exactly as it would in the game built from the same branch: model, textures,
glow, excellent shine, level glow, the way it sits on the character, and its inventory icon.

It is a separate program. It is never built by default, is not part of the CI bundle and is not installed by
`scripts/update-live-client.ps1`; players never get it. It is a companion to the monster viewer
(`docs/monster-viewer.md`), built the same way.

## Building it

From a Developer command prompt in the repository (or the dev worktree), on the branch with the item change:

```
cmake --build --preset windows-x64-release --target ItemViewer
```

It lands next to `Main.exe` in `out/build/windows-x64/src/Release`.

## Making a viewer folder to hand out

A viewer folder needs `ItemViewer.exe`, the DLLs beside it (`MUnique.Client.Library.dll`, `libcrypto-3-x64.dll`,
`libcurl.dll`, `z.dll`), the `shaders` and `fonts` folders and a `config.ini` with only the `[Window]`, `[Audio]`,
`[UI]` and `[Render]` sections. It has no `Data` folder of its own.

## Where it reads the items from

The items (the `Data` folder) come from a game folder, in this order:

1. its own folder, when the viewer was put into a game folder;
2. the folder given with `--game "<game folder>"`;
3. `C:\OpenMU Live Client`.

It only reads that folder: it writes nothing there (no settings, no model preload list). Its log (`MuError.log`) and
its Print Screen pictures stay in its own folder.

## Using it

A player mannequin stands on the character selection stage, wearing the item. The item's group, number, name,
level, class and the inventory icon are shown in the top left. A weapon or shield goes into the hand, armour parts
onto the body, wings onto the back; Rage Fighter glove weapons (the Divine Claws) show on both hands.

| Key | What it does |
| --- | --- |
| Left / Right | previous / next item |
| Page Up / Page Down | 10 items back / forward |
| Home | back to the Divine Claws (group 0, number 56) |
| Up / Down | item level +/- (0 to 15), for the level glow |
| E | excellent on / off, for the excellent shine |
| C | the next class of body wearing the item |
| T | town on / off (the item as it looks in a safe zone) |
| Space | stand / attack, to see a weapon in motion |
| A / D | turn the mannequin |
| W / S | camera closer / farther |
| Print Screen | picture, saved in the viewer's folder |
| Esc | quit |

The stage is lit by the character selection world, which is darker than most maps.

Start options:

- `--item <index>`: start at that item, where the index is `group * 512 + number`.
- `--group <g> --number <n>`: start at that group and number instead.
- `--class <0-6>`: the body wearing it (0 Rage Fighter, 1 Dark Knight, 2 Dark Wizard, 3 Fairy Elf,
  4 Magic Gladiator, 5 Dark Lord, 6 Summoner).
- `--shots "<folder>"`: take a fixed set of pictures (front, side, a moment of the attack) of the item given with
  `--item`/`--group`+`--number`, save them as JPEG in that folder and quit. Used for checking a change without
  anyone at the keyboard.
- `--game "<folder>"`: the game folder to read the items from.
