#include <stdint.h>
void FS2_Fix_LBA_Table(FILE *iso, FILELIST *FILES, int list_count, uint64_t elf_lba);

//optimized RefPack encoder

#define MAX_MATCH3   67u        /* longest match of the 3-byte command  */
#define MAX_DIST3    16384u     /* farthest distance of the 3-byte cmd  */

int FS2_RefPack_EncodeOpt(unsigned char *dst, size_t dst_cap, const unsigned char *src, size_t usize);
static int encode_optimal(const uint8_t *d, size_t n, uint8_t **outp, size_t *outlen);
static int lit_cost(size_t L);
static int cmd_size(unsigned len, unsigned dist);

