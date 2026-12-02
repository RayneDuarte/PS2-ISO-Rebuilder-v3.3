#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <locale.h>
#include <windows.h>
#include "build_iso.h"
#include "dump_isofiles.h"

int main()
{
	setlocale(LC_ALL, "Portuguese");
	char iso_filename[MAX_PATH], iso_filelist[MAX_PATH];
	char iso_files_dir[MAX_PATH], mode = '0';
	FILE *iso;
	
	while (1)
	{
		if (mode == '0')
		{
			printf("PS2 ISO Rebuilder v3.3 by Raynê Games\n\n");
			printf("Supported games with LBA Checking:\n\n");
			printf("Yu-Gi-Oh Duel Monsters GX Tag Force Evolution (NTSC-J/PAL-Europe)\n");
			printf("The Great Escape (USA)\n");
			printf("Devil May Cry (USA/Europe)\n");
			printf("Fifa Street 2 (USA)\n\n");
			printf("'e' - Extract files from ISO image\n");
			printf("'r' - Rebuild ISO\n");
			mode = getch();
			system("cls");

			if (mode != 'e' && mode != 'r' && mode != 'E' && mode != 'R')
			{
				printf("Invalid option!\n");
				getch();
				system("cls");
				mode = '0';
			}
		}
		if (mode == 'e' || mode == 'E')
		{
			printf("PS2 ISO Rebuilder v3.3 by Raynê Games\n\n");
			printf("Extraction Mode\n");
		}
		else if (mode == 'r' || mode == 'R')
		{
			printf("PS2 ISO Rebuilder v3.3 by Raynê Games\n\n");
			printf("Rebuild Mode\n");
		}
		if (mode == 'e' || mode == 'r' || mode == 'E' || mode == 'R')
		{
			printf("Enter the ISO filename and then press 'Enter'\n");
			setbuf(stdin, NULL);
			gets(iso_filename);
			strcat(iso_filename, ".ISO");
			strcpy(iso_files_dir, iso_filename);
			strcpy(iso_filelist, iso_filename);
			strcat(iso_filelist, "-FILELIST-LSN.TXT");
			iso = fopen(iso_filename, "rb+");
			system("cls");
			if (!iso)
			{
				printf("Could not open the ISO '%s'!\n", iso_filename);
				getch();
			}
			else if (mode == 'e' || mode == 'E')
			{
				Dump_ISOFiles(iso, iso_filelist, iso_files_dir);
			}
			else if (mode == 'r' || mode == 'R')
			{
				Build_ISO(iso, iso_filelist, iso_files_dir, iso_filename);
			}
			if (iso) fclose(iso);
			system("cls");
		}
	}
}

