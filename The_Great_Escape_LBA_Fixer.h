#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define TABLE_OFF 0x34B260u
#define SECTOR    2048u
#define DROP_HASH 0x1975e22fu
#define HASH_CNF  0xe434bdafu
#define HASH_ELF  0x6fec06fcu

typedef struct {
    uint32_t hash;
    uint32_t lsn;
    unsigned idx;
} Ent;

typedef struct {
    char path[512];
    uint32_t lsn;
    uint32_t size;
} IsoFile;

typedef struct {
    IsoFile *f;
    size_t n;
    size_t cap;
    FILE *fp;
} Iso;

static uint32_t rd32(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t name_hash(const char *s)
{
    uint32_t st = 1;
    for (; *s; s++) {
        unsigned c = (unsigned char)*s;
        if (c >= 'A' && c <= 'Z') c += 32;
        for (int k = 0; k < 8; k++) {
            uint32_t fb = ((st >> 31) ^ (st >> 21) ^ (st >> 1) ^ st ^ (c >> k)) & 1u;
            st = (st << 1) | fb;
        }
    }
    return st;
}

static int ieq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++) {
        char x = *a, y = *b;
        if (x >= 'a' && x <= 'z') x -= 32;
        if (y >= 'a' && y <= 'z') y -= 32;
        if (x != y) return 0;
    }
    return *a == *b;
}

static int cmp_ent(const void *a, const void *b)
{
    const Ent *x = (const Ent *)a;
    const Ent *y = (const Ent *)b;
    if (x->lsn != y->lsn) return x->lsn < y->lsn ? -1 : 1;
    return (x->idx > y->idx) - (x->idx < y->idx);
}

static size_t read_table(const uint8_t *d, size_t len, Ent **out)
{
    size_t cap = 256, n = 0;
    Ent *e = malloc(cap * sizeof *e);
    if (!e) return 0;

    for (;; n++) {
        size_t o = TABLE_OFF + n * 8;
        if (o + 8 > len) {
            free(e);
            return 0;
        }
        uint32_t h = rd32(d + o);
        uint32_t v = rd32(d + o + 4);
        if (h == 0) break;
        if (n == cap) {
            cap *= 2;
            Ent *tmp = realloc(e, cap * sizeof *e);
            if (!tmp) {
                free(e);
                return 0;
            }
            e = tmp;
        }
        e[n].hash = h;
        e[n].lsn = v ^ h;
        e[n].idx = (unsigned)n;
    }
    *out = e;
    return n;
}

static uint8_t *iso_read(Iso *iso, uint32_t lsn, uint32_t nsec)
{
    uint8_t *b = malloc((size_t)nsec * SECTOR);
    if (!b) return NULL;
    if (fseeko(iso->fp, (off_t)lsn * SECTOR, SEEK_SET) != 0 ||
        fread(b, SECTOR, nsec, iso->fp) != nsec) {
        free(b);
        return NULL;
    }
    return b;
}

static int iso_walk(Iso *iso, uint32_t lsn, uint32_t size, const char *prefix)
{
    uint8_t *data = iso_read(iso, lsn, (size + SECTOR - 1) / SECTOR);
    if (!data) return 0;

    uint32_t p = 0;
    while (p < size) {
        unsigned ln = data[p];
        if (ln == 0) {
            p = (p / SECTOR + 1) * SECTOR;
            continue;
        }
        const uint8_t *rec = data + p;
        p += ln;

        unsigned flags = rec[25];
        unsigned nl = rec[32];
        if (nl == 1 && (rec[33] == 0 || rec[33] == 1)) continue;

        char name[256];
        if (nl >= sizeof name) nl = sizeof name - 1;
        memcpy(name, rec + 33, nl);
        name[nl] = '\0';

        char *semi = strchr(name, ';');
        if (semi) *semi = '\0';

        uint32_t elsn = rd32(rec + 2);
        uint32_t esz = rd32(rec + 10);

        char full[512];
        snprintf(full, sizeof full, "%s%s", prefix, name);

        if (flags & 2) {
            strncat(full, "\\", sizeof full - strlen(full) - 1);
            if (!iso_walk(iso, elsn, esz, full)) {
                free(data);
                return 0;
            }
        } else {
            if (iso->n == iso->cap) {
                size_t new_cap = iso->cap ? iso->cap * 2 : 128;
                IsoFile *tmp = realloc(iso->f, new_cap * sizeof *iso->f);
                if (!tmp) {
                    free(data);
                    return 0;
                }
                iso->f = tmp;
                iso->cap = new_cap;
            }
            IsoFile *x = &iso->f[iso->n++];
            snprintf(x->path, sizeof x->path, "%s", full);
            x->lsn = elsn;
            x->size = esz;
        }
    }

    free(data);
    return 1;
}

