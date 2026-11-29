/*
**  test_scan.c - differential test of tpuscan.c ($SCAN_FAO, X.00-15) against the sscanf/fscanf/strtol code of tpu.c that it
**  replaced (copied verbatim below).  For each site: (a) legitimate inputs - what the terminal, the editor's own journal and key
**  names, and a user typing a number produce - must give the same result; (b) hostile inputs must be refused cleanly (nothing
**  written on a refusal, no read past the length); every input the old code took and the new one refuses is counted and listed
**  as "intended".  Tests are exempt from the logging rule: printf is used.
*/
#define	_GNU_SOURCE
#include	<stdio.h>
#include	<stdlib.h>
#include	<string.h>
#include	<stdint.h>
#include	<limits.h>
#include	<errno.h>

#include	"utility_routines.h"
#include	"starlet.h"
#include	"tpuscan.h"

static int	s_fail, s_same, s_both_no, s_intended, s_total;
static int	s_verbose;

#define	FAIL(...)	do { printf("FAIL: " __VA_ARGS__); printf("\n"); s_fail++; } while (0)
#define	NOTE(...)	do { s_intended++; if ( s_verbose ) { printf("intended: " __VA_ARGS__); printf("\n"); } } while (0)

/* A copy of the text in a buffer with NO NUL behind it and a poisoned page edge: a read past the length would show under ASAN */
static char *s_exact (const char *a_s, size_t a_len)
{
char *l_p = malloc(a_len ? a_len : 1);

	if ( a_len )
		memcpy(l_p, a_s, a_len);
	return	l_p;
}

/* ===================== site 1, 2: the cursor position report ===================== */
static int s_old_cpr (const char *a_nulstr, int *a_r, int *a_c)
{
int	l_r = -7, l_c = -7;

	/* tpu.c: l_seq[1] == '[' && l_c == 'R', then sscanf(l_seq + 2, "%d;%dR", ...) == 2 */
	if ( sscanf(a_nulstr + 2, "%d;%dR", &l_r, &l_c) == 2 )
		{ *a_r = l_r; *a_c = l_c; return 1; }
	return	0;
}

static void s_cpr (const char *a_s, size_t a_len, int a_legit)
{
char	l_nul[1100];
int	l_or = 0, l_oc = 0, l_nr = 0x5555, l_nc = 0x5555, l_ok, l_nk;
size_t	l_pos = 99999;
char	*l_e = s_exact(a_s, a_len);

	memcpy(l_nul, a_s, a_len); l_nul[a_len] = 0;
	s_total++;
	l_ok = s_old_cpr(l_nul, &l_or, &l_oc);
	l_nk = 1 & tpu$scan_cpr(l_e, a_len, &l_nr, &l_nc, &l_pos);

	if ( !l_nk && (l_nr != 0x5555 || l_nc != 0x5555) )
		FAIL("cpr \"%.30s\": written on a refusal", l_nul + 1);
	if ( !l_nk && l_pos > a_len )
		FAIL("cpr \"%.30s\": position beyond the input", l_nul + 1);
	if ( l_ok && l_nk && l_or == l_nr && l_oc == l_nc )	s_same++;
	else if ( !l_ok && !l_nk )				s_both_no++;
	else if ( l_ok && !l_nk )
		{
		if ( a_legit )	FAIL("cpr legitimate \"%.30s\" refused", l_nul + 1);
		else		NOTE("cpr old took \"%.30s\" as %d;%d, new refuses it", l_nul + 1, l_or, l_oc);
		}
	else	FAIL("cpr \"%.30s\": old %d (%d;%d) new %d (%d;%d)", l_nul + 1, l_ok, l_or, l_oc, l_nk, l_nr, l_nc);
	free(l_e);
}

