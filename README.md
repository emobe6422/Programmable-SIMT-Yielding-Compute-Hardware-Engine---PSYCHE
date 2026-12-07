No AI used for RTL generation. Claude used a small bit (<15%) for the emulator and a lot (>50%) for the assembler. I wasnt really interested in the assembler besides the new instructions (which I haven't even gotten to yet).

UVM, Assembler and Emulator are being made in parallel currently.

Currently:
-emulator scalar component about done. Writing cpp code to verify it. Need to read more on the GPU book and take a look at tiny GPU. I'm starting to hit the real part of this project, so I have to carefully make my design decision. Claude actually isn't that good at helping me choose design choices, so it's up to me to figure out what comes next (yay!)

Make some simple self checking TB's then move on to more stuff

Link to check out the wip documentation:
https://docs.google.com/document/d/18SE2LMBSRBfYAjMrl6ifSK7LZMf0lSKwwFyZZTDHly8/edit?usp=sharing

Link to check out the ISA's instruction (70% RISC based, 30% AMD based):
https://docs.google.com/document/d/1B7M0C_R3KBA8vSXxU88JsNecfSQaQFuy6l8b3Vo932w/edit?usp=sharing

Current run command: g++ -std=c++17 emulation\emulator.cpp verification\unit_tests.cpp -o unit_tests.exe; .\unit_tests.exe
