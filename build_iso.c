#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <windows.h>
#include <dirent.h>
#include <conio.h>
#include "build_iso.h"
#include "dump_isofiles.h"
#include "The_Great_Escape_LBA_Fixer.h"
#include "yu_gi_oh_dm_GX.h"
#include "DMC_LBA_Fixer.h"
#include "Fifa_Street2_LBA_Fixer.h"
#include "ISO9660_parser.h"

void Build_ISO(FILE *iso, char *iso_filelist, char *iso_files_dir, char *iso_filename)
{
	FILE *txt = fopen(iso_filelist, "rb");
	if (!txt)
	{
		printf("The files log '%s' was not found!\n", iso_filelist);
		getch();
		return;
	}

	char main_dir[MAX_PATH];
	strcpy(main_dir, "@");
	strcat(main_dir, iso_files_dir);
	DIR *dir = opendir(main_dir);
	if (!dir)
	{
		printf("The directory '%s' with the dumped files was not found!\n", main_dir);
		return CloseResources(NULL, NULL, txt, NULL, NULL);
	}
	closedir(dir);

	ISO_RecordArray ISO = {};
	if (!Parse_ISO(iso, &ISO))
		return CloseResources(NULL, NULL, txt, NULL, NULL);

	int filescount = Get_Files(&ISO);
	int directories = Get_Directories(&ISO);
	int entries_count = filescount + directories;
	free(ISO.records);

	FILELIST *FILES = malloc(sizeof(FILELIST)* filescount);
	if (!FILES)
	{
		printf("Insufficient memory to save the record entries data for the new ISO\n");
		return CloseResources(NULL, NULL, txt, NULL, NULL);
	}

	unsigned char *buff = malloc(MAX_HEADER_SIZE);
	if (!buff)
	{
		printf("Failed when allocating memory to load the TOC and the ISO Volume\n");
		return CloseResources(NULL, NULL, txt, NULL, FILES);
	}
	rewind(iso);
	fread(buff, 1, MAX_HEADER_SIZE, iso);
	int hdr_length = GetISOHeader(entries_count, buff);

	char new_iso_filename[MAX_PATH];
	strcpy(new_iso_filename, "NEW_");
	strcat(new_iso_filename, iso_filename);
	FILE *new_iso = fopen(new_iso_filename, "wb");

	if (!new_iso)
	{
		printf("Unable to create the new ISO '%s'\n", new_iso_filename);
		return CloseResources(NULL, NULL, txt, buff, FILES);
	}
	//insere o header da nova iso
	fwrite(buff, 1, hdr_length, new_iso);

	/*obtém o último setor da iso original para ao
	final da inserção dos arquivos, inserir o último
	setor na nova iso*/
	unsigned char last_sector[ISO_SECTOR_SIZE];
	uint64_t ISOsize = Get_ISO_Size(iso);
	uint64_t last_sector_lba = ISOsize - ISO_SECTOR_SIZE;
	
	fseeko64(iso, last_sector_lba, SEEK_SET);
	fread(last_sector, 1, ISO_SECTOR_SIZE, iso);
	last_sector[4] = 0;
	rewind(iso);
	
	int k = 0;
	while(k < filescount)
	{
		int st = fscanf(txt, "|%u||%[^|]|\n", &FILES[k].record_offset, FILES[k].path);
		if (!st)
		{
			printf("The line %d is missing one or more parameters\n", k + 1);
			return CloseResources(NULL, NULL, txt, buff, FILES);
		}
		k++;
	}
	k = 0;

	while (k < filescount)
	{
		uint32_t v;
		if (strstr(FILES[k].path, "dummy"))
		{
			v = FILES[k].record_offset;
			if (v > 2147483648 || v == 0)
			{
				printf("The size of the dummy block is wrong. The maximum size is 2147483648 (2GB)\n");
				printf("The process of ISO Image rebuilding will be continue without the dummy.\nPress any key to continue\n");
				getch();
			}
			else
			{
				InsertDummyBlock(new_iso, buff, v);
			}
			FILES[k++].record_offset = 0; //empty entry (no file)
		}
		else
		{
			FILE *f = fopen(FILES[k].path, "rb");
			if (!f)
			{
				printf("File '%s' not found!\n", FILES[k].path);
				CloseResources(iso, new_iso, txt, buff, FILES);
				exit(1);
			}
	
			FILES[k].lba = (uint32_t)(ftello64(new_iso) / ISO_SECTOR_SIZE);
			GETFILESIZE(f, v);
			FILES[k].filesize = v;
			
			SaveToDisk(f, new_iso, v, buff);
			fclose(f);
			k++;
			system("cls");
			printf("BUILDING '%s'\n", new_iso_filename);
			printf("%d of %d files\n", k, filescount);
		}
		Padding(new_iso, ISO_SECTOR_SIZE);
	}
	free(buff);

	Padding(new_iso, MULTI_SECTORS_SIZE);
	uint64_t offset = ftello64(new_iso);
	uint32_t sectors_count = offset / ISO_SECTOR_SIZE;
	offset -= ISO_SECTOR_SIZE; //início do último setor da iso
	fclose(new_iso);

	new_iso = fopen(new_iso_filename, "rb+");
	Update_ISO_TOC(new_iso, FILES, filescount); //atualiza a lba de cada arquivo e o tamanho também
	fseek(new_iso, SECTORS_COUNT_LBA, SEEK_SET);
	WriteUint32LE(new_iso, sectors_count);
	WriteUint32BE(new_iso, sectors_count);

	fseeko64(new_iso, offset, SEEK_SET);
	fwrite(last_sector, 1, ISO_SECTOR_SIZE, new_iso);
	fseeko64(new_iso, offset + 12, SEEK_SET);
	WriteUint32LE(new_iso, offset / ISO_SECTOR_SIZE);

	/*checks if the game is a game that needs to fix
	 a custom LBA table*/
	char game_id;
	int idx = Get_ELF_Name(FILES, filescount, &game_id);
	if (idx >= 0)
	{
		uint64_t LBA = ((uint64_t)FILES[idx].lba) << 11;
		
		if (game_id == JP_YU_GI_OH_GX)
		{
			JAPAN_Fix_ELF_Table_Yu_Gi_Oh_DM(new_iso, FILES, LBA);
		}
		else if (game_id == PAL_YU_GI_OH_GX)
		{
			PAL_Fix_ELF_Table_Yu_Gi_Oh_DM(new_iso, FILES, LBA);
		}
		else if (game_id == NTSC_DEVIL_MAY_CRY ||
			game_id == PAL_DEVIL_MAY_CRY)
		{
			DMC_Fix_LBA_TABLE(new_iso, FILES, game_id);
		}
		else if (game_id == NTSC_THE_GREAT_ESCAPE)
		{
			fclose(new_iso);
			new_iso = NULL;
			TGS_Fix_LBA_Table(new_iso_filename, NULL);
		}
		else if (game_id == NTSC_FIFA_STREET_2)
		{
			FS2_Fix_LBA_Table(new_iso, FILES, filescount, LBA);
		}
	}

	if (new_iso) fclose(new_iso);	
	free(FILES);
	fclose(iso);
	fclose(txt);

	printf("");
	printf(GREEN_COLOR "\nRebuild complete!\n" RESET);
//	PlaySound("FINISH", GetModuleHandle(NULL), SND_RESOURCE);
	getch();
	exit(1);
}

