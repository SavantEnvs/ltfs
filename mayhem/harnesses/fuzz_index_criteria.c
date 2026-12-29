/* Index-partition criteria rule string ("size=1M/name=*.txt:*.log"), the mkltfs/ltfs -o
 * index_criteria option and the value of the ltfs.vendor.IBM.IndexCriteria xattr. */
#include "common.h"
#include "libltfs/index_criteria.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc; (void)argv;
	return mayhem_ltfs_init();
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	struct ltfs_volume *vol = NULL;
	char *rules;

	rules = malloc(size + 1);
	if (!rules)
		return 0;
	memcpy(rules, data, size);
	rules[size] = '\0';
	if (ltfs_volume_alloc("fuzz", &vol) < 0) {
		free(rules);
		return 0;
	}
	index_criteria_parse(rules, vol);
	ltfs_volume_free(&vol);
	free(rules);
	return 0;
}
