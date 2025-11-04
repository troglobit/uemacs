/*
 * Name:	MicroEMACS
 *		X11 terminal header file.
 * Version:	30
 *
 * This file contains the terminal definitions for an X11 window.
 * The X11 port uses a fixed-width font and renders text directly
 * to an X window, providing a native GUI experience.
 */

/*
 * Define some maximums.
 * NROW and NCOL are the maximum screen size that we can handle.
 * The actual size is determined at runtime based on the window size
 * and font metrics.
 */
#define	NROW	64			/* Maximum number of rows.	*/
#define	NCOL	132			/* Maximum number of columns.	*/
