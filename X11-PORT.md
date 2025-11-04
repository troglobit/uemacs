# MicroEMACS X11 Port

This directory contains a native X11 port of MicroEMACS v30, which displays the editor in an X11 window instead of requiring a terminal emulator.

## Features

- **Native X11 window** - Runs in its own window with window manager integration
- **Fast rendering** - Direct pixel drawing for text display
- **Hardware scrolling** - Uses `XCopyArea` for efficient line insertion/deletion
- **Color support** - Normal and reverse video for mode lines
- **Window resizing** - Automatically adjusts to window size changes
- **Keyboard support** - Full keyboard including arrow keys, Page Up/Down, Home/End
- **Traditional MicroEMACS** - All original editing commands work unchanged

## Requirements

- X11 development libraries (`libX11`)
- C compiler (gcc or clang)
- Unix-like operating system (Linux, BSD, etc.)

### Installing Dependencies

**Debian/Ubuntu:**
```bash
sudo apt-get install libx11-dev build-essential
```

**Fedora/RHEL:**
```bash
sudo dnf install libX11-devel gcc make
```

**Arch Linux:**
```bash
sudo pacman -S libx11 base-devel
```

**macOS with XQuartz:**
```bash
brew install libx11
```

## Building

```bash
make -f Makefile.x11
```

This will compile all source files and produce the `uemacs-x11` executable.

## Running

```bash
./uemacs-x11 [filename]
```

The editor will open in a new X11 window. You can optionally specify a filename to edit.

### Key Bindings

The X11 port maps some special keys to traditional Emacs commands:

- **Arrow Keys:**
  - Up → C-P (previous line)
  - Down → C-N (next line)
  - Left → C-B (backward char)
  - Right → C-F (forward char)
- **Home** → C-A (beginning of line)
- **End** → C-E (end of line)
- **Page Up** → M-V (scroll down)
- **Page Down** → C-V (scroll up)
- **Backspace/Delete** → DEL (delete backward)

All traditional Emacs key bindings work as expected:
- **C-X C-C** - Exit
- **C-X C-F** - Find file
- **C-X C-S** - Save file
- **C-X C-W** - Write file
- **C-G** - Cancel command
- **C-K** - Kill line
- **C-Y** - Yank (paste)
- **C-S** - Search forward
- **C-R** - Search backward
- **M-X** - Extended command

## Architecture

The X11 port is structured as follows:

```
src/
├── tty/x11/
│   ├── ttydef.h     - Terminal size definitions (NROW, NCOL)
│   └── tty.c        - X11 display driver (drawing, colors, scrolling)
└── sys/x11/
    ├── sysdef.h     - System definitions (paths, buffer sizes)
    ├── ttyio.c      - X11 event loop and keyboard handling
    ├── fileio.c     - File I/O (standard Unix)
    └── spawn.c      - Shell spawning (C-C command)
```

### Display Functions (tty.c)

- `ttinit()` - Initialize display
- `tttidy()` - Clean up display
- `ttmove(row, col)` - Move cursor position
- `ttputc(c)` - Draw character at current position
- `tteeol()` - Erase to end of line
- `tteeop()` - Erase to end of page
- `ttbeep()` - Visual/audio bell
- `ttcolor(color)` - Set drawing color (normal/reverse)
- `ttinsl()` - Insert lines (scroll down)
- `ttdell()` - Delete lines (scroll up)

### Event Functions (ttyio.c)

- `ttopen()` - Open X11 display, create window
- `ttclose()` - Close X11 display
- `ttgetc()` - Get keyboard input (processes X events)
- `ttflush()` - Flush drawing commands to display

## Customization

### Changing Window Size

Edit `src/tty/x11/ttyio.c` and modify these lines in `ttopen()`:

```c
/* Set initial size - 80x24 is traditional */
nrow = 24;
ncol = 80;
```

### Changing Font

Edit `src/tty/x11/ttyio.c` and modify this line in `ttopen()`:

```c
const char *font_name = "fixed";
```

You can use any X11 fixed-width font. Examples:
- `"fixed"` - Default fixed font
- `"-misc-fixed-medium-r-normal--15-140-75-75-c-90-iso8859-1"` - Larger fixed font
- `"-*-courier-medium-r-*-*-14-*-*-*-*-*-*-*"` - Courier 14pt
- `"9x15"` - 9x15 pixel font

Use `xlsfonts` to list available fonts on your system.

### Changing Colors

Edit `src/tty/x11/ttyio.c` and modify the color allocation in `ttopen()`:

```c
/* Allocate colors */
x11_bg_pixel = BlackPixel(x11_display, x11_screen);
x11_fg_pixel = WhitePixel(x11_display, x11_screen);
```

You can use `XAllocNamedColor()` for specific colors:

```c
XColor color, exact;
XAllocNamedColor(x11_display, x11_colormap, "green", &color, &exact);
x11_fg_pixel = color.pixel;
```

## Enhancements and Future Work

Possible enhancements for the X11 port:

1. **Mouse support** - Click to position cursor, drag to select
2. **Scrollbar** - Visual scrollbar for long files
3. **Multiple windows** - Use X11 subwindows for editor splits
4. **Clipboard integration** - X11 selection for copy/paste
5. **True color** - Extend beyond 2-color (syntax highlighting)
6. **Font selection** - Runtime font chooser
7. **Double buffering** - Eliminate flicker with off-screen pixmap
8. **Smooth scrolling** - Pixel-based scrolling instead of line-based

## Troubleshooting

**Problem:** `Cannot open X display`
- **Solution:** Make sure X11 is running and `$DISPLAY` is set correctly
  ```bash
  echo $DISPLAY
  # Should show something like ":0" or "localhost:10.0"
  ```

**Problem:** Font loading fails
- **Solution:** Try a different font name, or use `xlsfonts | grep fixed` to find available fonts

**Problem:** Window doesn't appear
- **Solution:** Check X11 permissions with `xhost` or `xauth`

**Problem:** Keyboard input doesn't work
- **Solution:** Make sure the X11 window has focus (click on it)

## Credits

Original MicroEMACS v30 by Dave Conroy (1986)
X11 port implementation (2025)

This port maintains the K&R C style of the original codebase while adding modern X11 support.