static int iso_open(Iso *iso, const char *path, uint32_t *total)
{
    memset(iso, 0, sizeof *iso);
    iso->fp = fopen(path, "r+b");
    if (!iso->fp) {
        perror(path);
        return 0;
    }

    uint8_t *pvd = iso_read(iso, 16, 1);
    if (!pvd || memcmp(pvd + 1, "CD001", 5) != 0) {
        fprintf(stderr, "error: not an ISO9660 image\n");
        free(pvd);
        fclose(iso->fp);
        return 0;
    }

    *total = rd32(pvd + 80);
    uint32_t root_lsn = rd32(pvd + 156 + 2);
    uint32_t root_sz = rd32(pvd + 156 + 10);
    free(pvd);

    if (!iso_walk(iso, root_lsn, root_sz, "")) {
        free(iso->f);
        fclose(iso->fp);
        return 0;
    }
    return 1;
}

static const IsoFile *find_file(const Iso *iso, const char *name)
{
    for (size_t i = 0; i < iso->n; i++) {
        const char *p = iso->f[i].path;
        const char *b = strrchr(p, '\\');
        if (ieq(p, name) || ieq(b ? b + 1 : p, name)) return &iso->f[i];
    }
    return NULL;
}

static int boot_elf_name(Iso *iso, char *out, size_t outsz)
{
    const IsoFile *c = find_file(iso, "SYSTEM.CNF");
    if (!c || !c->size) return 0;

    uint32_t sz = c->size > 4096 ? 4096 : c->size;
    uint8_t *b = iso_read(iso, c->lsn, (sz + SECTOR - 1) / SECTOR);
    if (!b) return 0;

    char txt[4097];
    memcpy(txt, b, sz);
    txt[sz] = '\0';
    free(b);

    char *p = NULL;
    for (char *q = txt; *q; q++) {
        if ((q[0] | 32) == 'b' && (q[1] | 32) == 'o' &&
            (q[2] | 32) == 'o' && (q[3] | 32) == 't' && q[4] == '2') {
            p = q + 5;
            break;
        }
    }
    if (!p) return 0;

    while (*p == ' ' || *p == '\t') p++;
    if (*p != '=') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;

    char *e = p;
    while (*e && *e != '\r' && *e != '\n' && *e != ' ' && *e != '\t') e++;
    *e = '\0';

    char *s = p;
    for (char *q = p; *q; q++) {
        if (*q == '\\' || *q == ':' || *q == '/') s = q + 1;
    }
    char *semi = strchr(s, ';');
    if (semi) *semi = '\0';
    if (!*s) return 0;

    snprintf(out, outsz, "%s", s);
    return 1;
}

static void cleanup(Iso *iso, uint8_t *buf, Ent *e, uint32_t *lh, uint32_t *ll, Ent *mid, uint8_t *reg)
{
    free(reg);
    free(mid);
    free(ll);
    free(lh);
    free(e);
    free(buf);
    free(iso->f);
    if (iso->fp) fclose(iso->fp);
}

