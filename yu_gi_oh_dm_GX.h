#include <stdint.h>
//endereços da tabela de lba e tamanhos de arquivos no executável ELF
//da versão Europeia
#define PAL_BIN_DIRECTORY_LBA 0xD1340
#define PAL_BIN_DIRECTORY_FILES 30

/*O endereço da tabela na constante PAL_UMD_DIRECTORY_LBA
contém infos dos arquivos nas pastas card, database e
deck dentro que estão na pasta UMD
*/
#define PAL_UMD_LBA 0xD1600
#define PAL_UMD_FILES 32

#define PAL_UMD_DUELSYS_LBA 0xD1800
#define PAL_UMD_DUELSYS_FILES 6
#define PAL_UMD_DUEL_LBA 0xD1860
#define PAL_UMD_DUEL_FILES 9

#define PAL_UMD_DUEL_LAST_FILES_LBA 0xD1990
#define PAL_UMD_DUEL_LAST_FILES 2

#define PAL_UMD_DUEL_RESULT_START_LBA 0xD18F0
#define PAL_UMD_DUEL_RESULT_START_FILES 10

//os arquivos abaixo têm locais específicos no ELF
#define PAL_UMD_FIELD_sc_sla 0xD1D60 //As infos do arquivo sc_ver vem logo em seguida
#define PAL_UMD_FIELD_bread 0xD1A30
#define PAL_UMD_FIELD_MAIL_chr02 0xD1B80
#define PAL_UMD_FONT_font0 0xD1DC0
#define PAL_UMD_MAIN_msd 0xD1E30
#define PAL_UMD_help 0xD1DD0 //As infos do arquivo input vem logo em seguida

//alguns arquivos relacionados à idiomas são sequenciais
//arquivos always_b, always_s, always_i, always_g, always_f
#define PAL_UMD_FIELD_always_b 0xD19b0
#define PAL_UMD_FIELD_lang_files 5

#define PAL_UMD_FIELD_SDCHR_LBA 0xD1D80
#define PAL_UMD_FIELD_SDCHR_FILES 4
#define PAL_UMD_FIELD_MAP_LBA 0xD1B90
#define PAL_UMD_FIELD_MAP_FILES 29
#define PAL_UMD_FIELD_EVENT_LBA 0xD1A60
#define PAL_UMD_FIELD_EVENT_FILES 19
#define PAL_UMD_FIELD_BIG_MAP_LBA 0xD1A00
#define PAL_UMD_FIELD_BIG_MAP_FILES 3
#define PAL_UMD_FIELD_LABO_LBA 0xD1DF0
#define PAL_UMD_FIELD_LABO_FILES 4
#define PAL_UMD_FIELD_MOVIES_MV1_LBA 0xD1E40
#define PAL_UMD_FIELD_MOVIES_MV1_FILES 24
#define PAL_UMD_FIELD_MOVIES_MV2_LBA 0xD1FC0
#define PAL_UMD_FIELD_MOVIES_MV2_FILES 24
#define PAL_UMD_FIELD_SCRIPT_LBA 0xD2140
#define PAL_UMD_FIELD_SCRIPT_FILES 12
#define PAL_UMD_FIELD_SHOP_LBA 0xD2200
#define PAL_UMD_FIELD_SHOP_FILES 5
#define PAL_UMD_FIELD_SND_LBA 0xD2250
#define PAL_UMD_FIELD_SND_FILES 9
#define PAL_UMD_FIELD_TUTORIAL_LBA 0xD2390
#define PAL_UMD_FIELD_TUTORIAL_FILES 5
#define PAL_UMD_FIELD_TUTORIAL_FACE_LBA 0xD22E0
#define PAL_UMD_FIELD_TUTORIAL_FACE_FILES 11
#define PAL_UMD_FIELD_T_MENU_LBA 0xD23E0
#define PAL_UMD_FIELD_T_MENU_FILES 5

#define PAL_MODULES_DIRECTORY_LBA 0xD1520
#define PAL_MODULES_DIRECTORY_FILES 12

#define PAL_ELF_INFOS_LBA 0xD15E0
#define PAL_SYSTEM_CNF_INFOS_LBA 0xD15F0

//endereços da tabela de lba e tamanhos de arquivos na versão Japonesa
#define BIN_DIRECTORY_LBA 0xD3B40
#define BIN_DIRECTORY_FILES 30
#define UMD_DIRECTORY_LBA 0xD3E00
#define UMD_DIRECTORY_FILES 167

#define MODULES_DIRECTORY_LBA 0xD3D20
#define MODULES_DIRECTORY_FILES 12

#define ELF_INFOS_LBA 0xD3DE0
#define SYSTEM_CNF_INFOS_LBA 0xD3DF0

#include <stdbool.h>
void JAPAN_Fix_ELF_Table_Yu_Gi_Oh_DM(FILE *new_iso, FILELIST *INFOS, uint64_t YU_GI_OH_ELF_LBA);
void PAL_Fix_ELF_Table_Yu_Gi_Oh_DM(FILE *new_iso, FILELIST *INFOS, uint64_t YU_GI_OH_ELF_LBA);
void Update_TOC(FILE *new_iso, FILELIST *INFOS, int idx, int filescount);

