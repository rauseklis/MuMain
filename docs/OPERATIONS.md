# Operations — how the whole project fits together

Read this first if you start work on the game, whether you are a person, Claude, Codex or any other assistant. It describes the two
repositories, the live server, how changes reach it, how to test safely, and the rules the owner set. Details of single features are in
`docs/` (see the index at the end).

## The project

A private MU Online server and its game client, built by two people (the owner and their brother).

| | Server | Client |
| --- | --- | --- |
| Repository | [`rauseklis/OpenMU`](https://github.com/rauseklis/OpenMU) (C#, .NET 10, PostgreSQL), a fork of `MUnique/OpenMU` | [`rauseklis/MuMain`](https://github.com/rauseklis/MuMain) (C++, CMake), a fork of `sven-n/MuMain` |
| Default branch | `master` | `main` |
| Features added | Auction House, vaults, Jewel Bank, Jewel Rain, king maces, Lorencia lost maps, ... | their windows and rendering |

Both repositories use **pull requests with merge commits**; work is done on branches in git worktrees under `.worktrees/`. Server and
docs-only tasks use separate worktrees; client builds reuse an available long-lived worktree as described below. Keep the client build
worktree after a task; remove a task-specific worktree after its branch is merged. The client repository has `AGENTS.md` and `docs/CODING_RULES.md`: follow them.

### The protocol ties the two together

The client and the server speak a protocol that is defined in XML in the **server** repository (`src/Network/Packets/**/*.xml`). The client
is built from three NuGet packages packed from it (`MUnique.OpenMU.PlugIns`, `.Network`, `.Network.Packets`), kept in this repository's
`nuget-feed/` folder; `nuget-feed/README.md` says how to update them. The version (now 0.9.27) is in the three server project files and in
`ClientLibrary/MUnique.Client.Library.csproj` (`OpenMuPacketsVersion`). **A change to the packets must be merged to both repositories
together**, because a client with other packets cannot talk to the server. Encrypted requests longer than about 180 bytes must be C4
packets (a C3 packet cannot carry them); see `docs/jewel-bank-handover-2026-10-20.md`.

## The live server

A Contabo VPS (Cloud VPS 4: 4 vCPU, 8 GB, Ubuntu 24.04, location EU), billed monthly by the owner. It runs 24/7.

- **Address:** `109.199.104.230`. Connect server `44405` (GMO client definition) and `44406` (open-source client definition; use this one), game
  servers `55901`-`55906`, chat `55980`. The admin panel is **not** public: it listens on the server's `127.0.0.1:8080` only.
- **What runs:** `/opt/openmu` holds `docker-compose.yml`, the scripts and `.env` (the generated database and admin passwords; never commit or
  print it). Two containers: `openmu` (the image `ghcr.io/rauseklis/openmu`, built from `src/Startup/Dockerfile`) and `database` (PostgreSQL 17,
  the data in a Docker volume). Both restart by themselves. The server clock is UTC.
- **Deploys happen by themselves.** Every merge to `master` of the server repository runs `.github/workflows/deploy-live.yml`: build the image,
  push it to GitHub's container registry, copy the compose files to the VPS over SSH, run `/opt/openmu/deploy.sh <image>` (backup, pull, restart).
  About 5 to 10 minutes; players are disconnected for about a minute. The workflow needs the repository secrets `DEPLOY_HOST`, `DEPLOY_USER`
  (`deploy`), `DEPLOY_SSH_KEY` and `DEPLOY_KNOWN_HOSTS`; without them it only builds the image. Documentation-only changes do not deploy.
  Setup details and the roll-back steps: `deploy/live/README.md` in the server repository.
- **Backups:** `/opt/openmu/backups` (a dump before every deploy and nightly at 03:30, 14 days) plus Contabo's Auto Backup snapshots. Copy the dumps
  off the server now and then.
- **Looking at it** (needs an SSH key that is on the server): `ssh <user>@109.199.104.230`, then `cd /opt/openmu && docker compose ps`,
  `docker compose logs --tail 100 openmu`; the database: `docker compose exec database psql -U postgres -d openmu`.
- **The owner's PC:** `C:\Users\rause\.ssh\config` has the shortcut `openmu`: `ssh -N openmu` opens the admin panel at `http://localhost:8080`.
  The keys are in `C:\Users\rause\.ssh\openmu-vps\` and `openmu_admin_ed25519`; the game account and admin panel logins are in
  `C:\Users\rause\.ssh\openmu-vps\game-accounts.txt`. None of this is in any repository. These paths describe the owner's PC, not every
  contributor's machine; do not assume they exist or read credential files to prepare a client. The owner enters game credentials manually.
- **Accounts:** the 20 default OpenMU test accounts were banned (they have well-known passwords); only `testgm` and `testgm2` (game masters) are
  active, with random passwords. Make real accounts in the admin panel. Note: the Auction House refuses accounts younger than 24 hours
  (`MinimumAccountAgeHours`), and `Account.RegistrationDate` of the two GM accounts was set back to get round it.
- **Security rules:** SSH accepts keys only; fail2ban runs; the firewall (`ufw`) allows SSH and the game ports only. Never print or commit
  secrets or the Contabo API credentials. Other people's keys are added to `/home/deploy/.ssh/authorized_keys`.

## The client

- **Windows only.** Nobody here plays or releases the client on Linux or macOS. Those CI builds (inherited from the original MuMain project, where they
  check cross-platform support) are switched off with `if: false` in `ci.yml` and `fork-ci.yml`. Do not re-enable them, fix them or write code for them.
  What matters: the Windows build, the Windows editor-on check in `fork-ci.yml`, and Quality Gates. (The live server is Linux in Docker: unrelated.)

- **Is this computer set up properly?** `powershell -ExecutionPolicy Bypass -File scripts\check-setup.ps1 -Target <client folder>` is a read-only check (git, GitHub login,
  Visual Studio, clone, dev worktree and its build, game folder and `config.ini`, live server, `ssh openmu`). It prints OK / WARN / FAIL with what to do. Run it at the start of a session.
- **The fast path for your own testing: build locally, install locally.** GitHub's build takes 20 to 40 minutes (its machines start empty and recompile
  the whole client; builds also queue one after another). A local incremental build in the warm dev worktree takes about a minute. So after a client
  change: in the dev worktree run `scripts\build-client-windows.cmd x64` (finds Visual Studio, activates it, configures and builds), then
  `powershell -ExecutionPolicy Bypass -File scripts\update-live-client.ps1 -Target <client folder> -LocalBuild out\build\windows-x64\src\Release`
  (keeps `config.ini`, syncs new and changed `Data` and `fonts` files from the clone itself, works from any folder, refuses while the game runs; never copy game files by hand). Use the GitHub bundle (`update-live-client.ps1` without `-LocalBuild`) for a person
  who does not build locally, for example to give the brother's PC the same build as the merged `main`.
- **After every merged client change, update the client folder with `scripts/update-live-client.ps1` — nobody downloads or unpacks anything by hand.**
  Run `powershell -ExecutionPolicy Bypass -File scripts\update-live-client.ps1 -Target <the client folder>` (the owner's is
  `C:\Users\rause\OneDrive\Desktop\OpenMU Live Client`, the brother's `C:\OpenMU Live Client`). It finds the newest bundle that matches `main` (a build that only misses documentation changes counts),
  waits for a running build or starts one if none exists, downloads the artifact, unpacks it and copies it over the client folder while keeping
  `config.ini`, `Data` and `fonts`. It refuses to run while `Main.exe` of that folder is running (it never closes the game): ask the owner to close
  the game, run it again, then tell them to start `Main.exe`. `-RunId <id>` installs an older build; `-Force` reinstalls the same one. The assistant
  runs this itself as the last step of a client change: the owner only restarts the game. Downloading bundles built by this repository's own
  workflows into the client folder is permitted (standing permission, 2026-10-21).
- **Bundle:** the Windows x64 no-data bundle is built by the `CI` workflow of the client repository (`Windows Native Build`) on pushes to `main`
  and can be started by hand (Actions → CI → Run workflow, on `main`). Download the artifact
  `mu-client-windows-native-x64-release-editor-off-no-data-main`, extract it, and add the `Data` and `fonts` folders from `src/bin/` of this
  repository (the bundle has the program only). The ZIP may contain a runtime `.tar.gz` that must also be unpacked. A locally built x86
  or x64 Release runtime is also supported. Use a standalone folder outside Git repositories, for example `C:\OpenMU Live Client`; existing
  paths on another person's PC are examples, not prerequisites. Copy all matching runtime DLLs and shaders, seed a clean configuration,
  and launch with that folder as the working directory. See [the assembly checklist](CODEX_GUIDE.md#assemble-a-standalone-client-from-a-local-build).
- **`config.ini`** decides the server: `ServerIP=109.199.104.230`, `ServerPort=44406`. The client **ignores the `/p` argument**; it reads
  `config.ini`. The owner signs in manually; assistants do not log in or control the window. File/build verification does not verify gameplay.
- **Readiness:** verify TCP connections and at least four greeting bytes on both live ports 44406 and 55901, without sending login packets.
  Record failures/timeouts separately; an open port does not prove login succeeds. Report the full prepared `Main.exe` path.
- **Shipping access:** `gh auth status` and `gh api user --jq .login` must identify your active account; check `.permissions.push` using
  `gh api repos/rauseklis/OpenMU --jq .permissions` and the equivalent for `rauseklis/MuMain`. When requested, prove Git push access with
  a throwaway branch/worktree in each repository, delete only your probes afterward, and do not merge them. Never print an auth token.
- The CI also runs a test that pins the Windows job's workflow text (`tests/test_windows_workflow_contract.py`); change both together.
- The production game client the owner runs elsewhere (`C:\Games\Emberion Client`) is an older build; leave it alone.

## Working and testing

- **Never use the real database or the real server.** The owner has their own local server and database (`openmu`, started from the
  `auction-create-c4` worktree); do not stop, change or point anything at it. Test with a throwaway PostgreSQL database and a second server
  with shifted ports (`docs/jewel-bank-handover-2026-10-20.md`, "Trying it in the game"), or on the live server when the owner says so.
  The shipped `ConnectionSettings.xml` defaults to `openmu`: before starting, point every runtime context to a disposable database/cluster
  and port. `DB_HOST`/admin environment variables do not change the database name or port. Fresh seed data enables automatic startup,
  even without `-autostart`; prepare the fixture and shift game endpoints before running beside the real server. The complete guide
  describes these safeguards and the clean-build source-generator prerequisite.
- **Client builds: use the long-lived "dev" worktree.** A new worktree has an empty build folder, so its first client build compiles about 820 steps
  (10 to 20 minutes); later builds in the same worktree only recompile what changed. The owner's machine has one with a warm x64 Release build:
  `C:\Users\rause\OneDrive\Desktop\mu-online-openmu\client\.worktrees\dev`. Start a client task there with `git switch -c <branch> origin/main`
  (never edit `main` itself), build with `cmake --build --preset windows-x64-release` from a Developer PowerShell (or `cmd` after
  `vcvarsall.bat x64`, with `VCPKG_ROOT` set), and when the branch is merged put it back with `git switch --detach origin/main`. Two sessions must not
  build in the same worktree at the same time: a second session creates its own worktree and accepts the one-time slow build. Server builds take
  1 to 2 minutes, so a fresh server worktree per task is fine.
- **Do not control the game** (no automated clicks or keys into the game window); starting and stopping your own test processes is fine, and
  the owner plays and reports.
- GM commands for staging items and events on a test server: `/item <group> <number> [level]`, `/jewelrain` (see the Jewel Rain design), `/startdarkdevias`, `/startdarklorencia`, `/startdarknoria`, `/startdarkelbeland` and `/stopdark` (Dark Skeleton Invasion).
- Build the client with `-DBUILD_TESTING=OFF` for the game; unit tests are built separately (see the Jewel Bank handover).
- The repository mixes LF and CRLF line endings: keep the file's own endings when you edit.

## Rules set by the owner

1. **A session may push, open pull requests and merge, and so deploy** (the owner said on 2026-10-21 that any new session is allowed to
   deploy). A merge to `master` goes **live within minutes** and disconnects players for about a minute, so before merging: run the tests,
   test the change on a throwaway server when it touches the game, say plainly what was and was not tested, and merge server and client
   changes that share packets together. Do not merge a change you have not built and tested.
2. Do not change GitHub settings or secrets, or the live server's configuration (firewall, SSH, accounts, the `.env` file), without showing the owner first and getting a yes.
3. Never touch the owner's real server or database. Do not delete the live database, backups, or other people's branches or worktrees without a yes.
4. Do not control the game window.
5. Do not ask for or handle passwords; secrets go through files on the owner's PC or GitHub secrets, not into chat.
6. Be honest about what was tested and what was not.

## Common tasks

- **Ship a server change:** PR to `master` → merge → watch Actions → Deploy live server → check `docker compose ps` and that a login still works.
- **Ship a client change:** PR to `main` → merge → run CI by hand if no push run started → download the artifact → tell the owner where it is.
- **Roll back the server:** run the deploy workflow from an older commit, or on the VPS `./deploy.sh ghcr.io/rauseklis/openmu:<older commit>`;
  restore a dump if a database change must be undone (`deploy/live/README.md`).
- **Change a setting that lives in a file the container cannot write** (for example `AuctionHouse.ini`, which the server cannot read inside the
  container yet): it needs a mount in `deploy/live/docker-compose.yml` first.
- **Time zone:** periodic events and Jewel Rain use `SystemConfiguration.TimeZoneId`; empty or invalid values fall back to UTC.
  `Europe/Riga` selects Latvian time; changing only the container's `TZ` does not configure the event time zone. Verify the actual live value
  and obtain the owner's approval before any live configuration change.

## Index of feature documents

- Jewel Bank: `docs/superpowers/specs/2026-10-20-jewel-bank-design.md`, `docs/jewel-bank-handover-2026-10-20.md`
- Jewel Rain: `docs/superpowers/specs/2026-10-21-jewel-rain-event-design.md`, `docs/superpowers/plans/2026-10-21-jewel-rain-event.md`
- Dark Skeleton Invasion (daily event on both servers plus Kalima 2-7, `/startdark<map>`, `/stopdark`, darkened maps): `docs/dark-skeleton-invasion.md`
- Auction House: `docs/auction-house-claude-handover-2026-10-13.md`, `docs/auction-house-claude-handover-2026-10-11.md`
- Packets folder: `nuget-feed/README.md`
- Live server setup (server repository): `deploy/live/README.md`
- HD interface textures: `docs/ui-hd-textures.md`

## MU Helper lifecycle and minimized-window regression

- The official MU Helper (the Z settings/helper button, not held right-click)
  must stop locally on Escape, death, safe-zone entry, teleport and logout.
  Stopping does not depend on receiving a server acknowledgement. A delayed
  start acknowledgement must not restart a helper explicitly stopped by the player.
- Inactive helper stops leave manual attacks and movement alone. An active stop
  cancels the queued repeating attack, spell target and walking path.
- Windows messages already owned by SDL must not also pass through the legacy
  default window procedure. Keep legacy Enter/IME, F10 and protection handling;
  SDL handles minimize/restore, resize, paint and close.
- Reproduction on the installed Windows client: minimizing left the helper
  active while WorldTime, animation and helper ticks froze until restoration.
  Two in-memory snapshots showed the main thread in NtUserMessageCall through
  SDL WIN_WindowProc/WIN_PumpEvents. Removing duplicate native default handling
  is a candidate correction; Windows build/tests and the same minimize/restore
  gameplay check are still required before calling it verified.
- Verify after installation: Escape with a UI open, death and respawn, stop with
  no server reply, reconnect resume, minimize for at least 20 seconds, then
  restore. Also check ordinary movement, F10, chat/IME, resize and titlebar close.

## Atlans town exit client crash

Leaving the safe zone near Atlans (20, 28–29) can expose a newly spawned ambient object. Its alpha may still be below the body renderer's visibility threshold. A rejected `RenderObject` call has not prepared the model's bone palette: effects and projected shadows must be skipped for that object in that pass. `Engine::AI::RenderBoidPass` keeps these operations together.

A Windows crash captured on client commit `d96579a` followed `RenderBoids -> RenderBodyShadow -> EnsureCpuVertices -> SkinVertices -> VectorRotate` and read address `0x60`. This is a client rendering fault; changing gates or swimming requirements does not fix it. The regression tests cover both rejected and successful body draws, including a previously prepared palette belonging to another object.

After updating the client, manually check leaving Atlans town without wings, first with gloves below +5 (slow swimming), then with gloves +5 or higher (fast swimming). Check visible ambient objects and shadows in other maps too. Automated checks do not replace this in-game validation.

## High-FPS weapon trails and falling motion

Weapon trails cover only the animation distance advanced during each rendered
frame. The distance is `PlaySpeed * min(25 / FPS, 1)`, with proportionally fewer
sample points at high FPS; trail lifetime advances in original 25 Hz steps.
This prevents overlapping orange/yellow trails without shortening their lifetime.

Falling, knockback, corpse sinking and rotating effects scale their movement by
the same reference-frame factor. Ball spin damping uses `pow(0.8, frameFactor)`
instead of applying 0.8 once per rendered frame. The original 25 FPS behavior is
preserved; discrete acceleration can differ by one reference step at higher FPS.
Check combat trails, monster deaths, event falls and bouncing balls at both
25 FPS and 60 FPS or higher after updating.

Both players install the merged client with `scripts/update-live-client.ps1
-Target <game folder>` from their own client clone. Close Main.exe first. The
updater downloads the matching GitHub Windows bundle and keeps config.ini;
neither player needs to send EXE or DLL files manually.

## Offline leveling and client exit

Start MU Helper, then type /offlevel. On a successful handover the client
closes; the character continues leveling on the server. Logging in manually
stops offline leveling. A server-requested close must cancel automatic
reconnection, including a reconnect already waiting to start.

After updating, verify /offlevel closes Main.exe and leaves the character
offline leveling until the next manual login. Also verify that an ordinary
connection loss still reconnects and minimizing/restoring still works.

## Chaos Machine upgrade preview

Equipment +10/+11 uses 60%, +12/+13 55%, and +14/+15 20%. Luck adds 20 percentage points. Excellent, Ancient and Guardian categories each subtract 10 points; socket items subtract 20. Penalties accumulate, with a minimum of 0%. Other recipes retain their existing calculation. Install the current client with the updater so the displayed upgrade chance matches the server. The server decides the outcome.

## MU Helper: picking up items by name

In the MU Helper's Obtaining tab, tick "Pick Selected Items" and "Add Extra Item", type a name, press Add, then press
Save Setting (the list is used only after saving). The helper picks up a dropped item when an entry appears anywhere in
its name: upper and lower case do not matter, and spaces around the entry are ignored. Each entry is checked against
two names: the name shown above the item on the ground, and the item's own name with its level (for example a Silver
medal is a "Box of Luck +5"). A short entry matches more: "Box" picks up every Box of Luck level, the ribbon boxes and
the Silver and Golden Boxes; "Silver" picks up Silver medals and Silver Boxes.

Bonus drops and what to type (the English ground name):

| Drop | Type |
| --- | --- |
| Box of Luck +0 | `Box of Luck` (also matches all levels below) |
| Box of Luck +1, +2, +3 | `Star of Sacred Birth`, `Firecracker`, `Heart of love` |
| Box of Luck +5, +6 | `Silver medal`, `Gold medal` (`medal` takes both) |
| Box of Luck +7 | `Box of Heaven` |
| Box of Luck +8 to +12 | `Box of Kundun +1` to `Box of Kundun +5` (`Kundun` takes all five) |
| Ribbon boxes | `box of red ribbon`, `box of green ribbon`, `box of blue ribbon` (`ribbon` takes all three) |
| Ancient boxes | `Silver Box`, `Golden Box` |

The helper also stops waiting for a drop that moved out of its pickup range, and gives up a drop it cannot walk to, so
hunting continues. After updating, check that the helper picks up a Silver medal typed as `Silver medal`, and that it
keeps hunting when a wanted drop lies behind a wall.

To see why the helper took an item you did not want, open `MuError.log` in the game folder. Each time the helper starts
it writes the pickup settings it is really using (they can differ from what the window shows until you press Save
Setting), and every item it goes to pick up is listed with its name and the setting that allowed it ("reason").

### MU Helper: hunting range

The hunting range is a circle around the spot where the helper was started, not around where the character stands
at the moment: monsters outside it are not chased, and a target that walks out of it is let go. Only where a monster
stands counts, not where it is walking to: a far monster running at the character is not chased until it is inside. A range of 6 reaches
about 9 tiles in a straight line (the corner of a 6 by 6 square). Self Defense switches to a monster only when that
monster attacks the character inside the range; with Long-Range Counter Attack also on, attackers outside the range
are answered too. After updating, check that the helper no longer runs after monsters 20 or more tiles away.

### MU Helper: attack speed

The helper attacks as fast as holding the mouse button does: after a hit it starts the next attack as soon as the swing
ends, so attack speed counts in full. Before, it only looked every 250 ms and waited up to a quarter second after each
swing, which made it clearly slower than manual attacks at high attack speed. Only a hit whose swing was seen is
followed up this way; buffs, healing, potions, pickup, repair and walking back still run every 250 ms as before, so they
are not sent to the server more often. Skill and buff timers set in seconds are now real seconds (they used to last
1.25 s each). After updating, compare 10 seconds of helper attacks with 10 seconds of holding the mouse on the same
monsters: the hit count should be about the same.

## Dark skeletons (monsters 1111 to 1113)

Three custom monsters built on the Death Bone skeleton, drawn bigger (the weapon grows with the hand) and much darker
(a quarter of the terrain light, so they still follow day and night). The skill is only the look: each attack hits its
one target like a normal monster attack. All have level 100; the monster scaling of each server (health, attack rate)
is applied on top of the values below. For testing one of each spawns in Devias.

| Monster | Look | Attack shown as | Values (database) | Devias test spawn | Drops (one box per kill, nothing else) |
|---|---|---|---|---|---|
| Bone Crusher (1111) | 20% bigger, sparks while walking, Gorgon Staff | Evil Spirit | 25 000 health, damage/defense/defense rate 100, attack rate 300, range 3, a hit every 2 s | 221/81, respawn 10 s | Box of Heaven 45%, Firecracker 45%, Pink Chocolate Box 10% |
| Dark Reaper (1112) | 20% bigger, sparks while walking, Rune Blade | Hellfire (jumps like a player casting it) | 50 000 health, damage/defense 300, attack/defense rate 1000, range 2, a hit every 2 s | 222/85, respawn 20 s | Box of Heaven 45%, Star of the Sacred Birth 45%, Blue Chocolate Box 10% |
| Dark Skeleton (1113) | 10% bigger, sparks while walking, Skull Staff | Flame | 10 000 health, everything else 100, range 4, a hit every 2 s | 223/83, respawn 10 s | Silver Medal, Gold Medal, Box of Heaven, Firecracker, Heart of Love, 20% each |

The server adds them with updates 181 and 184 and sets values and drops with updates 182 to 184. After updating, check
in Devias: size, darkness, sparks while walking, the weapon in the hand, the attack effects, and the names above them.
