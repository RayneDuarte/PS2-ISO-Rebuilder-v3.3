#define USA_EUR_ELF_LBA 0x82862
#define USA_TSNDDRVM_LBA 0x8827C
#define USA_CDMODULE_LBA 0x8823E
#define USA_ELF_FILETABLE 0x4041D0
#define USA_EUR_TSNDDRVM_FILETABLE 0xAA90
#define USA_CDMODULE_FILETABLE 0x2950 //A iso Europeia (PAL) não tem a tabela de conteúdos neste arquivo
#define EUR_TSNDDRVM_LBA 0x8A27C
#define EUR_ELF_FILETABLE 0x407ED0
#define USA_ISO_FILES 344
#define EUR_ISO_FILES 566
void DMC_Fix_LBA_TABLE(FILE *new_iso, FILELIST *INF, char game_v);
