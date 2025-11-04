/*
 * Name:	MicroEMACS
 *		X11 keyboard and event I/O
 * Version:	30
 *
 * The functions in this file handle X11 event processing,
 * keyboard input, and coordinate with the X11 display driver
 * to create and manage the X11 window.
 */
#include	"def.h"
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>
#include	<X11/keysym.h>

/* X11 globals - shared with tty.c */
Display		*x11_display = NULL;
Window		x11_window;
GC		x11_gc;
XFontStruct	*x11_font;
int		x11_char_width;
int		x11_char_height;
int		x11_screen;
Colormap	x11_colormap;
unsigned long	x11_fg_pixel;
unsigned long	x11_bg_pixel;

int		nrow;			/* Terminal size, rows.		*/
int		ncol;			/* Terminal size, columns.	*/

extern int	sgarbf;			/* Screen is garbage flag.	*/

/*
 * This function gets called once, to set up the X11 display.
 * Opens the display, creates the window, loads a font, and
 * maps the window to the screen.
 */
ttopen()
{
	XSizeHints	hints;
	XWMHints	wmhints;
	XEvent		event;
	const char	*font_name = "fixed";
	const char	*display_name = NULL;

	/* Open connection to X server */
	x11_display = XOpenDisplay(display_name);
	if (x11_display == NULL) {
		fprintf(stderr, "Cannot open X display\n");
		exit(1);
	}

	x11_screen = DefaultScreen(x11_display);
	x11_colormap = DefaultColormap(x11_display, x11_screen);

	/* Load font */
	x11_font = XLoadQueryFont(x11_display, font_name);
	if (x11_font == NULL) {
		fprintf(stderr, "Cannot load font '%s'\n", font_name);
		XCloseDisplay(x11_display);
		exit(1);
	}

	/* Calculate character dimensions */
	x11_char_width = x11_font->max_bounds.width;
	x11_char_height = x11_font->ascent + x11_font->descent;

	/* Set initial size - 80x24 is traditional */
	nrow = 24;
	ncol = 80;
	if (nrow > NROW) nrow = NROW;
	if (ncol > NCOL) ncol = NCOL;

	/* Allocate colors */
	x11_bg_pixel = BlackPixel(x11_display, x11_screen);
	x11_fg_pixel = WhitePixel(x11_display, x11_screen);

	/* Create window */
	x11_window = XCreateSimpleWindow(
		x11_display,
		RootWindow(x11_display, x11_screen),
		0, 0,					/* x, y */
		ncol * x11_char_width,			/* width */
		nrow * x11_char_height,			/* height */
		2,					/* border width */
		x11_fg_pixel,				/* border */
		x11_bg_pixel				/* background */
	);

	/* Set window properties */
	XStoreName(x11_display, x11_window, "MicroEMACS");

	/* Set size hints */
	hints.flags = PSize | PMinSize | PResizeInc;
	hints.width = ncol * x11_char_width;
	hints.height = nrow * x11_char_height;
	hints.min_width = 20 * x11_char_width;
	hints.min_height = 5 * x11_char_height;
	hints.width_inc = x11_char_width;
	hints.height_inc = x11_char_height;
	XSetWMNormalHints(x11_display, x11_window, &hints);

	/* Set WM hints */
	wmhints.flags = InputHint;
	wmhints.input = True;
	XSetWMHints(x11_display, x11_window, &wmhints);

	/* Create graphics context */
	x11_gc = XCreateGC(x11_display, x11_window, 0, NULL);
	XSetFont(x11_display, x11_gc, x11_font->fid);
	XSetForeground(x11_display, x11_gc, x11_fg_pixel);
	XSetBackground(x11_display, x11_gc, x11_bg_pixel);

	/* Select input events */
	XSelectInput(x11_display, x11_window,
		     ExposureMask | KeyPressMask | StructureNotifyMask);

	/* Map window to screen */
	XMapWindow(x11_display, x11_window);

	/* Wait for window to be mapped */
	do {
		XNextEvent(x11_display, &event);
	} while (event.type != Expose);

	/* Mark screen as needing refresh */
	sgarbf = TRUE;
}

