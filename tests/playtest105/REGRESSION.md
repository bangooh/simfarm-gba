# SimFarm GBA playtest regression

These checks cover eight observations from the R104 playtest. The harness starts mGBA from a fresh save directory for each input path. It records snapshots and reads state without writing RAM. Save tests start a second emulator process on the same test save. No original game data or user saves are required in this folder.

The normal release build removes the temporary build tree. These optional developer probes need a retained local development build. The comparison.csv file records 26 checks against each revision. A failing check returns a nonzero exit status.

## Run

Use Python 3.9 or newer with Pillow, a C compiler, nm with support for ARM ELF files, and the mGBA 0.10.5 development library. Set MGBA_INCLUDE to the directory containing mgba/core/core.h and MGBA_LIB to the directory containing libmgba. The build tree must contain field.gba and the exact matching unstripped test.elf alongside main.c and state.h. Run the following commands from this folder, choosing a new output path on each run.

~~~sh
python3 harness.py /path/to/build /path/to/new-results
python3 check.py /path/to/new-results
~~~

To restrict the run to individual input paths, append their names to the first command. REPLAY in harness.py lists the available paths. The harness derives symbols from the provided ELF at run time and reads the memory layout from the matching source. It makes no changes to that build.

## Interpret the output

The full suite uses 25 input paths for 26 checks. Prints marked CHECK indicate a difference from the 0.9.0 target. The R104 baseline intentionally fails several checks. Each case produces a key sequence, state checkpoints, PNG files and an isolated save in the output directory. hash.txt identifies the ROM and results.json records each verdict. Key M means START and S means SELECT. A normal tap lasts 9 frames followed by 29 released frames. The lower-case w introduces a wait and the plus sign introduces a hold. IFSTOP, EVENT and CONFIRM tap buttons conditionally to handle the current speed, a wind notification and the overwrite question.

| Report item | Tested behavior |
| --- | --- |
| 1 | Cancel dirt road, paved road, cow or tractor placement. Check day progression at NORMAL against the unmodified control. Retain SLOW, FAST and PAUSE. |
| 2 | Save at week 2, quit at week 3, check the target slot, confirm the overwrite and reopen. Cancel the overwrite in a separate run. Check slot 2 and startup selection after SAVE AS. |
| 3 | Read cash, machinery assets, futures, total assets and machinery spending from the rendered 3-by-5 digits. Compare before buying a crop duster, after buying it and after selling it. |
| 4 | Check the same rendered ledger immediately after one grape futures contract. The suite does not cover final settlement. |
| 7 | Check a week rollover and the earliest selectable week, immediate confirmation, fixed harvest feedback and separate fertilizer acceptance and rejection states. |
| 8 | Check two blocked tractor placements and two successful purchases with cash changes. |
| 10 | Compare all 64 pixels on the center road tile in the preview and the finished road. Confirm the 115-dollar cost and inspection view. |
| 14 | Compare the selected region and menu pixels before loading and after cancellation with empty and populated slots. |
