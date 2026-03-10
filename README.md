# monkeytyper

MonkeyTyper is a simple typing game written in C++ using SFML.

Words appear on the screen and move horizontally.  
The player must type them correctly before they reach the edge.

## Features

- typing gameplay
- score system
- high score saving
- pause / resume
- font selection
- speed control

## Controls

Space – pause / resume  
Escape – exit or return to menu  

Speed:
1–5 – change speed

Fonts:
F1–F3 – change font

Text size:
Arrow Up / Arrow Down

## Requirements

C++20  
CMake  
SFML

## Build

Clone the repo:

git clone https://github.com/water5985/monkeytyper.git
cd monkeytyper

Build:

mkdir build
cd build
cmake ..
cmake --build .

Run:

./monkeytyper
