Keyboard and mouse state supply player controls and camera motion.
The files cover input polling, item actions, movement and menu dispatch.

## Text input (native client)

`key_events.c` turns the text of the keyboard layout into key presses for the game. A US keyboard needs no help, but a layout such as the Brazilian ABNT2 writes "/" on an extra key or with AltGr, and the game read the key code only. The system sends a text event with the letters of the layout. The client gives those letters to `getinputletter` as key presses and drops the key press of the same key.

Shortcuts of a text field: Ctrl+C copies the selection, Ctrl+X cuts it, Ctrl+V pastes the clipboard (letters from space to tilde) and Ctrl+A selects all. AltGr is control with the right alt and is not a shortcut.

This code is only in the native client (`SR_CLIENT_NATIVE`). The verification targets keep the original path, so the gate still compares the same code. Test: `tools	est_text_input.bat` (SDL is a script of events, no window needed).
