/* File / xattr name validation and Unicode normalisation (ICU) applied to names that reach
 * libltfs from the FUSE layer and from index XML. */
#include "common.h"
#include "libltfs/pathname.h"

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc; (void)argv;
	return mayhem_ltfs_init();
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	char *a, *b, *out = NULL;
	UChar *u = NULL;
	size_t half = size / 2;
	int result;

	/* a = whole input, b = its second half, both NUL-terminated copies. */
	a = malloc(size + 1);
	b = malloc(size - half + 1);
	if (!a || !b) {
		free(a);
		free(b);
		return 0;
	}
	memcpy(a, data, size);
	a[size] = '\0';
	memcpy(b, data + half, size - half);
	b[size - half] = '\0';

	pathname_validate_file(a);
	pathname_validate_target(a);
	pathname_validate_xattr_name(a);
	pathname_validate_xattr_value(a, strlen(a));
	pathname_strlen(a);

	if (pathname_format(a, &out, true, true) >= 0) {
		free(out);
		out = NULL;
	}
	if (pathname_format(a, &out, false, false) >= 0) {
		char *back = NULL;
		if (pathname_unformat(out, &back) >= 0)
			free(back);
		free(out);
		out = NULL;
	}
	if (pathname_normalize(a, &out) >= 0) {
		free(out);
		out = NULL;
	}
	if (pathname_nfd_normalize(a, &out) >= 0) {
		free(out);
		out = NULL;
	}
	if (pathname_caseless_match(a, b, &result) >= 0)
		(void)result;
	if (pathname_prepare_caseless(a, &u, true) >= 0)
		free(u);
	{
		char *t = strdup(a);
		if (t) {
			pathname_truncate(t, half);
			free(t);
		}
	}
	free(a);
	free(b);
	return 0;
}