/* ===================== site 3: the journal ===================== */
static int s_old_jnl (const char *a_buf, size_t a_len, int *a_keys, int a_cap)
{
FILE	*l_f = fmemopen((void *) a_buf, a_len ? a_len : 1, "r");
int	l_k, l_n = 0;

	if ( !a_len ) { fclose(l_f); return 0; }
	while ( fscanf(l_f, "%d", &l_k) == 1 && l_n < a_cap )		/* tpu.c s_journal_load() */
		a_keys[l_n++] = l_k;
	fclose(l_f);
	return	l_n;
}

static int s_new_jnl (const char *a_buf, size_t a_len, int *a_keys, int a_cap, size_t *a_stop)
{
size_t	l_pos = 0;
int	l_k, l_n = 0;
char	*l_e = s_exact(a_buf, a_len);

	while ( l_n < a_cap && (1 & tpu$scan_jnl(l_e, a_len, &l_pos, &l_k)) )
		a_keys[l_n++] = l_k;
	*a_stop = l_pos;
	free(l_e);
	return	l_n;
}

static void s_jnl (const char *a_s, size_t a_len, int a_legit, const char *a_why)
{
static int l_ok[400000], l_nk[400000];
size_t	l_stop;
int	l_on = s_old_jnl(a_s, a_len, l_ok, 400000), l_nn = s_new_jnl(a_s, a_len, l_nk, 400000, &l_stop);

	s_total++;
	if ( l_stop > a_len )
		FAIL("jnl %s: stop beyond the input", a_why);
	if ( l_on == l_nn && !memcmp(l_ok, l_nk, l_on * sizeof(int)) )	s_same++;
	else if ( a_legit )
		FAIL("jnl %s: legitimate, old %d keys, new %d keys", a_why, l_on, l_nn);
	else
		{
		/* the new journal is the clean head of the old one: never a key the old code did not read */
		if ( l_nn > l_on || memcmp(l_ok, l_nk, l_nn * sizeof(int)) )
			FAIL("jnl %s: new has keys the old one has not (%d vs %d)", a_why, l_nn, l_on);
		else
			NOTE("jnl %s: old read %d keys, new reads %d and stops", a_why, l_on, l_nn);
		}
}

/* ===================== site 4: "#hex" ===================== */
static int s_old_hex (const char *a_nulstr, int *a_c)
{
char	*l_end;
int	l_c;

	l_c = strtol(a_nulstr + 1, &l_end, 16);			/* tpu.c s_key_parse(): l_c is an int there, the long is truncated */

	if ( *l_end || l_c < 0 )
		return	0;
	*a_c = l_c;
	return	1;
}

static void s_hex (const char *a_s, size_t a_len, int a_legit)
{
char	l_nul[1100];
int	l_oc = 0, l_nc = 0x5555, l_ok, l_nk;
char	*l_e = s_exact(a_s, a_len);
size_t	l_pos = 99999;

	memcpy(l_nul, a_s, a_len); l_nul[a_len] = 0;
	s_total++;
	l_ok = s_old_hex(l_nul, &l_oc);
	l_nk = 1 & tpu$scan_keyhex(l_e, a_len, &l_nc, &l_pos);
	if ( !l_nk && l_nc != 0x5555 )	FAIL("hex \"%.30s\": written on a refusal", l_nul);
	if ( !l_nk && l_pos > a_len )	FAIL("hex \"%.30s\": position beyond the input", l_nul);
	if ( l_ok && l_nk && l_oc == l_nc )	s_same++;
	else if ( !l_ok && !l_nk )		s_both_no++;
	else if ( l_ok && !l_nk )
		{
		if ( a_legit )	FAIL("hex legitimate \"%.30s\" refused", l_nul);
		else		NOTE("hex old took \"%.30s\" as 0x%x, new refuses it", l_nul, l_oc);
		}
	else	FAIL("hex \"%.30s\": old %d new %d (%x/%x)", l_nul, l_ok, l_nk, l_oc, l_nc);
	free(l_e);
}

