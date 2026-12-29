/* Shared set-up for the LTFS libFuzzer harnesses: initialise libltfs once (logging, ICU message
 * bundles, libxml2) with message output switched off. */
#ifndef MAYHEM_COMMON_H
#define MAYHEM_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "libltfs/ltfs.h"
#include "libltfs/ltfslogging.h"

static inline int mayhem_ltfs_init(void)
{
	int ret = ltfs_init(LTFS_NONE, false, false);
	if (ret < 0) {
		fprintf(stderr, "ltfs_init failed: %d\n", ret);
		abort();
	}
	return 0;
}

/* Write buf to a fresh temp file; returns malloc'ed path or NULL. */
static inline char *mayhem_write_tmp(const uint8_t *data, size_t size)
{
	const char *dir = getenv("TMPDIR");
	char *path;
	int fd;
	size_t off = 0;

	if (!dir || !*dir)
		dir = "/tmp";
	path = malloc(strlen(dir) + 32);
	if (!path)
		return NULL;
	sprintf(path, "%s/ltfsfuzz.XXXXXX", dir);
	fd = mkstemp(path);
	if (fd < 0) {
		free(path);
		return NULL;
	}
	while (off < size) {
		ssize_t n = write(fd, data + off, size - off);
		if (n <= 0)
			break;
		off += (size_t)n;
	}
	close(fd);
	if (off != size) {
		unlink(path);
		free(path);
		return NULL;
	}
	return path;
}

#endif
