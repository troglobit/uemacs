/*
 * Name:	MicroEMACS
 *		X11 system header file.
 * Version:	30
 *
 * This file contains system-specific definitions for X11.
 * The X11 port runs on Unix-like systems with X11 libraries.
 */
#define	PCC	0			/* "[]" will work.		*/
#define	KBLOCK	8192			/* Kill buffer chunk size.	*/
#define	GOOD	0			/* Good exit status.		*/

/*
 * For "(void)" casts - not needed on modern C
 */
/* typedef int void; */

/*
 * Macros used by the buffer name making code.
 * Start at the end of the file name, scan to the left
 * until BDC1 is reached. The buffer name starts just to
 * the right of that location, and stops at end of string.
 * Unix-style path separator.
 */
#define	BDC1	'/'			/* Buffer name delimiter.	*/
