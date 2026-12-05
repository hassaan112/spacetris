# Spacetris

A space-themed Tetris game written in C++ for the Windows console. Built as a group project.

<img width="1120" height="1024" alt="Spacetris" src="https://github.com/user-attachments/assets/1b2a3dea-1ae0-4f94-afa5-a2ac79acf8c4" />

## About

Spacetris takes the classic falling-blocks formula and gives it a space makeover. It runs entirely in a Windows console window, using a small set of helper files for drawing, colors, and keyboard input.

## Features

- Classic Tetris gameplay with a space theme
- Runs in the Windows console, with no extra libraries to install
- Keyboard controls using the arrow keys
- Colored output and custom window sizing

## Requirements

- Windows (the project uses `Windows.h`, so it won't build on macOS or Linux)
- [Visual Studio](https://visualstudio.microsoft.com/) with the **Desktop development with C++** workload installed

## Getting Started (Visual Studio)

1. **Clone the repository**

   ```
   git clone https://github.com/hassaan112/spacetris.git
   ```

2. **Create a new project in Visual Studio**
   - Open Visual Studio and choose **Create a new project**
   - Select **Console App** (C++) or **Empty Project** (C++), then click **Next**
   - Name it `spacetris` and click **Create**

3. **Add the source files**
   - In the Solution Explorer, right-click the project and choose **Add > Existing Item...**
   - Select all of the cloned files:
     - `spacetris.cpp`
     - `myconsole.cpp` / `myconsole.h`
     - `mygraphics.cpp` / `mygraphics.h`
   - If your new project came with a default `.cpp` file that has its own `main()`, remove it so there's only one entry point

4. **Build and run**
   - Press `Ctrl + F5` to build and run without the debugger, or `F5` to run with it
   - A console window will open with the game

## Controls

| Key | Action |
| --- | --- |
| Left / Right arrow | Move the piece sideways |
| Down arrow | Move the piece down |
| Up arrow | Rotate the piece |
| Esc | Quit |

## Project Structure

```
spacetris/
├── spacetris.cpp     # Main game logic
├── myconsole.h/.cpp  # Console helpers (cursor, colors, window size, key input)
├── mygraphics.h/.cpp # Drawing helpers
├── LICENSE
└── README.md
```

## Troubleshooting

- **The window looks cut off or misaligned:** try maximizing the console window or lowering the console font size.
- **Build error about converting a string literal to `char*`:** in your project's properties, go to **C/C++ > Language** and set **Conformance mode** to **No**.
- **Colors or input behave oddly:** run the game in the classic Windows console (`conhost`) rather than Windows Terminal.

## Contributors

Made by [hassaan112](https://github.com/hassaan112) and teammates.

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
