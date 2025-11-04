/*
 * Name:	MicroEMACS
 * 		X11 keyboard driver
 * Version:	30
 *
 * Keyboard handling for X11 port. Since X11 handles
 * keyboard input through events (in ttyio.c), this file
 * provides simpler keyboard-related functions.
 */
#include	"def.h"

/*
 * Names for the keys with basic keycode
 * between KFIRST and KLAST (inclusive). This is used by
 * the key name routine in "kbd.c". For X11, we have a
 * minimal set since most special keys are translated in
 * the event handler.
 */
char	*keystrings[] = {
	NULL,		"Up",		"Down",		"Left",
	"Right",	"Find",		"Insert",	"Remove",
	"Select",	"Previous",	"Next",		"F4",
	"F6",		"F7",		"F8",		"F9",
	"F10",		"F11",		"F12",		"F13",
	"F14",		"Help",		"Do",		"F17",
	"F18",		"F19",		"F20",		"PF1",
	"PF2",		"PF3",		"PF4",		NULL
};

/*
 * Read in a key. For X11, this is a simple pass-through
 * to ttgetc(), which handles all the X11 event processing
 * and key translation. The ttgetc() function in ttyio.c
 * does all the work of translating X11 KeyPress events
 * into MicroEMACS key codes.
 */
getkbd()
{
	return ttgetc();
}

/*
 * Terminal specific keymap initialization.
 * For X11, we set up some reasonable bindings for
 * common keys. Arrow keys and Page Up/Down are already
 * translated in the ttgetc() event handler.
 */
ttykeymapinit()
{
	/* Most key translation is done in ttgetc() in ttyio.c */
	/* We could add additional key bindings here if needed */
}
