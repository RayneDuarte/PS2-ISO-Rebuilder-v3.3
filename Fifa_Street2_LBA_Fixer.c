#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <string.h>
#include <stdint.h>
#include "build_iso.h"
#include "Refpack/refcodex.h"
#include "Fifa_Street2_LBA_Fixer.h"

#define TABLE_START 0x37D648
#define MAX_COMPSIZE 0x88C

#define GETWORD_LE(buf, v)\
do{\
	uint16_t a = (uint16_t)((buf[3] << 8) | (buf[2]));\
	v = (uint32_t)((a << 16) | ((buf[1] << 8) | buf[0]));\
}while(0)

#define WRITE_WORD_LE(buf, v)\
do{\
	buf[0] = v & 0xff;\
	buf[1] = (v & 0x0000ff00) >> 8;\
	buf[2] = (v & 0x00ff0000) >> 16;\
	buf[3] = (v & 0xff000000) >> 24;\
}while(0)

void FS2_Fix_LBA_Table(FILE *iso, FILELIST *FILES, int list_count, uint64_t elf_lba)
{
	rewind(iso);
	unsigned char comp_table[MAX_COMPSIZE];
	fseeko64(iso, elf_lba + TABLE_START, SEEK_SET);
	fread(comp_table, 1, MAX_COMPSIZE, iso);
	
	int usize = REF_size(comp_table);
	int zsize;
	unsigned char *dectable = malloc(usize);
	if (!dectable) return;
	
	int _usize = REF_decode(dectable, comp_table, &zsize);
	if (_usize != usize)
	{
		printf("The LBA Table inside the SLUS_213.69 is damaged\n");
		printf("The game will not work!\n");
		free(dectable);
		getch();
		return;
	}
	
	uint32_t table_entries;
	GETWORD_LE(dectable, table_entries);
	unsigned char *table = dectable + 0x720;

	for (int i = 0; i < table_entries; i++)
	{
		uint32_t name_off, dir_off;
		GETWORD_LE(table, name_off);
		table += 12;
		GETWORD_LE(table, dir_off);
		table -= 12;

		//get the directory
		char fullpath[50], *path;
		path = (char*)(dectable + dir_off);
		path += 8; //skips the "cdrom0:/" string
		char *fp = fullpath;
		while (*path)
			*fp++ = *path++;
	
		//get the filename and generate path + name
		char *name = (char*)(dectable + name_off);
		while (*name != ';' && *name != 0)
			*fp++ = *name++;
		*fp = 0;
	
		uint32_t lba = 0, filesize, j;
		for (j = 0; j < list_count; j++)
		{
			if (strstr(FILES[j].path, fullpath))
			{
				lba = FILES[j].lba;
				filesize = FILES[j].filesize;
				break;
			}
		}
		if (!lba)
		{
			printf("One filename or path at line %d is wrong!Table fix operation is aborted.\nThe game will not work\n", j + 1);
			free(dectable);
			getch();
			return;
		}
		
		table += 4;
		WRITE_WORD_LE(table, lba);
		table += 4;
		WRITE_WORD_LE(table, filesize);
		table += 8; //next entry
	}

	int dst_cap = usize << 1;
	unsigned char *dst = malloc(dst_cap);
	if (!dst)
	{
		free(dectable);
		return;
	}
	//if the new table shrinks, fill the old table with zeroes
	memset(dst, 0, dst_cap);

	zsize = FS2_RefPack_EncodeOpt(dst, dst_cap, dectable, usize);
	if (zsize > 0 && zsize < MAX_COMPSIZE)
	{
		fseeko64(iso, -(uint64_t)MAX_COMPSIZE, SEEK_CUR);
		fwrite(dst, 1, zsize, iso);
	}
	else
	{
		printf("The new compressed LBA Table is too big to insert in executable SLUS_213.69.\nThe game will not work\n");
		getch();
	}
	free(dectable);
	free(dst);
}

/*
 * fs2_refpack_opt.c - OPTIMAL-parse RefPack (EA QFS) encoder
 *
 * Drop-in replacement/fallback for REF_encode().  EA's compressor is greedy;
 * this one finds the smallest possible stream for the 2-byte / 3-byte match
 * commands, literal runs and stop code (exactly the command forms EA's own
 * stream for the FIFA Street 2 table uses).  Typically ~40 bytes smaller on
 * the 3808-byte LBA table, which is what makes it fit in the 0x88C slot.
 *
 * Output has the same header form as the original: 10 FB + 3-byte BE size.
 */

static int cmd_size(unsigned len, unsigned dist)
{
    if (len >= 3 && len <= 10 && dist <= 1024) return 2;
    if (len >= 4 && len <= MAX_MATCH3 && dist <= MAX_DIST3) return 3;
    return 0;
}
static int lit_cost(size_t L)          /* L literals before a match/stop cmd */
{
    size_t k = L - (L & 3);
    return (int)(L + (k ? (k + 111) / 112 : 0));
}

