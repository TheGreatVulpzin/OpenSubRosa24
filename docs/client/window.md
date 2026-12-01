# Window modes, resolution scale and Master Server IP

These features are in the native client only (`SR_CLIENT_NATIVE`). The code that the gate checks does not change.

## Window modes

The options menu has three buttons: **Window**, **Fullscreen** and **Borderless Window**, and the list of resolutions.
Apply changes the window at once. No restart is needed.

| Mode | Window | Monitor | The game draws at |
| --- | --- | --- | --- |
| Window | the chosen size, with a border | no change | the chosen size |
| Fullscreen | the size of the desktop (SDL full screen) | keeps its mode | the chosen size, stretched |
| Borderless Window | the size of the desktop, no border (SDL desktop full screen) | keeps its mode | the chosen size, stretched |

The monitor never changes its mode. A resolution that is smaller than the desktop only makes the game draw fewer pixels.
`config.txt` keeps `fullscreen=` (0 or 1, as in the original game) and `screenwidth=` and `screenheight=`.
The new key `borderless=` says which full screen it is when `fullscreen=1`.

## Resolution scale

In a full screen mode the window is bigger than the frame. The game draws in the lower left corner of the back buffer.
Before each swap, `cl_window_swap` (`src/client/native/window_modes.c`) copies the frame to a renderbuffer and stretches it to the window.
The picture keeps its shape: 4 by 3 on a 16 by 9 monitor has black bars at the sides.
A chosen size that is bigger than the window becomes the largest size that fits and keeps its shape.
`checkmouse` maps a mouse position in the window to a position in the frame (`cl_window_mouse`).
When the driver has no `glBlitFramebuffer`, the game draws at the size of the window.

`system_libs.h` renames `SDL_GL_SwapWindow` to `cl_window_swap` in the native client. The smoke driver defines `SR_SMOKE_DRIVER` to keep the real name.

## Switches in config.txt

- `scale=1` (default): the stretch above. `scale=0`: the old way. Fullscreen changes the monitor to the chosen resolution, and the Borderless Window draws at the size of the desktop.
- `dpiaware=1` (default): the game asks Windows for real pixels on a desktop with display scaling (SDL hint `SDL_WINDOWS_DPI_AWARENESS`). `dpiaware=0` leaves it to Windows.
- Use them to find the cause of a slow frame on one PC: change one value, start the game, compare.
- `vsync=1`: the swap interval of the window (the default 0 is vsync off).
- `inset=1`: the Borderless Window is a window with no border and no SDL full screen, one pixel lower than the desktop. The driver then does not treat it as a full screen.
- `layered=1`: the window gets the layered style (full opacity) before the OpenGL context exists.
- The last three are tests for a PC where the capture of the game window shows an old frame (Snipping Tool, OBS, Parsec). The cause is the present path of the driver (NVIDIA: Vulkan/OpenGL present method). They are off by default and not proven to help.

## Capture tools show an old frame (NVIDIA)

On a PC with an NVIDIA card (seen on an RTX 3050, driver 621.24, Windows 11) the Snipping Tool and Print Screen show an old frame of the game,
OBS records one frozen frame (and the sound of the game can crackle), and Parsec lags. It happens in all three window modes.
PresentMon on that PC showed that 96 percent of the frames used `Hardware: Legacy Flip`: the driver sends the frame to the screen and Windows does not compose it.
The cause is the present path of the OpenGL driver, not the game window.

The fix for a player: in the NVIDIA Control Panel, Manage 3D settings, set "Vulkan/OpenGL present method" to "Prefer layered on DXGI Swapchain" (the name can change with the driver and the language).
The tester confirmed that this fixes the capture. The keys `vsync`, `inset` and `layered` are tests for a fix inside the game. They are off by default, and no test shows yet that they help.
Open: a fix that needs no driver setting. A present through a DirectX 11 swapchain (`WGL_NV_DX_interop2`) would force it, but it is a large change.

## Master Server IP

The options menu has a text field **Master Server IP**. `config.txt` saves it as `masterserverip=`.
The value is an IPv4 address or a name, with an optional port after a colon (`203.0.113.7:27590`).
An empty field keeps the old behavior: the game reads the address from the web page of the master server (`src/net/master.c`).
The default port is 27590. A value that is not valid is ignored.
Apply uses a new address at once. An empty field takes effect at the next start.

## Tests

- `windowmodes` (`docs/client/smoke.md`): each mode and size, the SDL flags, the window size, the frame size. The clicks after a stretched frame also test the mouse mapping.
- `masterip`: types an address in the field, applies it, checks the master server of the game, and checks the line in `config.txt`.
