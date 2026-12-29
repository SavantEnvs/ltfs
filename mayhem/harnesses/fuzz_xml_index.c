/* LTFS index (XML) parser: the schema read from tape / an index file. */
#include "common.h"
#include "libltfs/xml_libltfs.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc; (void)argv;
	return mayhem_ltfs_init();
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	struct ltfs_volume *vol = NULL;
	char *path;

	path = mayhem_write_tmp(data, size);
	if (!path)
		return 0;
	if (ltfs_volume_alloc("fuzz", &vol) < 0) {
		unlink(path);
		free(path);
		return 0;
	}
	/* A real caller (ltfs_mount) has read the partition label first, so the block size the index
	 * parser divides extents by is set; a fresh volume has it at 0. */
	ltfs_set_blocksize(524288, vol);
	xml_schema_from_file(path, vol->index, vol);
	unlink(path);
	free(path);
	ltfs_volume_free(&vol);
	return 0;
}
