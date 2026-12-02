#pragma once
#include <stdint.h>

#define ISO_SECTOR_SIZE 2048
#define MAX_NAME_LEN    255

#pragma pack(push, 1)
typedef struct
{
	uint32_t LBA;       // Starting sector (LBA)
	uint32_t size;         // File/directory size in bytes

	uint8_t  flags;        // 0x02 = directory
	uint8_t  name_len;

	char     name[MAX_NAME_LEN];

	uint8_t  recording_date[7];

	char     path[1024];

	uint32_t record_offset;

} ISO_Record;
#pragma pack(pop)

/* Dynamic array */
#pragma pack(push, 1)
typedef struct
{
    ISO_Record *records;
    uint32_t count;
    uint32_t capacity;

} ISO_RecordArray;
#pragma pack(pop)

int Parse_ISO(FILE *iso, ISO_RecordArray *array);
int Get_Directories(ISO_RecordArray *iso);
int Get_Files(ISO_RecordArray *iso);
uint64_t Get_ISO_Size(FILE *iso);
uint64_t Get_AllFiles_Size(ISO_RecordArray *iso);
