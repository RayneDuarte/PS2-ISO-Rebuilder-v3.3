#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <conio.h>
#include "build_iso.h"
#include "yu_gi_oh_dm_GX.h"

void JAPAN_Fix_ELF_Table_Yu_Gi_Oh_DM(FILE *new_iso, FILELIST *INFOS, uint64_t YU_GI_OH_ELF_LBA)
{
	fseeko64(new_iso, (ELF_INFOS_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, 1, 1);
	fseeko64(new_iso, (SYSTEM_CNF_INFOS_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, 0, 1);

	int idx = 2;
	fseeko64(new_iso, (MODULES_DIRECTORY_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, MODULES_DIRECTORY_FILES);

	idx = 17;
	fseeko64(new_iso, (BIN_DIRECTORY_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, BIN_DIRECTORY_FILES);

	idx = 47; //Atualiza os 12 primeiros arquivos da pasta UMD
	fseeko64(new_iso, (UMD_DIRECTORY_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 12);
	
	uint64_t pos = ftello64(new_iso);
	fseeko64(new_iso, pos + 4, SEEK_SET);
	WriteUint32LE(new_iso, INFOS[213].lba);
	fseeko64(new_iso, pos + 12, SEEK_SET);
	WriteUint32LE(new_iso, INFOS[213].filesize);

	idx = 68;
	Update_TOC(new_iso, INFOS, idx, 2);

	idx = 59;
	Update_TOC(new_iso, INFOS, idx, 9);	
	
	idx = 70;
	Update_TOC(new_iso, INFOS, idx, 143);
}

void Update_TOC(FILE *new_iso, FILELIST *INFOS, int idx, int filescount)
{
	int i = 0;
	while (i < filescount)
	{
		uint64_t lba = ftello64(new_iso);
		fseeko64(new_iso, lba + 4, SEEK_SET);
		WriteUint32LE(new_iso, INFOS[idx].lba);
		fseeko64(new_iso, lba + 12, SEEK_SET);
		WriteUint32LE(new_iso, INFOS[idx].filesize);
		i++;
		idx++;
	}
}

void PAL_Fix_ELF_Table_Yu_Gi_Oh_DM(FILE *new_iso, FILELIST *INFOS, uint64_t YU_GI_OH_ELF_LBA)
{
	fseeko64(new_iso, (PAL_ELF_INFOS_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, 1, 1);
	fseeko64(new_iso, (PAL_SYSTEM_CNF_INFOS_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, 0, 1);

	int idx = 2;
	fseeko64(new_iso, (PAL_MODULES_DIRECTORY_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_MODULES_DIRECTORY_FILES);

	idx = 14;
	fseeko64(new_iso, (PAL_BIN_DIRECTORY_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_BIN_DIRECTORY_FILES);

	idx = 44;
	fseeko64(new_iso, (PAL_UMD_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FILES);

	idx = 95;
	fseeko64(new_iso, (PAL_UMD_DUEL_LAST_FILES_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_DUEL_LAST_FILES);

	idx = 97;
	fseeko64(new_iso, (PAL_UMD_DUELSYS_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_DUELSYS_FILES);
	
	idx = 76;
	fseeko64(new_iso, (PAL_UMD_DUEL_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_DUEL_FILES);

	idx = 85;
	fseeko64(new_iso, (PAL_UMD_DUEL_RESULT_START_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_DUEL_RESULT_START_FILES);

	idx = 162;
	fseeko64(new_iso, (PAL_UMD_FIELD_sc_sla + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 2);

	idx = 111;
	fseeko64(new_iso, (PAL_UMD_FIELD_bread + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 2);
	
	idx = 103;
	fseeko64(new_iso, (PAL_UMD_FIELD_always_b + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_lang_files);
	
	idx = 164;
	fseeko64(new_iso, (PAL_UMD_FIELD_SDCHR_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_SDCHR_FILES);

	idx = 132;
	fseeko64(new_iso, (PAL_UMD_FIELD_MAIL_chr02 + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 1);
	
	idx = 133;
	fseeko64(new_iso, (PAL_UMD_FIELD_MAP_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_MAP_FILES);

	idx = 113;
	fseeko64(new_iso, (PAL_UMD_FIELD_EVENT_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_EVENT_FILES);

	idx = 108;
	fseeko64(new_iso, (PAL_UMD_FIELD_BIG_MAP_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_BIG_MAP_FILES);

	idx = 168;
	fseeko64(new_iso, (PAL_UMD_FONT_font0 + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 1);

	idx = 171;
	fseeko64(new_iso, (PAL_UMD_FIELD_LABO_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_LABO_FILES);

	idx = 175;
	fseeko64(new_iso, (PAL_UMD_MAIN_msd + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 1);

	idx = 176;
	fseeko64(new_iso, (PAL_UMD_FIELD_MOVIES_MV1_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_MOVIES_MV1_FILES);

	idx = 200;
	fseeko64(new_iso, (PAL_UMD_FIELD_MOVIES_MV2_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_MOVIES_MV2_FILES);

	idx = 224;
	fseeko64(new_iso, (PAL_UMD_FIELD_SCRIPT_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_SCRIPT_FILES);

	idx = 236;
	fseeko64(new_iso, (PAL_UMD_FIELD_SHOP_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_SHOP_FILES);

	idx = 241;
	fseeko64(new_iso, (PAL_UMD_FIELD_SND_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_SND_FILES);

	idx = 261;
	fseeko64(new_iso, (PAL_UMD_FIELD_TUTORIAL_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_TUTORIAL_FILES);

	idx = 250;
	fseeko64(new_iso, (PAL_UMD_FIELD_TUTORIAL_FACE_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_TUTORIAL_FACE_FILES);

	idx = 266;
	fseeko64(new_iso, (PAL_UMD_FIELD_T_MENU_LBA + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, PAL_UMD_FIELD_T_MENU_FILES);

	idx = 169;
	fseeko64(new_iso, (PAL_UMD_help + YU_GI_OH_ELF_LBA), SEEK_SET);
	Update_TOC(new_iso, INFOS, idx, 2);
}

