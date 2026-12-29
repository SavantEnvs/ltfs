/* LTFS partition label (XML) parser, as read from block 4 of a partition. */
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

	/* xml_label_from_mem takes an int length. */
	if (size > 0x7fffffff)
		return -1;
	if (ltfs_volume_alloc("fuzz", &vol) < 0)
		return 0;
	xml_label_from_mem((const char *)data, (int)size, vol->label);
	ltfs_volume_free(&vol);
	return 0;
}
