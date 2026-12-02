#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "ISO9660_parser.h"

/* --------------------------------------------------------- */
/* Little-endian value                                        */
/* --------------------------------------------------------- */

static uint32_t read_le32(const uint8_t *p)
{
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}


/* --------------------------------------------------------- */
/* Add record to array                                        */
/* --------------------------------------------------------- */

static int add_record(ISO_RecordArray *array,
                      const ISO_Record *record)
{
    if (array->count >= array->capacity)
    {
        size_t new_capacity =
            (array->capacity == 0) ? 1024 : array->capacity * 2;

        ISO_Record *tmp =
			(ISO_Record*)realloc(array->records,
                    new_capacity * sizeof(ISO_Record));

		if (!tmp)
			return 0;

		array->records = tmp;
		array->capacity = new_capacity;
	}

	array->records[array->count++] = *record;

	return 1;
}


/* --------------------------------------------------------- */
/* Read a directory                                           */
/* --------------------------------------------------------- */

static int read_directory(FILE *iso,
						  uint32_t extent,
						  uint32_t size,
						  const char *parent_path,
						  ISO_RecordArray *array)
{
	uint8_t *buffer;
	uint32_t pos = 0;

	buffer = (uint8_t*)malloc(size);

	if (!buffer)
		return 0;

	if (fseek(iso,
			  (long)extent * ISO_SECTOR_SIZE,
			  SEEK_SET) != 0)
	{
		free(buffer);
		return 0;
    }

    if (fread(buffer, 1, size, iso) != size)
    {
        free(buffer);
        return 0;
    }

    while (pos < size)
    {
        uint8_t record_length;
        uint8_t name_length;

        record_length = buffer[pos];

        /*
         * A record length of zero means that the rest
         * of the sector is padding.
         */
        if (record_length == 0)
        {
            uint32_t next_sector =
                ((pos / ISO_SECTOR_SIZE) + 1) *
                ISO_SECTOR_SIZE;

            if (next_sector >= size)
                break;

            pos = next_sector;
            continue;
        }

        /*
         * Make sure the record doesn't extend
         * beyond the directory buffer.
         */
        if (pos + record_length > size)
            break;

        /*
         * ISO9660 directory record:
         *
         * +0   Length
         * +1   Extended attribute length
         * +2   Extent (LE)
         * +6   Extent (BE)
         * +10  Data length (LE)
         * +14  Data length (BE)
         * +18  Recording date
         * +25  Flags
         * +26  File unit size
         * +27  Interleave gap
         * +28  Volume sequence number
         * +32  File identifier length
         * +33  File identifier
         */

        name_length = buffer[pos + 32];

        if (33 + name_length > record_length)
        {
            pos += record_length;
            continue;
        }

        ISO_Record rec;
        memset(&rec, 0, sizeof(rec));

        rec.LBA = read_le32(&buffer[pos + 2]);

        rec.size = read_le32(&buffer[pos + 10]);

		rec.record_offset = (uint32_t)extent * ISO_SECTOR_SIZE + pos;

        rec.flags = buffer[pos + 25];

		rec.name_len = name_length;

        if (name_length >= MAX_NAME_LEN)
			name_length = MAX_NAME_LEN - 1;

		if (!(rec.flags & 0x02)) name_length -= 2;

		memcpy(rec.name,
			   &buffer[pos + 33],
			   name_length);

        rec.name[name_length] = '\0';

        memcpy(rec.recording_date,
               &buffer[pos + 18],
               7);

        /*
         * ISO9660 special directory identifiers:
         *
         * 0x00 = current directory "."
         * 0x01 = parent directory ".."
         */
        if (rec.name_len == 1 &&
            (uint8_t)rec.name[0] == 0)
        {
            pos += record_length;
            continue;
        }

        if (rec.name_len == 1 &&
            (uint8_t)rec.name[0] == 1)
        {
            pos += record_length;
            continue;
        }

        /*
         * Build full path.
         */
        if (parent_path[0] != '\0')
        {
            snprintf(rec.path,
                     sizeof(rec.path),
                     "%s/%s",
                     parent_path,
                     rec.name);
        }
        else
        {
            snprintf(rec.path,
                     sizeof(rec.path),
                     "/%s",
                     rec.name);
        }

        /*
         * Add this record to the global array.
         */
        if (!add_record(array, &rec))
        {
            free(buffer);
            return 0;
        }

        /*
         * If this is a directory, recursively
         * read its contents.
         */
        if (rec.flags & 0x02)
        {
            if (!read_directory(iso,
                                rec.LBA,
                                rec.size,
                                rec.path,
                                array))
            {
                free(buffer);
                return 0;
            }
        }

        pos += record_length;
    }

    free(buffer);

    return 1;
}


/* --------------------------------------------------------- */
/* Read entire ISO                                            */
/* --------------------------------------------------------- */

int Parse_ISO(FILE *iso, ISO_RecordArray *array)
{
    uint8_t pvd[ISO_SECTOR_SIZE];

    memset(array, 0, sizeof(*array));

    /*
     * Primary Volume Descriptor is sector 16.
     */
    if (fseek(iso,
              16L * ISO_SECTOR_SIZE,
              SEEK_SET) != 0)
    {
        return 0;
    }

    if (fread(pvd, 1, ISO_SECTOR_SIZE, iso) != ISO_SECTOR_SIZE)
    {
        return 0;
    }

    /*
     * PVD identifier must be "CD001".
     */
    if (memcmp(&pvd[1], "CD001", 5) != 0) return 0;

    /*
     * Root Directory Record starts at offset 156.
     *
     * Root extent:
     * offset 158
     *
     * Root size:
     * offset 166
     */
    uint32_t root_extent =
        read_le32(&pvd[158]);

    uint32_t root_size =
        read_le32(&pvd[166]);

    /*
     * Start recursive directory traversal.
     */
    int result =
        read_directory(iso,
                       root_extent,
                       root_size,
                       "",
                       array);

    return result;
}


/* --------------------------------------------------------- */
/* Example                                                    */
/* --------------------------------------------------------- */

uint64_t Get_AllFiles_Size(ISO_RecordArray *iso)
{
	uint64_t size = 0;
	for (int i = 0; i < iso->count; i++)
	{
		ISO_Record *r = &iso->records[i];
		size += r->size;
	}
	return size;
}

int Get_Directories(ISO_RecordArray *iso)
{
	int directory = 0;

	for (int i = 0; i < iso->count; i++)
	{
		ISO_Record *r = &iso->records[i];
		if (r->flags & 0x02) directory++;
	}

	return directory;
}

uint64_t Get_ISO_Size(FILE *iso)
{
	if (!iso) return 0;
	_fseeki64(iso, 0, SEEK_END);
	uint64_t size = _ftelli64(iso);
	rewind(iso);
	return size;
}

int Get_Files(ISO_RecordArray *iso)
{
	int files = 0;

	for (int i = 0; i < iso->count; i++)
	{
		ISO_Record *r = &iso->records[i];
		if (!(r->flags & 0x02)) files++;
	}

	return files;
}

