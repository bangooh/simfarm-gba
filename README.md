[![Watch the SimFarm GBA 0.9.1 showcase on YouTube](https://i.ytimg.com/vi/z-iSwasPhq4/maxresdefault.jpg)](https://youtu.be/z-iSwasPhq4)

# SimFarm GBA · 0.9.3

[한국어 사용법](README.ko.md) · [External tools and notices](NOTICE.md)

Build a native Game Boy Advance cartridge image from your own English DOS copy of SimFarm. This repository contains the C and assembly engine, asset converters, build scripts and tests. The builder reads game data locally without running the DOS program. It works offline once you have prepared the dependencies.

**Bring your own game ZIP or installation folder.** The repository excludes the DOS game, extracted assets, saves, prebuilt executables and finished ROMs.

## Changes in 0.9.3

- MOVE now closes the hand when you pick up an animal. Press A to place it or B to cancel and keep using MOVE.
- Moving a preset trough reveals the soil under it. You can reuse the spot once it is clear.
- Barn stalls become available when cattle leave or are sold. You can also select animals inside a barn.
- A machine can return to an empty bay that originally held that type in a preset barn.

**You can keep your 0.9.2 farm.** Back up the save, then copy it alongside the new ROM with the same base name, for example `SimFarm-0.9.3.sav`. Saves from 0.9.1 or earlier may appear empty. Keep those ROMs and saves together.

The title screen shows `V 0.9.3`. This release keeps the three-slot Flash driver introduced in 0.9.2 for EZ-FLASH OMEGA Definitive Edition Rev. B.

## Save and gameplay notes

QUIT → YES highlights the active slot and asks before overwriting. SAVE AS prefers a free slot. LOAD GAME selects the most recently saved farm.

Two labels intentionally depart from the DOS presentation. LOAN PAYMENTS includes principal repayments and leaves the expense and profit calculations unchanged. The thermometer rounds (°F − 32) × 5/9 to the nearest degree Celsius. Disaster stars indicate active events. Thunder plays at 17/32 of its original amplitude and the rooster at half amplitude. See [earlier test results](tests/results105.txt) and [playtest notes](tests/playtest105/REGRESSION.md).

We tested saving and reloading after a restart in mGBA. Power-cycle retention and audio on physical hardware still need verification. Map navigation reuses cached tiles. Entering a map or advancing the date can still cause a pause.

The builder reads the DOS event and housing notices, additional menu captions and evaluation labels from your game files. No Internet connection is used by the builder. The optional DOS replays use the same normalized input as the game build. Set `SIMFARM_REPLAY_DOS=1` when using `--qa`. The separate `SIMFARM_TEST_INPUT` variable is for the optional original-data unit test.

## Prepare the tools

Open a terminal in the project root, next to `build.py`. Use Python 3.9–3.13. You can check your game files with Python alone before setting up the compiler.

~~~sh
python3 build.py "Sim-Farm_DOS_EN.zip" --check-only
~~~

On Windows, use `py -3` in place of `python3`. Substitute your own ZIP or folder path. This check verifies 36 required files without compiling or writing a ROM.

### 1. Place three files in `tools/`

Create a directory named `tools` beside `build.py`. Save the three files linked in [NOTICE.md](NOTICE.md#external-tool-inputs) there, keeping their original filenames.

| Local path | Purpose |
|---|---|
| `tools/opl3.c` and `tools/opl3.h` | Render the game's FM music during conversion |
| `tools/gbafix.c` | Read the standard GBA header as data |

Use the exact revisions linked in the notice. The builder checks the files locally and stops if a required input is missing or incompatible. It never downloads dependencies.

### 2. Install the Python packages

Run the commands for your platform. This separate setup step uses pip to install Pillow 11.3.0 and Zig 0.15.2. For an offline installation, supply the matching local wheels with `--no-index --find-links /path/to/wheels`.

**macOS and Linux**

~~~sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
~~~

**Windows PowerShell**

~~~powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
~~~

On macOS the host audio renderer uses Clang when available. You may need the Apple Command Line Tools.

## Build the ROM

In the examples below, replace `python` with `.venv/bin/python` on macOS or Linux and `.\.venv\Scripts\python.exe` on Windows. Choose a new output name. The builder protects existing ROMs and matching `.sav` files.

~~~sh
python build.py "Sim-Farm_DOS_EN.zip" -o "SimFarm-0.9.3.gba"
~~~

If the game is in a folder or you keep the tools elsewhere, you can specify their paths directly.

~~~sh
python build.py "DOS Games/SimFarm" --opl3 "Nuked-OPL3" --header "gbafix.c" -o "MyFarm.gba"
~~~

The command line is the tested build path. If you prefer the optional GUI, test `python -m tkinter` in the same environment. If a window cannot open, use the CLI. This check needs a desktop session.

For a graphical interface, run `python gui.py` with a Tk-enabled Python in a desktop session. Select **English** at the top, choose **ZIP…** or **Folder…**, then **Save as…**. Use **Show tool paths** if needed. Click **Build ROM** to see the build log, final size and SHA-256.

### Options

- `--opl3` selects the directory containing the two pinned Nuked-OPL3 files.
- `--header` accepts a local `gbafix.c`, a gbafix executable or your own homebrew GBA ROM. If `tools/gbafix.c` is absent, the builder also checks the system path for gbafix.
- `--zig` selects a Zig 0.15.2 executable. Otherwise the builder checks the `ZIG` environment variable, the ziglang package and the system path in that order.
- `--verbose` shows converter and compiler logs.
- `--allow-modified` lets developers test a changed engine with a different ROM hash. Input checks, GBA header checks and save protection still apply.

## Compatibility and verification

The builder checks each required file by size and SHA-256. The supported English release contains `SIMFARM.EXE`, `MEGADATA.EEA`, `MEGADATA.IDX`, `SCEN0.SSM` through `SCEN7.SSM`, 24 crop records under `CROPS` and `SOUND/SIMFARM.OPL`.

Use a single installation. Filenames are case-insensitive and the ZIP can have an enclosing folder. Extra files and personal saves are ignored. Modified or mixed installations fail validation. ZIPs must be unencrypted, stored or deflated and at most 32 MiB. Both input types have a limit of 8,192 entries.

The builder generates data in a temporary folder and compiles the engine for ARM7TDMI. The default build writes a ROM only after it matches the 0.9.3 reference of **12,053,652 bytes** and this SHA-256 digest.

~~~text
fc221628112418bf71415946bbff0f9a32f7634291ca8e459c74fad0c4e2076d
~~~

Use **128 KiB Flash**. On an EZ-FLASH OMEGA Definitive Edition Rev. B, try Mode A → SD Card → FLASH128 (manual) → Clean Boot. After saving, open **START → FILE → LOAD GAME** to check the farm. Wait for saving and cartridge backup to finish before powering off.

## Development

~~~sh
python -B -m unittest discover -s tests -v
~~~

Set `SIMFARM_TEST_INPUT` to your own ZIP or game directory to enable the optional input integration test. The other tests use synthetic files. The `src/` directory contains the engine, linker script and asset converters. The top-level `dos_input.py` and `toolchain.py` validate game files and local tools.

This is an unofficial project. Keep game data and generated files out of commits. The 0.9.3 was tested on Linux x86-64 with Python 3.12.16, Pillow 11.3.0 and Zig 0.15.2. Native Windows and macOS builds and interactive GUI use remain unverified for this release.


## Map and menu controls

- Both preset and generated farms open in EDIT. Press START, select MAP and choose a layer with A. Move the rectangle by one world tile with the D-pad or hold it to repeat. Press A to go to the previewed area, or B to discard the move and return to the layers. The rectangle covers the visible EDIT terrain (26 × 17 cells, or 30 × 17 with the toolbar hidden). PROPERTY uses separate 8 × 8 parcels for trading. Hold SELECT for the legend.
- START → EDIT returns to your current farm view. Press B for editing tools. Buy structures and water facilities in the fourth BUY tab.
- MARKET VALUE opens the chart and 16 crops together. Select a crop with the D-pad and press B to close. Preset farms start with 29 zero samples and the current price. Designed farms use the DOS price history formula with a timer independent of the terrain seed. Saved farms retain their stored prices.
- The black date and funds text sits one pixel lower within the same gray band. The help button now ends just above that band.

The gray footer shows the date and funds. The black row lists shortcuts. The atlas reuses its rendered map while its data stays valid. During a drought, EXAMINE distinguishes exposed riverbed from remaining water using the current terrain.

- In SELL, pick a type on the left and press A to enter its list. Empty types show NOTHING FOR SALE. Choose an item and press A to sell it immediately. Press Left to return to the type column or B to close SELL from either column.
- In LOAD CROP, choose an unlocked crop on the left and press A. Choose its replacement on the right and press A to apply it.
- Press B in either list to go back to the left without making a change.

On the map, hold A to examine an object. Release A to return to the same tile. Selecting a field opens SCHEDULE. Selecting a parked aircraft opens its service controls.

The preview averages each DOS map tile into one pixel. H and T use black ink. GENERATE updates soil colors for the selected rainfall.

SELL shows three rows with item number, name, original grade stamp and price. Scroll with the D-pad. A, B, C and X represent livestock health, machine or aircraft wear, or crop loss. Equipment prices halve at 64, 128 and 192 damage.

Save and load keys now occupy the last two rows inside the wooden frame.

Press once per intro card. Move on the US map with the D-pad, press A for the menu or B to return to the map. The eight yellow squares use the original farms. The other 170 locations generate terrain with the selected climate. In DESIGN, press GENERATE after changing river or lake settings, then choose PLAY!.

Each slot stores one farm. The game writes to a spare 32 KiB page and checks that other pages have not changed. If a save fails, record the full error code. Codes 915 and 924 occur after the header write, so check LOAD GAME before saving again.

Terrain generation, pathfinding, long-term economics and real hardware timing still need comparison. New farms start in April of the RTC year, or 2026 without a readable clock. The eight scenarios start in 1993.

Append `--qa --verbose` to run the Clang/UBSan region, evaluation, transaction and save tests in the temporary build folder. For an optional mGBA save and reboot smoke test on macOS, set `MGBA_INCLUDE` and `MGBA_LIB` to the appropriate development directories and add `--mgba-test`.

## Toolbar and Farm Expert

Hold A on the toolbar question mark to see tool labels. Release to dismiss. Windows → Farm Expert opens the field icon index. Press B for the six topics. The START menu has no SELECT guide.

## Purchases and quitting

BUY starts on Cow. Reopening keeps the selected item. LOAD CROP lists all 24 files. Choose the left slot, then the right file. In-use slots and duplicate crops are protected. QUIT defaults to Cancel. Yes opens the save slots and only exits after a successful write. No exits without saving.

## Controls and verification

- Hold A over a water facility, shed, barn, silo or animal to examine it. Release A to return to the same map position.
- Use START → SPEED to change the clock. In the edit toolbar, PLANT and SPRAY open their local choices. On the SCHEDULE timeline and in harvest mode, use left/right for one week and L/R for one month (four weeks). In the crop picker the D-pad selects crops and L/R moves by month. CROP and TOOL are previews. Press A on the drop or thermometer to overlay weekly rainfall or temperature on the calendar. Select the same icon again to hide the numbers. The cursor starts on the drop. Select a crop, tool or CUT with A, press down to enter the calendar, then press A on the desired week to apply. TODAY jumps to the current week immediately. From the timeline press up for the tools or down for TODAY. Press down from TODAY for CUT. Press B on the timeline to close the window. Use the D-pad to move, A to confirm and B to return to the timeline. CUT requires a future week.
- BUY supports machinery on open ground or in a shed. Planes require an available airport. The shared equipment limit is 126. A on a parked plane opens service.
- DISABLE blocks locusts. For the five other disasters, the first selection clears DISABLE and the next starts the event if allowed.
- In EDIT, press B to select a tool. R cycles through STOP, SLOW, NORMAL, FAST and ULTRA. HAY and TROUGH stay active until cancelled. With MOVE, press A on a supply or animal. The hand closes until you place it with A or cancel with B. A preset barn can take back the same type of machine in its original empty bay. MOVE and VIEW toggle ditch valves with A. Use MOVE with an empty hand or GATE to toggle an installed fence gate. In Farm Expert, A on the farmer in a detail view plays the rooster sound. The ABOUT credits advance automatically.
- Set `SIMFARM_REPLAY_DOS=1` with `--qa` for additional replay tests. These compare isolated traffic, economic and scenario data. The long simulation checks repeatability on the port. Full DOS playthroughs, every random interaction and cartridge timing remain unverified.

## Playback and QA

The builder uses the English DOS Sound Blaster Pro FM instrument bank. The eight songs are rendered to mono PCM. The GBA timer interrupt controls music and effect boundaries even during map updates. The 25 VOC samples are checked independently. See tests/sfx103.md for the replay method. Controller feedback, mixes and musical timbres still need listening tests on physical hardware. GBA RTC fallback year remains 2026. The extra DOS replays test individual calculations and saved scenarios. Full long-term DOS equivalence remains unverified.
