/*
 * Name:	MicroEMACS
 *		X11 display driver
 * Version:	30
 *
 * The functions in this file handle display output to an X11 window.
 * Characters are drawn using XDrawImageString, which provides both
 * the foreground character and background fill in one operation.
 * This implementation uses direct drawing without double buffering
 * for simplicity, but could be enhanced with a pixmap backbuffer.
 */
#include	"def.h"
#include	<X11/Xlib.h>
#include	<X11/Xutil.h>

/* External X11 globals from ttyio.c */
extern Display		*x11_display;
extern Window		x11_window;
extern GC		x11_gc;
extern XFontStruct	*x11_font;
extern int		x11_char_width;
extern int		x11_char_height;
extern int		x11_screen;
extern unsigned long	x11_fg_pixel;
extern unsigned long	x11_bg_pixel;

/* Terminal state tracking */
extern	int	ttrow;			/* Physical cursor row.		*/
extern	int	ttcol;			/* Physical cursor column.	*/
extern	int	tttop;			/* Top of scroll region.	*/
extern	int	ttbot;			/* Bottom of scroll region.	*/
extern	int	tthue;			/* Current color.		*/

/* Display costs - X11 operations are generally fast */
int	tceeol	= 1;			/* Clear to end of line.	*/
int	tcinsl	= 3;			/* Insert line.			*/
int	tcdell	= 3;			/* Delete line.			*/

/*
 * Initialize the terminal.
 * For X11, most initialization is done in ttopen().
 * This function is called after the window is created.
 */
ttinit()
{
	/* Nothing special needed for X11 */
}

/*
 * Clean up the terminal.
 * For X11, most cleanup is done in ttclose().
 */
tttidy()
{
	/* Nothing special needed for X11 */
}

/*
 * Move the cursor to the specified row and column.
 * Since X11 doesn't have a hardware cursor, we just
 * track the position. The cursor will be drawn during
 * screen refresh.
 */
ttmove(row, col)
{
	ttrow = row;
	ttcol = col;
}

/*
 * Erase to end of line.
 * Fill the rest of the line with the background color.
 */
tteeol()
{
	int x, y, width, height;

	if (x11_display == NULL)
		return;

	x = ttcol * x11_char_width;
	y = ttrow * x11_char_height;
	width = (ncol - ttcol) * x11_char_width;
	height = x11_char_height;

	XFillRectangle(x11_display, x11_window, x11_gc, x, y, width, height);
}

/*
 * Erase to end of page.
 * Clear from current position to end of screen.
 */
tteeop()
{
	int x, y, width, height;

	if (x11_display == NULL)
		return;

	/* Clear rest of current line */
	tteeol();

	/* Clear remaining lines */
	if (ttrow + 1 < nrow) {
		x = 0;
		y = (ttrow + 1) * x11_char_height;
		width = ncol * x11_char_width;
		height = (nrow - ttrow - 1) * x11_char_height;

		XFillRectangle(x11_display, x11_window, x11_gc,
			       x, y, width, height);
	}
}

/*
 * Make a noise.
 * Use the X11 bell function.
 */
ttbeep()
{
	if (x11_display != NULL) {
		XBell(x11_display, 0);
		XFlush(x11_display);
	}
}

/*
 * Write a character to the display at the current position.
 * This is the core drawing function. Uses XDrawImageString
 * which draws both the character and its background.
 */
ttputc(c)
int c;
{
	char ch;
	int x, y;

	if (x11_display == NULL)
		return;

	ch = c & 0xFF;
	x = ttcol * x11_char_width;
	y = ttrow * x11_char_height + x11_font->ascent;

	/* XDrawImageString draws both character and background */
	XDrawImageString(x11_display, x11_window, x11_gc, x, y, &ch, 1);

	/* Advance cursor position */
	ttcol++;
}

/*
 * Set the current writing color.
 * For X11, we swap foreground and background colors
 * to implement reverse video for the mode line.
 */
ttcolor(color)
register int	color;
{
	if (x11_display == NULL)
		return;

	if (color != tthue) {
		if (color == CTEXT) {
			/* Normal video */
			XSetForeground(x11_display, x11_gc, x11_fg_pixel);
			XSetBackground(x11_display, x11_gc, x11_bg_pixel);
		} else if (color == CMODE) {
			/* Reverse video */
			XSetForeground(x11_display, x11_gc, x11_bg_pixel);
			XSetBackground(x11_display, x11_gc, x11_fg_pixel);
		}
		tthue = color;
	}
}

/*
 * Insert lines on the display.
 * This scrolls a region down by copying pixels.
 * The X11 XCopyArea function is used for fast scrolling.
 */
ttinsl(row, bot, nchunk)
int row, bot, nchunk;
{
	int src_y, dest_y, height, copy_height;
	int width;

	if (x11_display == NULL)
		return;

	if (row == bot) {
		/* Single line - just erase it */
		ttmove(row, 0);
		tteeol();
		return;
	}

	/* Scroll region down */
	width = ncol * x11_char_width;
	src_y = row * x11_char_height;
	dest_y = (row + nchunk) * x11_char_height;
	copy_height = (bot - row + 1 - nchunk) * x11_char_height;

	if (copy_height > 0) {
		XCopyArea(x11_display, x11_window, x11_window, x11_gc,
			  0, src_y, width, copy_height, 0, dest_y);
	}

	/* Clear the inserted lines */
	height = nchunk * x11_char_height;
	XFillRectangle(x11_display, x11_window, x11_gc,
		       0, src_y, width, height);

	XFlush(x11_display);
}

/*
 * Delete lines from the display.
 * This scrolls a region up by copying pixels.
 */
ttdell(row, bot, nchunk)
int row, bot, nchunk;
{
	int src_y, dest_y, height, copy_height;
	int width;

	if (x11_display == NULL)
		return;

	if (row == bot) {
		/* Single line - just erase it */
		ttmove(row, 0);
		tteeol();
		return;
	}

	/* Scroll region up */
	width = ncol * x11_char_width;
	src_y = (row + nchunk) * x11_char_height;
	dest_y = row * x11_char_height;
	copy_height = (bot - row + 1 - nchunk) * x11_char_height;

	if (copy_height > 0) {
		XCopyArea(x11_display, x11_window, x11_window, x11_gc,
			  0, src_y, width, copy_height, 0, dest_y);
	}

	/* Clear the bottom lines */
	height = nchunk * x11_char_height;
	XFillRectangle(x11_display, x11_window, x11_gc,
		       0, (bot - nchunk + 1) * x11_char_height,
		       width, height);

	XFlush(x11_display);
}

/*
 * Set scrolling window.
 * In X11, we don't use hardware scrolling regions,
 * so we just track the region boundaries for the
 * insert/delete line functions.
 */
ttwindow(top, bot)
{
	tttop = top;
	ttbot = bot;
}

/*
 * Reset to full screen scrolling.
 */
ttnowindow()
{
	tttop = HUGE;
	ttbot = HUGE;
}

/*
 * Resize the display.
 * For X11, resizing is handled by ConfigureNotify events
 * in the ttyio.c event loop. This function is called by
 * the editor to query/confirm the current size.
 * We don't need to do anything here since nrow and ncol
 * are already updated by the event handler.
 */
ttresize()
{
	/* Size is already updated by ConfigureNotify events */
}
