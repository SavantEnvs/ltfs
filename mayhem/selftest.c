/* Known-answer checks of libltfs' parsers, built with the project's normal flags (no sanitizers).
 * Prints "PASS <name>" / "FAIL <name>" per check; mayhem/test.sh counts them.
 * usage: selftest <seed index.xml> <seed label.xml> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libltfs/ltfs.h"
#include "libltfs/ltfslogging.h"
#include "libltfs/xml_libltfs.h"
#include "libltfs/index_criteria.h"
#include "libltfs/pathname.h"
#include "libltfs/fs.h"
#include "libltfs/config_file.h"

static void check(int ok, const char *name)
{
	printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}

static struct dentry *lookup(struct dentry *dir, const char *name)
{
	struct dentry *d = NULL;
	if (fs_directory_lookup(dir, name, &d) < 0)
		return NULL;
	return d;
}

static void test_index(const char *file)
{
	struct ltfs_volume *vol = NULL;
	struct dentry *root, *hello, *link, *sub;
	struct xattr_info *xa;
	struct extent_info *ext;
	int ret, nx = 0, found_comment = 0, found_bin = 0;

	ret = ltfs_volume_alloc("selftest", &vol);
	check(ret == 0, "volume_alloc");
	if (ret < 0)
		return;
	ltfs_set_blocksize(524288, vol);
	ret = xml_schema_from_file(file, vol->index, vol);
	check(ret == 0, "index_parse_ok");
	check(vol->index->generation == 3, "index_generation_3");
	check(strcmp(vol->index->vol_uuid, "7dd1c1a4-8f2a-4b57-9f6c-7c2e0e1a5b11") == 0, "index_uuid");
	check(vol->index->selfptr.partition == 'b' && vol->index->selfptr.block == 20, "index_selfptr");
	check(vol->index->backptr.partition == 'a' && vol->index->backptr.block == 6, "index_backptr");
	check(vol->index->criteria_allow_update, "index_allow_policy_update");
	check(vol->index->original_criteria.have_criteria &&
	      vol->index->original_criteria.max_filesize_criteria == 1048576, "index_criteria_size");
	check(vol->index->file_count == 2, "index_file_count_2");
	root = vol->index->root;
	check(root && root->isdir && strcmp(root->name.name, "/") == 0, "index_root_name");
	hello = root ? lookup(root, "hello.txt") : NULL;
	check(hello && !hello->isdir && hello->size == 11 && hello->uid == 2, "file_hello_size_uid");
	if (hello) {
		TAILQ_FOREACH(xa, &hello->xattrlist, list) {
			nx++;
			if (!strcmp(xa->key.name, "user.comment") && xa->size == 11 &&
			    !memcmp(xa->value, "hello xattr", 11))
				found_comment = 1;
			if (!strcmp(xa->key.name, "user.bin") && xa->size == 5 &&
			    !memcmp(xa->value, "\0\1\2\3\4", 5))
				found_bin = 1;
		}
		ext = TAILQ_FIRST(&hello->extentlist);
		check(ext && ext->start.partition == 'b' && ext->start.block == 10 &&
		      ext->bytecount == 11 && ext->fileoffset == 0, "file_hello_extent");
	} else
		check(0, "file_hello_extent");
	check(nx == 2 && found_bin, "file_hello_xattr_count_and_binary");
	check(found_comment, "file_hello_xattr_comment");
	link = root ? lookup(root, "link") : NULL;
	check(link && link->isslink && link->target.name && strcmp(link->target.name, "hello.txt") == 0,
	      "file_symlink_target");
	sub = root ? lookup(root, "sub") : NULL;
	check(sub && sub->isdir && sub->uid == 4, "dir_sub");
	ltfs_volume_free(&vol);
}

static void test_label(const char *file)
{
	struct ltfs_volume *vol = NULL;
	FILE *f = fopen(file, "rb");
	static char buf[8192];
	size_t n = f ? fread(buf, 1, sizeof(buf), f) : 0;
	int ret;

	if (f)
		fclose(f);
	ltfs_volume_alloc("selftest", &vol);
	ret = xml_label_from_mem(buf, (int)n, vol->label);
	check(ret == 0, "label_parse_ok");
	check(vol->label->blocksize == 524288, "label_blocksize");
	check(vol->label->enable_compression, "label_compression");
	check(vol->label->this_partition == 'a' && vol->label->partid_ip == 'a' &&
	      vol->label->partid_dp == 'b', "label_partitions");
	check(strcmp(vol->label->vol_uuid, "7dd1c1a4-8f2a-4b57-9f6c-7c2e0e1a5b11") == 0, "label_uuid");
	ret = xml_label_from_mem("<ltfslabel", 10, vol->label);
	check(ret < 0, "label_truncated_rejected");
	ltfs_volume_free(&vol);
}

static void test_criteria(void)
{
	struct ltfs_volume *vol = NULL;
	struct index_criteria *ic;
	int ret;

	ltfs_volume_alloc("selftest", &vol);
	ic = &vol->index->index_criteria;
	ret = index_criteria_parse("size=2K/name=*.txt:b?.log", vol);
	check(ret == 0 && ic->have_criteria && ic->max_filesize_criteria == 2048, "criteria_size_2K");
	check(ic->glob_patterns && ic->glob_patterns[0].name && !strcmp(ic->glob_patterns[0].name, "*.txt") &&
	      ic->glob_patterns[1].name && !strcmp(ic->glob_patterns[1].name, "b?.log") &&
	      ic->glob_patterns[2].name == NULL, "criteria_globs");
	ret = index_criteria_parse("name=*.txt", vol);
	check(ret < 0, "criteria_name_without_size_rejected");
	ret = index_criteria_parse("bogus=1", vol);
	check(ret < 0, "criteria_unknown_option_rejected");
	ltfs_volume_free(&vol);
}

static void test_pathname(void)
{
	char *out = NULL;
	int r;

	check(pathname_validate_file("report.txt") == 0, "name_ok");
	check(pathname_validate_file("a/b") < 0, "name_slash_rejected");
	check(pathname_validate_xattr_name("user.foo") == 0, "xattr_name_ok");
	check(pathname_strlen("h\xc3\xa9llo") == 5, "strlen_codepoints");
	r = pathname_normalize("e\xcc\x81", &out);
	check(r >= 0 && out && strcmp(out, "\xc3\xa9") == 0, "normalize_nfc");
	free(out);
	out = NULL;
	r = pathname_nfd_normalize("\xc3\xa9", &out);
	check(r >= 0 && out && strcmp(out, "e\xcc\x81") == 0, "normalize_nfd");
	free(out);
	{
		char t[] = "abcdef";
		pathname_truncate(t, 3);
		check(strcmp(t, "abc") == 0, "truncate");
	}
}

int main(int argc, char **argv)
{
	if (argc < 3) {
		fprintf(stderr, "usage: %s index.xml label.xml\n", argv[0]);
		return 2;
	}
	if (ltfs_init(LTFS_NONE, false, false) < 0) {
		fprintf(stderr, "ltfs_init failed\n");
		return 2;
	}
	test_index(argv[1]);
	test_label(argv[2]);
	test_criteria();
	test_pathname();
	return 0;
}
