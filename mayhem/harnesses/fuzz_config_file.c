/* ltfs.conf parser (plugin / default / option lines). */
#include "common.h"
#include "libltfs/config_file.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc; (void)argv;
	return mayhem_ltfs_init();
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	struct config_file *config = NULL;
	char *path = mayhem_write_tmp(data, size);

	if (!path)
		return 0;
	if (config_file_load(path, &config) == 0 && config) {
		static const char *types[] = { "tape", "iosched", "kmi" };
		for (int i = 0; i < 3; i++) {
			const char *def = config_file_get_default_plugin(types[i], config);
			if (def)
				(void)config_file_get_lib(types[i], def, config);
			char **pl = config_file_get_plugins(types[i], config);
			if (pl) {
				for (char **p = pl; *p; p++)
					free(*p);
				free(pl);
			}
			char **op = config_file_get_options(types[i], config);
			if (op) {
				for (char **p = op; *p; p++)
					free(*p);
				free(op);
			}
		}
		config_file_free(config);
	}
	unlink(path);
	free(path);
	return 0;
}