/*
 * This function gets called just before we exit.
 * Closes the X11 display connection and frees resources.
 */
ttclose()
{
	if (x11_display != NULL) {
		XFreeGC(x11_display, x11_gc);
		XFreeFont(x11_display, x11_font);
		XDestroyWindow(x11_display, x11_window);
		XCloseDisplay(x11_display);
		x11_display = NULL;
	}
}

/*
 * Flush output to the X11 display.
 * This is called by the display code to ensure
 * all drawing commands are sent to the X server.
 */
ttflush()
{
	if (x11_display != NULL) {
		XFlush(x11_display);
	}
}

/*
 * Get a character from the keyboard.
 * This function processes X11 events and returns
 * keyboard characters. It handles Expose events for
 * screen refresh and ConfigureNotify for window resize.
 */
ttgetc()
{
	XEvent		event;
	char		buf[32];
	KeySym		keysym;
	int		len;
	int		c;

	for (;;) {
		XNextEvent(x11_display, &event);

		switch (event.type) {
		case KeyPress:
			/* Translate key to character */
			len = XLookupString(&event.xkey, buf, sizeof(buf),
					    &keysym, NULL);

			if (len > 0) {
				/* Regular ASCII character */
				c = buf[0] & 0xFF;

				/* Handle control characters */
				if (event.xkey.state & ControlMask) {
					if (c >= 'a' && c <= 'z')
						c = c - 'a' + 1;
					else if (c >= 'A' && c <= 'Z')
						c = c - 'A' + 1;
					else if (c == ' ')
						c = 0;
					return (KCTRL | c);
				}

				/* Handle meta (Alt) key */
				if (event.xkey.state & Mod1Mask) {
					return (KMETA | c);
				}

				return c;
			}

			/* Handle special keys */
			switch (keysym) {
			case XK_BackSpace:
			case XK_Delete:
				return 0x7F;		/* DEL */
			case XK_Return:
			case XK_KP_Enter:
				return 0x0D;		/* CR */
			case XK_Tab:
				return 0x09;		/* TAB */
			case XK_Escape:
				return 0x1B;		/* ESC */
			case XK_Up:
				return (KCTRL | 'P');	/* C-P */
			case XK_Down:
				return (KCTRL | 'N');	/* C-N */
			case XK_Left:
				return (KCTRL | 'B');	/* C-B */
			case XK_Right:
				return (KCTRL | 'F');	/* C-F */
			case XK_Home:
				return (KCTRL | 'A');	/* C-A */
			case XK_End:
				return (KCTRL | 'E');	/* C-E */
			case XK_Prior:	/* Page Up */
				return (KMETA | 'V');	/* M-V */
			case XK_Next:	/* Page Down */
				return (KCTRL | 'V');	/* C-V */
			}
			break;

		case Expose:
			/* Window needs refresh */
			if (event.xexpose.count == 0) {
				sgarbf = TRUE;
			}
			break;

		case ConfigureNotify:
			/* Window resized */
			if (event.xconfigure.width > 0 &&
			    event.xconfigure.height > 0) {
				int new_ncol = event.xconfigure.width / x11_char_width;
				int new_nrow = event.xconfigure.height / x11_char_height;

				/* Clamp to maximum size */
				if (new_ncol > NCOL) new_ncol = NCOL;
				if (new_nrow > NROW) new_nrow = NROW;
				if (new_ncol < 10) new_ncol = 10;
				if (new_nrow < 3) new_nrow = 3;

				/* Only update if size actually changed */
				if (new_ncol != ncol || new_nrow != nrow) {
					ncol = new_ncol;
					nrow = new_nrow;
					sgarbf = TRUE;
				}
			}
			break;
		}
	}
}

/* ttputc() is implemented in tty.c for X11 */
