# Lighting checks

Build the optional targets alongside the game from the configured project directory.

```powershell
cmake --build build --config Release --target 3d-engine lighting_tests lighting_benchmark
.\build\Release\lighting_tests.exe
.\build\Release\lighting_benchmark.exe
```

The CPU suite creates its own temporary save. The benchmark needs a working
OpenGL display and an `assets` folder in the working directory. Run it from
the repository root or a fresh directory containing a copy of the assets.
It exits with code 2 if `world/overworld` already exists. It discards the test
world without saving it.

The benchmark waits for 8192 chunks and their lighting jobs, then times
240 frames with a fixed camera, no ImGui, no buffer swaps and no VSync.
The reported texture and CPU volume counts do not include driver overhead,
column caches or temporary job storage. The render checks sample a snow
block at noon and midnight, change lamps repeatedly, isolate RGB emission,
and cross the streaming boundary before checking the lamp again.

For a baseline, compile the same benchmark with `BASELINE` defined against
the engine sources and shaders from commit `9540fd7`, excluding the game
entry point. Compare the medians of alternating runs on the same machine.

For an interactive check, open **Debug ? Lighting** with the cursor released
(Tab). Place three lamps from the creative inventory (E) near a white wall.
Switch between Night, Noon, RGB only and Sky only. In RGB only the colors
should stay unchanged while time advances. Remove a lamp and verify that
the other two still illuminate the wall.
