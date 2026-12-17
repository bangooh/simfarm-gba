# Component and distribution notes

This is an independent, unofficial project. This project is not endorsed by or affiliated with EA or its licensors. Names identify compatible software. Rights in the original game and third-party software remain with their respective owners.

Supply your own compatible English DOS game files. The loader reads the game locally and never launches its executable. Keep the source installation, extracted or converted content and completed cartridge image private. No permission to redistribute game content is supplied by this source package. No new license for the engine is granted by this notice.

## External tool inputs

Save the linked copies of `opl3.c`, `opl3.h` and `gbafix.c` in a local `tools/` folder beside `build.py`. Use the exact revisions below. The builder reads these files locally and performs no network requests. The repository excludes the external tool sources, host binaries and GBA logo block. The last two rows identify packages installed separately with pip.

아래 표에서 `opl3.c`, `opl3.h`, `gbafix.c`를 직접 받아 `build.py` 옆의 `tools/` 폴더에 저장하세요. 연결된 버전을 그대로 사용해야 합니다. 제작기는 로컬 파일만 읽습니다. 마지막 두 항목은 pip로 별도 설치하는 패키지입니다.

| Component | Pinned input | Use |
|---|---|---|
| [Nuked-OPL3](https://github.com/nukeykt/Nuked-OPL3/tree/267ec689abd2792469698a85bec1ebb4d57254ce) | [opl3.c](https://raw.githubusercontent.com/nukeykt/Nuked-OPL3/267ec689abd2792469698a85bec1ebb4d57254ce/opl3.c) and [opl3.h](https://raw.githubusercontent.com/nukeykt/Nuked-OPL3/267ec689abd2792469698a85bec1ebb4d57254ce/opl3.h) | Host-side FM rendering. The file headers specify LGPL 2.1 or later. |
| [devkitPro gba-tools](https://github.com/devkitPro/gba-tools/tree/054d507f90d32784274b6cf7e03f1c43d02d7a57) | [gbafix.c](https://raw.githubusercontent.com/devkitPro/gba-tools/054d507f90d32784274b6cf7e03f1c43d02d7a57/src/gbafix.c) | Read the standard GBA header data. The tool is never executed. Its source header specifies GNU Library GPL 2 or later. |
| [Zig](https://ziglang.org/) | ziglang 0.15.2 | ARM compiler and binary conversion |
| [Pillow](https://python-pillow.org/) | Pillow 11.3.0 | Image conversion |

The host audio helper is compiled and run in the temporary build directory. The cartridge uses the resulting audio data. Review all applicable rights, terms and third-party notices before publishing a repository or distributing any product. An asset-free source tree alone does not establish permission to publish a fan project.
