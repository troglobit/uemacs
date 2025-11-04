/*
 * Name:	MicroEMACS
 *		X11 spawn CLI; stop if C shell.
 * Version:	30
 *
 * Spawn a shell for the X11 port. This handles job control
 * for shells that support it (C shell, bash). For X11, we
 * need to temporarily close the X11 display while the shell
 * is running.
 */
#include	"def.h"

#include	<signal.h>
#include	<sys/types.h>
#include	<sys/wait.h>

char	*shellp	= NULL;			/* Saved "SHELL" name.		*/

extern	char	*getenv();

/*
 * This code does one of 2 different things,
 * depending on what version of the shell you are using.
 * If you are using the C shell, which implies that you
 * are using job control, then MicroEMACS moves the cursor
 * to a nice place and sends itself a stop signal.
 * If you are using the Bourne shell it runs a subshell
 * using fork/exec. Bound to "C-C", and used as a
 * subcommand by "C-Z".
 *
 * For X11, we need to handle the display specially.
 */
spawncli(f, n, k)
{
	register int	pid;
	register int	wpid;
	register void	(*oqsig)();
	register void	(*oisig)();
	int		status;

	if (shellp == NULL) {
		shellp = getenv("SHELL");
		if (shellp == NULL)
			shellp = getenv("shell");
		if (shellp == NULL)
			shellp = "/bin/sh";	/* Safer.		*/
	}

	ttcolor(CTEXT);
	ttnowindow();

	/* For C shell, position cursor nicely */
	if (strcmp(shellp, "/bin/csh") == 0) {
		if (epresf != FALSE) {
			ttmove(nrow-1, 0);
			tteeol();
			epresf = FALSE;
		}				/* Csh types a "\n"	*/
		ttmove(nrow-2, 0);		/* before "Stopped".	*/
	} else {
		ttmove(nrow-1, 0);
		if (epresf != FALSE) {
			tteeol();
			epresf = FALSE;
		}
	}

	ttflush();
	ttclose();			/* Close X11 display */

	/* For C shell with job control */
	if (strcmp(shellp, "/bin/csh") == 0) {
		kill(0, SIGTSTP);
	}
	/* For Bourne shell and others */
	else {
		oqsig = signal(SIGQUIT, SIG_IGN);
		oisig = signal(SIGINT,  SIG_IGN);

		if ((pid=fork()) < 0) {
			signal(SIGQUIT, oqsig);
			signal(SIGINT,  oisig);
			eprintf("Failed to create process");
			ttopen();	/* Reopen X11 display */
			return (FALSE);
		}

		if (pid == 0) {
			/* Child process */
			execl(shellp, "sh", "-i", NULL);
			_exit(0);		/* Should do better!	*/
		}

		/* Parent process - wait for child */
		while ((wpid=wait(&status))>=0 && wpid!=pid)
			;

		signal(SIGQUIT, oqsig);
		signal(SIGINT,  oisig);
	}

	sgarbf = TRUE;			/* Force repaint.	*/
	ttopen();			/* Reopen X11 display */

	return (TRUE);
}