int Get_ELF_Name(FILELIST *FILES, int filescount, char *game_id)
{
	for (int j = 0; j < filescount; j++)
	{
		if (strstr(FILES[j].path, "SLMP_669.15"))
		{
			*game_id = JP_YU_GI_OH_GX;
			return j;
		}
		else if (strstr(FILES[j].path, "SLES_550.17"))
		{
			*game_id = PAL_YU_GI_OH_GX;
			return j;
		}
		else if (strstr(FILES[j].path, "SLUS_206.70"))
		{
			*game_id = NTSC_THE_GREAT_ESCAPE;
			return j;
		}
		else if (strstr(FILES[j].path, "SLUS_202.16"))
		{
			*game_id = NTSC_DEVIL_MAY_CRY;
			return j;
		}
		else if (strstr(FILES[j].path, "SLES_503.58"))
		{
			*game_id = PAL_DEVIL_MAY_CRY;
			return j;
		}
		else if (strstr(FILES[j].path, "SLUS_213.69"))
		{
			*game_id = NTSC_FIFA_STREET_2;
			return j;
		}
	}
	return -1;
}

void InsertDummyBlock(FILE *new_iso, unsigned char *buff, uint32_t size)
{
	printf("Adding DUMMY file...\n");
	printf("Length of the DUMMY file to optimize the files for physical media: %u bytes\n", size);

	memset(buff, 0, BUFFER_SZ);
	while (size >= BUFFER_SZ)
	{
		fwrite(buff, 1, BUFFER_SZ, new_iso);
		size -= BUFFER_SZ;
	}
	fwrite(buff, 1, size, new_iso);
}

