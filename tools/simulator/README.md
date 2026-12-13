# BellBounce simulator

Run from the root with CMake 3.16 or later and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/game_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/game_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the configure command.

The optional directory argument selects the output folder. The demo writes 160 numbered PPM frames at 50 ms intervals and three named stills. Matching files are overwritten. On Windows, run ./tools/simulator/make_images.ps1 with ImageMagick 7 on PATH to generate the GIF and PNGs.

Run arcade_play.exe alongside game_sim.exe for interactive play on Windows. The window uses the same game code at 4× scale. Z and X map to buttons A and B. Space sends both buttons. Escape closes the window. The game stops advancing while the window is in the background.

The tests compare deterministic demo frames across time steps, verify the two output resolutions and check pause, retry, scoring, byte order, partial strips and buffer guards.