static int encode_optimal(const uint8_t *d, size_t n, uint8_t **outp, size_t *outlen)
{
    if (n == 0 || n > 0xFFFFFFu) return -1;
    const int INF = 0x3fffffff;
    int      *best = (int *)malloc((n + 1) * sizeof(int));
    int      *M    = (int *)malloc((n + 1) * sizeof(int));
    uint32_t *Mi   = (uint32_t *)malloc((n + 1) * sizeof(uint32_t));
    uint32_t *bp   = (uint32_t *)malloc((n + 1) * sizeof(uint32_t));
    uint16_t *bl   = (uint16_t *)malloc((n + 1) * sizeof(uint16_t));
    uint16_t *bd   = (uint16_t *)malloc((n + 1) * sizeof(uint16_t));
    uint32_t *seq  = (uint32_t *)malloc((n + 1) * 4 * sizeof(uint32_t));   /* p,len,dist,litstart */
    uint8_t  *out  = (uint8_t *)malloc(5 + n + n / 28 + 64);
    int rc = -1;
    if (!best || !M || !Mi || !bp || !bl || !bd || !seq || !out) goto done;

    for (size_t i = 0; i <= n; i++) { best[i] = INF; M[i] = INF; Mi[i] = 0; bp[i] = 0; bl[i] = 0; bd[i] = 0; }
    best[0] = 0;
    for (size_t p = 0; p <= n; p++) {
        for (size_t i = 0; i <= p; i++) {
            if (best[i] >= INF) continue;
            int c = best[i] + lit_cost(p - i);
            if (c < M[p]) { M[p] = c; Mi[p] = (uint32_t)i; }
        }
        if (p == n) break;
        size_t maxd = p < MAX_DIST3 ? p : MAX_DIST3;
        for (size_t dist = 1; dist <= maxd; dist++) {
            if (d[p] != d[p - dist]) continue;
            size_t l = 0, lim = n - p < MAX_MATCH3 ? n - p : MAX_MATCH3;
            while (l < lim && d[p + l] == d[p + l - dist]) l++;
            for (size_t ll = 3; ll <= l; ll++) {
                int s = cmd_size((unsigned)ll, (unsigned)dist);
                if (!s) continue;
                int c = M[p] + s;
                if (c < best[p + ll]) { best[p + ll] = c; bp[p + ll] = (uint32_t)p; bl[p + ll] = (uint16_t)ll; bd[p + ll] = (uint16_t)dist; }
            }
        }
    }

    size_t nseq = 0, tail = Mi[n], cur = tail;
    while (cur > 0) {
        size_t p = bp[cur];
        seq[nseq * 4 + 0] = (uint32_t)p; seq[nseq * 4 + 1] = bl[cur];
        seq[nseq * 4 + 2] = bd[cur];     seq[nseq * 4 + 3] = Mi[p];
        nseq++;
        cur = Mi[p];
    }

    size_t o = 0;
    out[o++] = 0x10; out[o++] = 0xFB;                       /* same header form as the original */
    out[o++] = (uint8_t)(n >> 16); out[o++] = (uint8_t)(n >> 8); out[o++] = (uint8_t)n;

    #define EMIT_LITS(A, B, RQ, RR) do {                                              \
        size_t L_ = (B) - (A), r_ = L_ & 3, k_ = L_ - r_, q_ = (A);                      \
        while (k_) { size_t c_ = k_ > 112 ? 112 : k_;                                    \
            out[o++] = (uint8_t)(0xE0 + ((c_ - 4) >> 2));                                \
            memcpy(out + o, d + q_, c_); o += c_; q_ += c_; k_ -= c_; }                  \
        (RQ) = q_; (RR) = r_; } while (0)

    for (size_t s = nseq; s-- > 0; ) {
        size_t q, r;
        EMIT_LITS(seq[s * 4 + 3], seq[s * 4 + 0], q, r);
        unsigned len = seq[s * 4 + 1], dist = seq[s * 4 + 2], dd = dist - 1;
        if (cmd_size(len, dist) == 2) {
            out[o++] = (uint8_t)(((dd >> 3) & 0x60) | ((len - 3) << 2) | r);
            out[o++] = (uint8_t)dd;
        } else {
            out[o++] = (uint8_t)(0x80 | (len - 4));
            out[o++] = (uint8_t)((r << 6) | (dd >> 8));
            out[o++] = (uint8_t)dd;
        }
        memcpy(out + o, d + q, r); o += r;
    }
    { size_t q, r; EMIT_LITS(tail, n, q, r); out[o++] = (uint8_t)(0xFC | r); memcpy(out + o, d + q, r); o += r; }
    #undef EMIT_LITS

    *outp = out; *outlen = o; out = NULL; rc = 0;
done:
    free(best); free(M); free(Mi); free(bp); free(bl); free(bd); free(seq); free(out);
    return rc;
}

/* returns compressed size, or -1 on error / dst_cap too small.
 * dst_cap >= usize + usize/100 + 16 is always enough.                      */
int FS2_RefPack_EncodeOpt(unsigned char *dst, size_t dst_cap, const unsigned char *src, size_t usize)
{
    uint8_t *tmp = NULL;
	size_t len = 0;
    if (encode_optimal(src, usize, &tmp, &len) != 0 || !tmp)
	{
		printf("enc\n");
		return -1;
    }
	if (len > dst_cap)
	{
		printf("len %X, dst_cap %X\n", len, dst_cap);
		free(tmp);
		return -1;
	}
    memcpy(dst, tmp, len);
    free(tmp);
    return (int)len;
}

