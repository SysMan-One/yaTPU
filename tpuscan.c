#define	__MODULE__	"TPUSCAN"
#define	__IDENT__	"X.00-15"
#define	__REV__		"0.15.0"

/*
**++
**
**  FACILITY:  TPU - a lightweight text editor in the spirit of DEC TPU/EVE
**
**  MODULE:    tpuscan.c
**
**  ABSTRACT:  The text the editor reads from the outside, scanned by $SCAN_FAO of StarLet 1.9.1: strict - no
**	blank, sign, "0x" or word is skipped or taken that the producer does not write, every number is range
**	checked, nothing may follow the last field.  It replaces sscanf(), fscanf() and strtol() of tpu.c.
**
**  AUTHORS:   StarLet Squad and Ruslan R. Laishev (AKA: BadAss SysMan)
**
**  CREATION DATE:  29-NOV-2026
**
**  MODIFICATION HISTORY:
**
**	29-NOV-2026	RRL	X.00-15 : Initial revision: the cursor position report (was sscanf "%d;%dR"), a line of
**				the journal (fscanf "%d"), the "#hex" name of a key (strtol base 16) and the numbers
**				of GOTO LINE and REPEAT (strtol base 10).
**
**--
*/

#include	"utility_routines.h"
#include	"starlet.h"

#include	"tpuscan.h"

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**	Scan a Cursor Position Report, ESC [ rows ; cols R, as it comes from the terminal: decimal numbers of 1 to
**	65535, nothing before the ESC [ and nothing after the R.
**
**  FORMAL PARAMETERS:
**
**	a_seq, a_len	the sequence, the ESC included; no NUL is needed
**	a_rows, a_cols	receive the numbers
**	a_pos		receives the offset where the scan stopped
**
**  RETURN VALUE:
**	A condition value of $SCAN_FAO.
**--
*/
int	tpu$scan_cpr	(
		const char	*a_seq,
		size_t		a_len,
		int		*a_rows,
		int		*a_cols,
		size_t		*a_pos
			)
{
uint32_t	l_rows, l_cols;
size_t		l_pos;
int		l_sts;

	l_sts = $SCAN_FAO("\033[!UL{1,65535};!UL{1,65535}R", a_seq, a_len, &l_pos, $U32(&l_rows), $U32(&l_cols));

	if ( a_pos )
		*a_pos	= l_pos;

	if ( 1 & l_sts )
		{
		*a_rows	= (int) l_rows;
		*a_cols	= (int) l_cols;
		}

	return	l_sts;
}

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**	Scan the next key of the journal: a decimal integer ("%d\n" of s_journal_put()), CR LF or LF at its end or the
**	end of the file.  Nothing else - no blank, no empty line.
**
**  FORMAL PARAMETERS:
**
**	a_buf, a_len	the journal, the whole of it
**	a_pos		in: where the key starts; out: where the next one does (where the scan stopped on a failure)
**	a_key		receives the key
**
**  RETURN VALUE:
**	A condition value of $SCAN_FAO; FAO$K_EOS - nothing is left (a_pos == a_len).
**--
*/
int	tpu$scan_jnl	(
		const char	*a_buf,
		size_t		a_len,
		size_t		*a_pos,
		int		*a_key
			)
{
int32_t	l_key;
size_t	l_pos;
int	l_sts;

	if ( *a_pos >= a_len )
		return	FAO$K_EOS;

	l_sts = $SCAN_FAO("!SL!/!+", a_buf + *a_pos, a_len - *a_pos, &l_pos, $S32(&l_key));
	*a_pos += l_pos;

	if ( 1 & l_sts )
		*a_key	= (int) l_key;

	return	l_sts;
}

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**	Scan the "#hex" name of a key (what s_key_name() writes for a key without a name): '#' and hexadecimal digits,
**	no "0x", no sign; the code is 0 to 1FFFF (below the GOLD flag).
**
**  FORMAL PARAMETERS:
**
**	a_txt, a_len	the name, the '#' included
**	a_code		receives the code
**	a_pos		receives the offset where the scan stopped
**
**  RETURN VALUE:
**	A condition value of $SCAN_FAO.
**--
*/
int	tpu$scan_keyhex	(
		const char	*a_txt,
		size_t		a_len,
		int		*a_code,
		size_t		*a_pos
			)
{
uint32_t	l_code;
size_t		l_pos;
int		l_sts;

	l_sts = $SCAN_FAO("#!XL{0,131071}", a_txt, a_len, &l_pos, $U32(&l_code));

	if ( a_pos )
		*a_pos	= l_pos;

	if ( 1 & l_sts )
		*a_code	= (int) l_code;

	return	l_sts;
}

/*
**++
**  FUNCTIONAL DESCRIPTION:
**
**	Scan a number typed at a prompt (GOTO LINE, REPEAT): decimal digits of a_lo..a_hi, blanks before and after
**	them allowed (the user types them), nothing else.
**
**  FORMAL PARAMETERS:
**
**	a_txt, a_len	the answer
**	a_lo, a_hi	the limits
**	a_val		receives the number
**	a_pos		receives the offset where the scan stopped
**
**  RETURN VALUE:
**	A condition value of $SCAN_FAO.
**--
*/
int	tpu$scan_count	(
		const char	*a_txt,
		size_t		a_len,
		uint64_t	a_lo,
		uint64_t	a_hi,
		uint64_t	*a_val,
		size_t		*a_pos
			)
{
uint64_t	l_val;
size_t		l_pos;
int		l_sts;

	l_sts = $SCAN_FAO("!0_!UQ{#,#}!0_", a_txt, a_len, &l_pos, a_lo, a_hi, $U64(&l_val));

	if ( a_pos )
		*a_pos	= l_pos;

	if ( 1 & l_sts )
		*a_val	= l_val;

	return	l_sts;
}