/* ===================== sites 5, 6: GOTO LINE and REPEAT ===================== */
#define	NLINES	100
static int s_old_line (const char *a_nulstr, unsigned *a_cur)
{
long	l_n;

	if ( (l_n = strtol(a_nulstr, NULL, 10)) < 1 )		/* tpu.c s_cmd_line() */
		return	0;
	*a_cur = (unsigned) $MIN((unsigned) l_n, (unsigned) NLINES) - 1u;	/* $MIN casts to int: a number of 2**31 or more goes negative */
	return	1;
}
static int s_old_rep (const char *a_nulstr, long *a_n)
{
long	l_n;

	if ( (l_n = strtol(a_nulstr, NULL, 10)) < 1 || l_n > 65536 / 2 )	/* tpu.c s_cmd_repeat() */
		return	0;
	*a_n = l_n;
	return	1;
}

static void s_cnt (const char *a_s, size_t a_len, int a_legit)
{
char	l_nul[1100];
unsigned l_oc = 0;
long	l_orep = 0;
uint64_t l_nl = 77, l_nr = 77;
int	l_ol, l_nl_ok, l_or, l_nr_ok;
char	*l_e = s_exact(a_s, a_len);
size_t	l_pos = 99999;

	memcpy(l_nul, a_s, a_len); l_nul[a_len] = 0;

	/* GOTO LINE */
	s_total++;
	l_ol = s_old_line(l_nul, &l_oc);
	l_nl_ok = 1 & tpu$scan_count(l_e, a_len, 1, UINT64_MAX, &l_nl, &l_pos);
	if ( !l_nl_ok && l_nl != 77 )	FAIL("line \"%.30s\": written on a refusal", l_nul);
	if ( !l_nl_ok && l_pos > a_len )	FAIL("line \"%.30s\": position beyond the input", l_nul);
	if ( l_ol && l_nl_ok && l_oc == ((l_nl < NLINES ? (unsigned) l_nl : (unsigned) NLINES) - 1u) )	s_same++;
	else if ( !l_ol && !l_nl_ok )	s_both_no++;
	else if ( l_ol && !l_nl_ok )
		{
		if ( a_legit )	FAIL("line legitimate \"%.30s\" refused", l_nul);
		else		NOTE("line old took \"%.30s\" (line %u), new refuses it", l_nul, l_oc + 1);
		}
	else if ( l_ol && l_nl_ok )	/* both take it, the line differs: the old wrap of a number of 2**32 or more */
		{
		if ( l_nl >= 2147483648ULL )	NOTE("line \"%.30s\": was line %u (a number of 2**31 or more went negative or wrapped), is the last line", l_nul, l_oc + 1);
		else	FAIL("line \"%.30s\": old line %u new %llu", l_nul, l_oc + 1, (unsigned long long) l_nl);
		}
	else	FAIL("line \"%.30s\": old refused, new takes %llu", l_nul, (unsigned long long) l_nl);

	/* REPEAT */
	s_total++;
	l_or = s_old_rep(l_nul, &l_orep);
	l_nr_ok = 1 & tpu$scan_count(l_e, a_len, 1, 65536 / 2, &l_nr, NULL);
	if ( !l_nr_ok && l_nr != 77 )	FAIL("repeat \"%.30s\": written on a refusal", l_nul);
	if ( l_or && l_nr_ok && (uint64_t) l_orep == l_nr )	s_same++;
	else if ( !l_or && !l_nr_ok )	s_both_no++;
	else if ( l_or && !l_nr_ok )
		{
		if ( a_legit )	FAIL("repeat legitimate \"%.30s\" refused", l_nul);
		else		NOTE("repeat old took \"%.30s\" as %ld, new refuses it", l_nul, l_orep);
		}
	else	FAIL("repeat \"%.30s\": old %d/%ld new %d/%llu", l_nul, l_or, l_orep, l_nr_ok, (unsigned long long) l_nr);
	free(l_e);
}

