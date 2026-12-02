#include <stdio.h>
#include <stdlib.h>
#include "build_iso.h"
#include "DMC_LBA_Fixer.h"

void DMC_Fix_LBA_TABLE(FILE *new_iso, FILELIST *INF, char game_v)
{
	int t = 0, u = 0, filescount, tables, lba;
	int ELF_FILETABLE;
	int CDMODULE_FILETABLE;
	int TSNDDRVM_FILETABLE = USA_EUR_TSNDDRVM_FILETABLE;
	
	if (game_v == NTSC_DEVIL_MAY_CRY)
	{
		tables = 3;
		filescount = USA_ISO_FILES;
		ELF_FILETABLE = USA_ELF_FILETABLE;
		CDMODULE_FILETABLE = USA_CDMODULE_FILETABLE;
	}
	else
	{
		tables = 2;
		filescount = EUR_ISO_FILES;
		ELF_FILETABLE = EUR_ELF_FILETABLE;		
	}
	
	while (t < tables)
	{
		if (t == 0) lba = (INF[0].lba * 2048) + ELF_FILETABLE;
		else if (t == 1) lba = (INF[11].lba * 2048) + TSNDDRVM_FILETABLE;
		else if (t == 2) lba = (INF[10].lba * 2048) + CDMODULE_FILETABLE;
		
		fseek(new_iso, lba, SEEK_SET);
		while (u < filescount)
		{
			WriteUint32LE(new_iso, INF[u].lba);
			WriteUint32LE(new_iso, INF[u].filesize);
			u++;
		}
		u = 0;
		t++;
	}
}