int GetISOHeader(int filescount, unsigned char *buff)
{
	int t = 0, k = 0;
	filescount++;
	while (t < filescount)
	{ //encontra o final do cabeçalho da iso original
		if (buff[k] == '*' && buff[k + 1] == 'U' && buff[k + 2] == 'D' && buff[k + 3] == 'F' && buff[k + 4] == ' ' && buff[k + 5] == 'D' && buff[k + 6] == 'V' && buff[k + 7] == 'D' && buff[k + 8] == ' ' && buff[k + 9] == 'C' && buff[k + 10] == 'G' && buff[k + 11] == 'M' && buff[k + 12] == 'S' && buff[k + 13] == ' ' && buff[k + 14] == 'I' && buff[k + 15] == 'n' && buff[k + 16] == 'f' && buff[k + 17] == 'o')
		{
			t++;
			k++;
		}
		else k++;
	}
	k += 0x6F2;
	return k; //tamanho do header da iso
}

void Update_ISO_TOC(FILE *new_iso, FILELIST *INFOS, int filescount)
{
	int t = 0;
	while (t < filescount)
	{
		if (!INFOS[t].record_offset) t++;
		fseek(new_iso, (INFOS[t].record_offset + 2), SEEK_SET);
		WriteUint32LE(new_iso, INFOS[t].lba);
		WriteUint32BE(new_iso, INFOS[t].lba);
		WriteUint32LE(new_iso, INFOS[t].filesize);
		WriteUint32BE(new_iso, INFOS[t].filesize);
		t++;
	}
}

void WriteUint32LE(FILE *file, uint32_t n)
{
	unsigned char data[4];
	data[0] = n & 0xFF;
	data[1] = (n & 0x0000FF00) >> 8;
	data[2] = (n & 0x00FF0000) >> 16;
	data[3] = (n & 0xFF000000) >> 24;
	fwrite(data, 1, 4, file);
}

void WriteUint32BE(FILE *file, uint32_t n)
{
	unsigned char data[4];
	data[0] = (n & 0xFF000000) >> 24;
	data[1] = (n & 0x00FF0000) >> 16;
	data[2] = (n & 0x0000FF00) >> 8;
	data[3] = n & 0xFF;
	fwrite(data, 1, 4, file);
}

void CloseResources(FILE *f1, FILE *f2, FILE *f3, unsigned char *buff, FILELIST *FILES)
{
	if (f1) fclose(f1);
	if (f2) fclose(f2);
	if (f3) fclose(f3);
	if (buff) free(buff);
	if (FILES) free(FILES);
	getch();
}