#define	ESC	"\033"
int main (int a_argc, char **a_argv)
{
char	l_b[1024];
int	l_n;

	s_verbose = a_argc > 1;

	/* ---- CPR: legitimate ---- */
	{
	static const char *l_leg[] = { ESC "[24;80R", ESC "[1;1R", ESC "[999;999R", ESC "[65535;65535R", ESC "[50;200R", ESC "[9;9R", ESC "[10;10R",
		ESC "[1;2R", ESC "[1;5R", ESC "[1;3R", ESC "[1;6R", ESC "[4;132R", ESC "[012;080R", NULL };
	static const char *l_bad[] = { ESC "[24;80", ESC "[;80R", ESC "[24;R", ESC "[24R", ESC "[-1;5R", ESC "[0;0R", ESC "[0;80R", ESC "[ 24;80R", ESC "[24 ;80R",
		ESC "[24; 80R", ESC "[+24;80R", ESC "[24;80RR", ESC "[24;80;1R", ESC "[?24;80R", ESC "[99999999999;1R", ESC "[1;99999999999R", ESC "[65536;1R",
		ESC "[24;80r", ESC "[24:80R", ESC "[24,80R", ESC "[0x18;80R", ESC "[24;80 R", ESC "[24;80R ", ESC "[", ESC "[R", ESC "[;R", ESC "[;", ESC "[1",
		ESC "[24;80\nR", ESC "[\xd9\xa4;80R", ESC "O24;80R", NULL };
	for ( int i = 0; l_leg[i]; i++ ) s_cpr(l_leg[i], strlen(l_leg[i]), 1);
	for ( int i = 0; l_bad[i]; i++ ) s_cpr(l_bad[i], strlen(l_bad[i]), 0);
	s_cpr(ESC "[24;80R" "\0" "9", 10, 0);			/* an embedded NUL after the R */
	s_cpr(ESC "[24;8\0" "0R", 9, 0);				/* an embedded NUL inside */
	s_cpr(ESC "[24;80R", 7, 0);					/* cut by the length: no R */
	/* every size a terminal can be */
	for ( int r = 1; r <= 300; r++ ) for ( int c = 1; c <= 300; c += 7 ) { l_n = snprintf(l_b, sizeof(l_b), ESC "[%d;%dR", r, c); s_cpr(l_b, l_n, 1); }
	}

	/* ---- journal ---- */
	{
	char	*l_j = malloc(4 << 20); size_t l_jl = 0;
	#define	J(s)	s_jnl(s, sizeof(s) - 1, 1, #s)
	#define	H(s)	s_jnl(s, sizeof(s) - 1, 0, #s)
	J("");
	J("65\n");
	J("65\n66\n67\n");
	J("65\r\n66\r\n");
	J("65\n66");				/* a last line without a line end */
	J("0\n");
	J("-1\n");
	J("2147483647\n-2147483648\n");
	J("131072\n131073\n65537\n65600\n");	/* GOLD flag, special keys */
	J("27\n91\n65\n");
	J("1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n");
	H("65\n\n66\n");			/* an empty line: the old one skipped it */
	H("\n");
	H("\n\n65\n");
	H(" 65\n");
	H("65 66\n");				/* two on a line */
	H("65\t66\n");
	H("65\n66\n67x\n68\n");
	H("65\n66\nabc\n67\n");
	H("+65\n");
	H("0x41\n");
	H("65 \n");
	H("65\n66\n6"); 			/* torn by a crash: a key that is not the one written - not detectable either way */
	H("99999999999\n");
	H("2147483648\n");
	H("-2147483649\n");
	H("65\n66\n\0" "67\n");
	H("65\r66\r");
	H("\xff\xfe\n");
	H("--5\n");
	H("5-\n");
	H("1.5\n");
	/* a long journal: 100,000 keys of the editor's own producer */
	for ( int i = 0; i < 100000; i++ ) l_jl += sprintf(l_j + l_jl, "%d\n", (i * 7919) % 200000);
	s_jnl(l_j, l_jl, 1, "100000 keys");
	l_jl += sprintf(l_j + l_jl, "bad\n12\n");
	s_jnl(l_j, l_jl, 0, "100000 keys and a bad line");
	free(l_j);
	}

	/* ---- #hex ---- */
	{
	static const char *l_leg[] = { "#0", "#1b", "#7f", "#100", "#FF", "#ff", "#10000", "#1ffff", "#00041", "#e9", "#2603", "#1F600", "#a", "#A", "#F", NULL };
	static const char *l_bad[] = { "#0x1b", "#-1", "#+1b", "#zz", "#", "# 1", "# 1b", "#1b ", "#20000", "#ffffffff", "#ffffffffff", "#7fffffffffffffff",
		"#8000000000000000", "#ffffffffffffffffff", "#1g", "#g1", "#1_", "#1.5", "#\t1", "##1", "#0X1b", "#1b\n", "#\xd9\xa1", "#-0", "#+0", "#20001", NULL };
	for ( int i = 0; l_leg[i]; i++ ) s_hex(l_leg[i], strlen(l_leg[i]), 1);
	for ( int i = 0; l_bad[i]; i++ ) s_hex(l_bad[i], strlen(l_bad[i]), 0);
	s_hex("#1b\0" "7", 5, 0);
	s_hex("#1b", 2, 0);
	for ( int v = 0; v <= 0x1ffff; v += 13 ) { l_n = snprintf(l_b, sizeof(l_b), "#%x", v); s_hex(l_b, l_n, 1); }
	for ( int v = 0; v <= 0xff; v++ ) { l_n = snprintf(l_b, sizeof(l_b), "#%X", v); s_hex(l_b, l_n, 1); }
	memset(l_b, 'f', 300); l_b[0] = '#'; s_hex(l_b, 300, 0);
	memset(l_b, '0', 300); l_b[0] = '#'; s_hex(l_b, 300, 1); /* 299 zeros: a value of 0 */
	}

	/* ---- GOTO LINE / REPEAT numbers ---- */
	{
	static const char *l_leg[] = { "1", "2", "9", "10", "99", "100", "101", "1000", "32767", "32768", "32769", "65536", "65537", "007", "0001", " 12", "12 ", "  12  ",
		"\t12", "12\t", "2147483647", "2147483648", "4294967295", "9223372036854775807", "9223372036854775808", "18446744073709551615", NULL };
	static const char *l_bad[] = { "", " ", "0", "00", "-1", "-0", "+5", "+0", "5x", "x5", "abc", "5 6", "5,6", "5.0", "5e1", "0x10", "0X10", "1 2", "- 5", "5-", "5\n", "5\r",
		"4294967296", "4294967297", "8589934593", "18446744073709551616", "99999999999999999999999999", "\xd9\xa3", "\xc2\xa0" "5", NULL };
	for ( int i = 0; l_leg[i]; i++ ) s_cnt(l_leg[i], strlen(l_leg[i]), 1);
	for ( int i = 0; l_bad[i]; i++ ) s_cnt(l_bad[i], strlen(l_bad[i]), 0);
	s_cnt("5\0" "7", 3, 0);
	s_cnt("57", 1, 0);
	for ( int v = 0; v <= 70000; v++ ) { l_n = snprintf(l_b, sizeof(l_b), "%d", v); s_cnt(l_b, l_n, 1); }
	memset(l_b, '1', 500); s_cnt(l_b, 500, 0);
	memset(l_b, '0', 500); s_cnt(l_b, 500, 0);
	memset(l_b, ' ', 500); s_cnt(l_b, 500, 0);
	}

	printf("tpuscan: %d cases, %d identical, %d refused by both, %d intended differences, %d FAILURES\n", s_total, s_same, s_both_no, s_intended, s_fail);
	return	s_fail ? 1 : 0;
}
