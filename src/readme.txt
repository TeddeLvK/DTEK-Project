DTEK-V Tetris
Authors: Theodor Laséen Kuhlström & Jens F

========================================
1. REQUIREMENTS
========================================
- RISC-V 32-bit toolchain (riscv64-unknown-elf-gcc, objcopy)
- GNU Make
- DTEK-V board (DE10-Lite) or DTEK-V emulator (dtekv.fritiof.dev)

========================================
2. HOW TO COMPILE
========================================
Open a terminal in this directory and run:
    make clean && make

This compiles the C and assembly source files with -march=rv32im_zicsr -mabi=ilp32
and generates the binary file: tetris.bin

========================================
3. HOW TO RUN
========================================
On the DTEK-V emulator (dtekv.fritiof.dev):
1. Click "Load File" and select tetris.bin.
2. Make sure Button Behavior in Settings is set to "Momentary".
3. The game starts immediately on the VGA monitor, with controls printed in the terminal.

On the physical DTEK-V board:
1. Upload tetris.bin to the board using dtekv-run.
2. Connect a VGA monitor to view the game and use the board switches/button to play.

========================================
4. CONTROLS
========================================
SW0 (1st right) : Move Left (1 step per toggle)
SW1 (2nd right) : Move Right (1 step per toggle)
SW2 / BUTTON    : Rotate 90 degrees clockwise
SW3 (4th right) : Soft Drop (1 row per toggle)
SW4 (5th right) : Hard Drop
SW5 (6th right) : Hold Piece
SW6 / BUTTON    : Restart (on Game Over)
