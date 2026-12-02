#include <stdint.h>
#include <stdbool.h>
#define MULTI_SECTORS_SIZE 32768
#define SECTORS_COUNT_LBA 0x8050
#define GB_SIZE 1073741824LL
#define MAX_HEADER_SIZE 1 << 24 //16MB
#define GREEN_COLOR "\x1b[32;1m"
#define RESET "\x1b[0m"

//supported games with the LBA Fixer used by the program
#define JP_YU_GI_OH_GX 1
#define PAL_YU_GI_OH_GX 2
#define NTSC_THE_GREAT_ESCAPE 3
#define NTSC_DEVIL_MAY_CRY 4
#define PAL_DEVIL_MAY_CRY 5
#define NTSC_FIFA_STREET_2 6

#define GETFILESIZE(file, fsize)\
do{\
	fseeko64((file), 0, SEEK_END);\
	fsize = (uint32_t)ftello64((file));\
	rewind((file));\
}while(0)

#define Padding(_file, _sector_sz)\
do{\
	uint64_t cur_pos = ftello64((_file));\
	int pad = (_sector_sz) - (cur_pos % (_sector_sz));\
	if (pad != (_sector_sz))\
	{\
	    char zero[2048] = {0};\
	    fwrite(zero, 1, pad, (_file));\
	}\
}while(0)

#pragma pack(push, 1)
typedef struct
{
	uint32_t record_offset;
	uint32_t lba;
	uint32_t filesize;
	char path[260];
}
FILELIST;
#pragma pack(pop)

void Build_ISO(FILE *iso, char *iso_filelist, char *iso_files_dir, char *iso_filename);
void InsertDummyBlock(FILE *new_iso, unsigned char *buff, uint32_t size);
int GetISOHeader(int filescount, unsigned char *buff);
void Update_ISO_TOC(FILE *new_iso, FILELIST *INFOS, int filescount);
void WriteUint32LE(FILE *file, uint32_t n);
void WriteUint32BE(FILE *file, uint32_t n);
void CloseResources(FILE *f1, FILE *f2, FILE *f3, unsigned char *buff, FILELIST *FILES);
int Get_ELF_Name(FILELIST *FILES, int filescount, char *game_id);