void TGS_Fix_LBA_Table(const char *iso_path, const char *elf_name)
{
    Iso iso;
    uint32_t total = 0;
    if (!iso_open(&iso, iso_path, &total))
    {
    	printf("Failed to open the ISO at '%s'\n", iso_path);
		return;
	}

    char boot[256];
    const char *target_name = elf_name;
    if (!target_name)
	{
        if (boot_elf_name(&iso, boot, sizeof boot)) target_name = boot;
        else target_name = "SLUS_206.70";
    }

    const IsoFile *t = find_file(&iso, target_name);
    if (!t)
	{
        fprintf(stderr, "error: ELF '%s' not found in ISO\n", target_name);
        free(iso.f);
        fclose(iso.fp);
        return;
    }

    uint8_t *buf = iso_read(&iso, t->lsn, (t->size + SECTOR - 1) / SECTOR);
    if (!buf || t->size < 4 || memcmp(buf, "\x7f" "ELF", 4) != 0 || (size_t)t->size < TABLE_OFF + 16)
	{
        fprintf(stderr, "error: '%s' is not a valid target ELF\n", target_name);
        free(buf);
        free(iso.f);
        fclose(iso.fp);
        return;
    }

    Ent *e = NULL;
    size_t n = read_table(buf, t->size, &e);
    if (n < 3 || e[0].lsn != 0 || e[0].hash != e[n - 1].hash)
	{
        fprintf(stderr, "error: unexpected LSN table format\n");
        free(e);
        free(buf);
        free(iso.f);
        fclose(iso.fp);
        return;
    }

    size_t nl = iso.n * 2;
    uint32_t *lh = malloc(nl * sizeof *lh);
    uint32_t *ll = malloc(nl * sizeof *ll);
    Ent *mid = malloc(n * sizeof *mid);
    size_t slots = n + 1;
    uint8_t *reg = calloc(slots, 8);
    if (!lh || !ll || !mid || !reg) {
        cleanup(&iso, buf, e, lh, ll, mid, reg);
        return;
    }

    for (size_t i = 0; i < iso.n; i++) {
        const char *p = iso.f[i].path;
        const char *b = strrchr(p, '\\');
        lh[2 * i] = name_hash(p);
        ll[2 * i] = iso.f[i].lsn;
        lh[2 * i + 1] = name_hash(b ? b + 1 : p);
        ll[2 * i + 1] = iso.f[i].lsn;
    }

    const IsoFile *cnf_file = find_file(&iso, "SYSTEM.CNF");
    size_t nm = 0, nmiss = 0;

    for (size_t i = 1; i + 1 < n; i++)
	{
        uint32_t h = e[i].hash;
        if (h == DROP_HASH) continue;

        if (h == HASH_CNF)
		{
            if (!cnf_file)
			{
                fprintf(stderr, "error: SYSTEM.CNF not found in ISO\n");
                cleanup(&iso, buf, e, lh, ll, mid, reg);
                return;
            }
            mid[nm++] = (Ent){ h, cnf_file->lsn, (unsigned)i };
            continue;
        }

        if (h == HASH_ELF) {
            mid[nm++] = (Ent){ h, t->lsn, (unsigned)i };
            continue;
        }

        int found = 0;
        for (size_t k = 0; k < nl; k++) {
            if (lh[k] == h) {
                mid[nm++] = (Ent){ h, ll[k], (unsigned)i };
                found = 1;
                break;
            }
        }
        if (!found) {
            if (!nmiss++) fprintf(stderr, "warning: unmapped table hashes in ISO:\n");
            fprintf(stderr, "  hash %08x (old LSN %u)\n", h, e[i].lsn);
            nmiss++;
        }
    }

    if (nmiss)
	{
        fprintf(stderr, "error: aborting due to %zu unmapped hash(es)\n", nmiss);
        cleanup(&iso, buf, e, lh, ll, mid, reg);
        return;
    }

    qsort(mid, nm, sizeof *mid, cmp_ent);

    size_t nf = 0;
    wr32(reg + nf * 8, e[0].hash);
    wr32(reg + nf * 8 + 4, 0u ^ e[0].hash);
    nf++;

    for (size_t i = 0; i < nm; i++, nf++) {
        wr32(reg + nf * 8, mid[i].hash);
        wr32(reg + nf * 8 + 4, mid[i].lsn ^ mid[i].hash);
    }

    wr32(reg + nf * 8, e[0].hash);
    wr32(reg + nf * 8 + 4, total ^ e[0].hash);
    nf++;

    if (memcmp(reg, buf + TABLE_OFF, slots * 8) != 0)
	{
        if (fseeko(iso.fp, (off_t)t->lsn * SECTOR + TABLE_OFF, SEEK_SET) != 0 ||
            fwrite(reg, 1, slots * 8, iso.fp) != slots * 8)
		{
            fprintf(stderr, "error: failed writing table to ISO\n");
        }
		else
		{
            fflush(iso.fp);
            uint8_t *chk = iso_read(&iso, t->lsn, (t->size + SECTOR - 1) / SECTOR);
            if (!chk || memcmp(chk + TABLE_OFF, reg, slots * 8) != 0)
			{
                fprintf(stderr, "error: table verification failed\n");
            }
			else
			{
                printf("Updated %zu LSN entries in %s (LSN %u)\n", nf, t->path, t->lsn);
            }
            free(chk);
        }
    }
	else
	{
        printf("LSN table in %s is already up to date\n", t->path);
    }

    cleanup(&iso, buf, e, lh, ll, mid, reg);
}

