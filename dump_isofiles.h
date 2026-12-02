void Dump_ISOFiles(FILE *isofile, char *iso_filelist,
	const char *iso_files_dir);
	
void StringToUpper(char *str);

#define BUFFER_SZ 8388608u //8MB

#define SaveToDisk(_infile, _outfile, _fsize, _buff) \
do \
{ \
	while ((_fsize) >= BUFFER_SZ) \
	{ \
		fread((_buff), 1, BUFFER_SZ, (_infile)); \
		fwrite((_buff), 1, BUFFER_SZ, (_outfile)); \
		(_fsize) -= BUFFER_SZ;\
	} \
	fread((_buff), 1, (_fsize), (_infile)); \
	fwrite((_buff), 1, (_fsize), (_outfile)); \
} while (0)

unsigned char *ALLOC_MEM();

