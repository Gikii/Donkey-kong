# King Donkey - Arcade Game

A 2D platformer arcade game inspired by the classic Donkey Kong. This project was developed as a university assignment for a programming course. The application is written in C++ using the SDL2 library, strictly avoiding the C++ Standard Template Library (STL) and relying on standard C functions for file operations.

<img width="1588" height="1283" alt="Zrzut ekranu 2026-02-24 212956" src="https://github.com/user-attachments/assets/cb99861d-9add-4c36-aa69-07ca7d434878" />

## Technologies and Limitations

1. **Language:** C++
2. **Graphics Library:** SDL2 (version 2.0.3 and 2.0.10)
3. **Architecture constraints:** The project was built without utilizing the C++ STL and uses the C standard library for handling file inputs and outputs.

## Implemented Features

The game includes the following core and advanced mechanics:

1. **Custom Engine:** Framerate-independent movement and animations, ensuring the game runs at the same speed regardless of the hardware.
2. **Player Mechanics:** Walking, climbing ladders, falling from edges, and height-limited jumping to overcome obstacles.
3. **Obstacles and Enemies:** Moving barrels with collision detection. The source of the barrels features dedicated spawn animations.
4. **Level Parsing:** Custom text-based file format (lvl1, lvl2, lvl3) for encoding level layouts. The game dynamically allocates memory based on the preamble data inside these files.
5. **Multiple Stages:** 3 different stages with advanced visual layouts, including tilted platforms. Progression to the next stage occurs upon reaching the top.
6. **Progression System:** Dynamic score tracking with bonus points for jumping over barrels or collecting trophies.
7. **High Scores System:** Saving and loading the leaderboard from a file. The game features an interactive menu to view paginated or scrollable high scores.
8. **UI and Menus:** Main menu with stage selection, graphical representation of remaining lives, and user text input for high scores supporting backspace correction.
9. **Animations:** Character running, climbing, and jumping, barrel rolling, enemy actions, and floating point popups.

## Setup and Compilation

### Windows (Visual Studio)

1. Clone the repository to your local machine.
2. Open the directory containing the project.
3. Launch either `szablon2vs17.vcxproj` or `szablon2vs19.vcxproj` depending on your Visual Studio version.
4. Build and run the project using the Local Windows Debugger.
