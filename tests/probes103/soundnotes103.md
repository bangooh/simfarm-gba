# R103 optional sound probes

The standard build with --qa checks conversion against the supplied VOC files, channel isolation and playback scheduling. These separate developer probes were used for listening tests. They do not download or include audio. They require an existing local development build directory with the generated audio.h and audio.bin, matching test.elf and field.gba, and the C sources. A normal release build removes this temporary directory.

Use mGBA 0.10.5 and its C headers. mix103.c uses the DMA fields of that version's GBA save state layout. Check those offsets again when changing the emulator. In a scratch copy of the development build, put the probe files under qa/ and run the following from the build root. Use the matching nm for ARM ELF and provide the mGBA include and library directories through the compiler environment.

    nm -n test.elf | awk '$3~/^(audioBank|running|mode|songNow|sound|song)$/{print "#define LOC_"$3" 0x"$1}' > qa/symbols103.h
    cc -O2 qa/mix103.c -lmgba -o qa/mix103
    python3 -B qa/record103.py
    cc -O3 -I. qa/pcm103.c -lm -o qa/pcm103
    qa/pcm103 amain genfarm dfarm ffarm cowman rodeo carnival alien
    python3 -B qa/trace103.py 103
    python3 -B qa/range103.py 103

The recording harness sets song IDs in emulator RAM after pausing. It checks the actual cartridge output against the converted data. The match is not a comparison to a DOS waveform. Use a fresh scratch directory for each run. The DOS duration data in the results came from a separate DOSBox Pure recording of each song in the supplied game. The analysis used 10 ms spectral frames.

For isolated effects make another empty directory with copies of audio.h, audio.bin, mixer103.h, start.s, link.ld, fix.py, header.bin and the files lab.c, mix103.c, check.c. Build lab.c in place of main.c with the same Zig flags and cartridge fixup. This creates a separate diagnostic ROM. Regenerate symbols103.h from that ELF as above, but without the qa/ prefix. Compile mix103.c against libmgba. Run the following from the diagnostic directory.

    ./mix103 field.gba fx w2900
    cc -O3 check.c -lm -o check
    ./check

This exercises the unchanged playback code with all 25 effects in order. The checker compares the uncompressed output after sample-rate and latency alignment, measures silence 512 through 3999 output samples past the effect, and checks the active DMA address each frame. Neither the test driver nor a sound selection screen is part of the release ROM.
