/*
**++
**
**  FACILITY:  TPU - a lightweight text editor in the spirit of DEC TPU/EVE
**
**  MODULE:    tpuscan.h
**
**  ABSTRACT:  The text the editor reads from the outside - the terminal's cursor position report, a journal
**	line, the name of a key, a number typed at a prompt - scanned by $SCAN_FAO of StarLet 1.9.1.  The ident
**	is taken from tpu.c, the head module of the project.
**
**  AUTHORS:   StarLet Squad and Ruslan R. Laishev (AKA: BadAss SysMan)
**
**  CREATION DATE:  29-NOV-2026
**
**  MODIFICATION HISTORY:
**
**	29-NOV-2026	RRL	X.00-15 : Initial revision.
**
**--
*/
#ifndef	__TPUSCAN_H__
#define	__TPUSCAN_H__	1

#include	<stddef.h>
#include	<stdint.h>

/*  Every routine returns a condition value of $SCAN_FAO (low bit set - success) and, in *a_pos, the offset where the scan stopped; a_pos may be NULL.  An output is written on success only.  */

int	tpu$scan_cpr	(const char *a_seq, size_t a_len, int *a_rows, int *a_cols, size_t *a_pos);
int	tpu$scan_jnl	(const char *a_buf, size_t a_len, size_t *a_pos, int *a_key);
int	tpu$scan_keyhex	(const char *a_txt, size_t a_len, int *a_code, size_t *a_pos);
int	tpu$scan_count	(const char *a_txt, size_t a_len, uint64_t a_lo, uint64_t a_hi, uint64_t *a_val, size_t *a_pos);

#endif
