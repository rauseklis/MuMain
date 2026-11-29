# Monster viewer

`MonsterViewer.exe` shows one monster at a time, without a server and without logging in, so a change to how a
monster looks can be checked before it is merged or deployed. It is built from the same code as `Main.exe`, so a
monster looks in it exactly as it would in the game built from the same branch: model, wings, weapon, glow, light,
animations and effects.

It is a separate program. It is never built by default, is not part of the CI bundle and is not installed by
`scripts/update-live-client.ps1`; players never get it.

## Building it

From a Developer command prompt in the repository (or the dev worktree), on the branch with the monster change:

```
cmake --build --preset windows-x64-release --target MonsterViewer
```

It lands next to `Main.exe` in `out/build/windows-x64/src/Release`.

## Making a viewer folder to hand out

A viewer folder needs `MonsterViewer.exe`, the DLLs beside it (`MUnique.Client.Library.dll`, `libcrypto-3-x64.dll`,
`libcurl.dll`, `z.dll`), the `shaders` and `fonts` folders and a `config.ini` with only the `[Window]`, `[Audio]`,
`[UI]` and `[Render]` sections. It has no `Data` folder of its own.

## Where it reads the monsters from

The monsters (the `Data` folder) come from a game folder, in this order:

1. its own folder, when the viewer was put into a game folder;
2. the folder given with `--game "<game folder>"`;
3. `C:\OpenMU Live Client`.

It only reads that folder: it writes nothing there (no settings, no model preload list). Its log (`MuError.log`) and
its Print Screen pictures stay in its own folder.

## Using it

The monster stands on the character selection stage, with its name and number and the shown action in the top left.

| Key | What it does |
| --- | --- |
| Left / Right | previous / next monster |
| Page Up / Page Down | 10 monsters back / forward |
| Home | back to the Fallen Knight (1114) |
| Up / Down | other action: stand, walk, attack, get hit, die |
| Space | start the action again |
| A / D | turn the monster |
| W / S | camera closer / farther |
| Print Screen | picture, saved in the viewer's folder |
| Esc | quit |

Attacks repeat every 2.5 s, hits every 1.5 s, and a dead monster stands up again and dies anew every 4 s. The monster
list holds every monster the client has a name for, plus the fallen angels 1114-1118.

Start options:

- `--monster <number>`: start at that monster.
- `--shots "<folder>"`: take a fixed set of pictures (front, side, two moments of the attack, the death) of the
  fallen angels, or of the `--monster` given, save them as JPEG in that folder and quit. Used for checking a change
  without anyone at the keyboard.
- `--game "<folder>"`: the game folder to read the monsters from.

The stage is lit by the character selection world, which is darker than most maps; skill effects that the server
starts (an Energy Ball flying to a target, for example) are not shown, only what the monster's own animation does.
