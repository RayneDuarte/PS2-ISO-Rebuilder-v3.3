#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <dirent.h>
#include <conio.h>
#include "dump_isofiles.h"
#include "ISO9660_parser.h"

void Dump_ISOFiles(FILE *isofile, char *iso_filelist,
	const char *iso_files_dir)
{
	char main_dir[MAX_PATH];
	
	strcpy(main_dir, "@");
	strcat(main_dir, iso_files_dir);
	StringToUpper(main_dir);
	StringToUpper(iso_filelist);
	
	CreateDirectory(main_dir, NULL);
	DIR *checkdir = opendir(main_dir);
	if (!checkdir)
	{
		printf("Unable to create the directory '%s' to save the extracted files\n", main_dir);
		getch();
		return;
	}
	closedir(checkdir);
	
	ISO_RecordArray ISO = {};
	int result = Parse_ISO(isofile, &ISO);
	if (!result) return;
	
	char outpath[768];
	
	//create the directories tree
	for (int i = 0; i < ISO.count; i++)
	{
		ISO_Record *r = &ISO.records[i];
		strcpy(outpath, main_dir);
		strcat(outpath, r->path);
		strcpy(r->path, outpath);

		//normalize path separators in outpath to backslashes
		int k = 0;
		while (outpath[k])
		{
			if (outpath[k] == '/') outpath[k] = '\\';
			k++;
		}

		if (r->flags & 0x02)
		{
			CreateDirectory(outpath, NULL);
			DIR *check = opendir(outpath);
			if (!check)
			{
				printf("Failed to create the directory %s\n", outpath);
				free(ISO.records);
				return;
			}
			closedir(check);
		}
	}

	//sort the records by LBA
	for (int i = 0; i < ISO.count; i++)
	{  // loop n times - 1 per element
		for (int j = 0; j < ISO.count - i - 1; j++)
	   	{ // last i elements are sorted already            
        	ISO_Record *r = &ISO.records[j];
        	ISO_Record *r1 = &ISO.records[j + 1];
        	
			if (r->LBA > r1->LBA)
			{  // swop if order is broken
				ISO_Record tmp = ISO.records[j];
				ISO.records[j] = ISO.records[j + 1];
				ISO.records[j + 1] = tmp;
            }
		}
	}

	unsigned char *buff = ALLOC_MEM();
	if (!buff)
	{
		printf("Out of RAM memory!\n");
		free(ISO.records);
		getch();
		return;
	}

	FILE *log = fopen(iso_filelist, "w");
	if (!log)
	{
		printf("Failed to create the log file '%s'\n", iso_filelist);
		free(ISO.records);
		free(buff);
		getch();
		return;
	}

	//save the files to disk
	int files = Get_Files(&ISO);
	for (int i = 0, j = 0; i < ISO.count; i++)
	{
		ISO_Record *r = &ISO.records[i];

		if (!(r->flags & 0x02))
		{ //record of a file
			uint64_t lba = (uint64_t)r->LBA << 11;
			fseeko64(isofile, lba, SEEK_SET);
			FILE *outfile = fopen(r->path, "wb");
			
			uint32_t size = r->size;
			SaveToDisk(isofile, outfile, size, buff);
			fclose(outfile);
			j++;
			system("cls");
			printf("EXTRACTING %d of %d files\n", j, files);
			fprintf(log, "|%d||%s|\n", r->record_offset, r->path);
		}
	}
	int directories = Get_Directories(&ISO);	
	free(ISO.records);
	free(buff);
	fclose(log);
	
	printf("\nFinished extraction\nFiles: %d\nDirectories: %d\n", files, directories);
	getch();
}

void StringToUpper(char *str)
{
	int i = 0;
	while (str[i])
	{
		if (str[i] >= 'a' && str[i] <= 'z') str[i] -= 32;
		i++;
	}
}

unsigned char *ALLOC_MEM()
{
	return malloc(BUFFER_SZ); 
}

