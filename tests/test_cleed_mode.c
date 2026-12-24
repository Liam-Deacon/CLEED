#include "cleed_mode.h"
#include "test_support.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define CLEED_TEST_PATH_SIZE 512

static int cleed_copy_path(char *path, size_t path_size, const char *source)
{
    int written;

    if (path_size == 0) {
        return -1;
    }

    written = snprintf(path, path_size, "%s", source);
    if (written < 0 || (size_t)written >= path_size) {
        return -1;
    }

    return 0;
}

static int write_temp_file(const char *contents, char *path, size_t path_size)
{
#ifdef _WIN32
    char temp_path[MAX_PATH];
    char temp_file[MAX_PATH];
    DWORD path_len = GetTempPathA(sizeof(temp_path), temp_path);
    if (path_len == 0 || path_len >= sizeof(temp_path)) {
        return -1;
    }
    if (GetTempFileNameA(temp_path, "cld", 0, temp_file) == 0) {
        return -1;
    }
    if (cleed_copy_path(path, path_size, temp_file) != 0) {
        DeleteFileA(temp_file);
        return -1;
    }
#else
    char template_path[] = "/tmp/cleed_mode_XXXXXX";
    int fd = mkstemp(template_path);
    if (fd < 0) {
        return -1;
    }
    close(fd);
    if (cleed_copy_path(path, path_size, template_path) != 0) {
        unlink(template_path);
        return -1;
    }
#endif
    return cleed_test_write_text_file(path, contents);
}

static int cleed_assert_symmetry_from_contents(const char *contents,
                                               int expected_has_symmetry)
{
    char path[CLEED_TEST_PATH_SIZE];
    int has_symmetry = 1;

    if (write_temp_file(contents, path, sizeof(path)) != 0) {
        return 1;
    }
    if (cleed_detect_symmetry_file(path, &has_symmetry) != 0) {
        cleed_test_remove_file(path);
        return 1;
    }
    if (has_symmetry != expected_has_symmetry) {
        cleed_test_remove_file(path);
        return 1;
    }
    cleed_test_remove_file(path);
    return 0;
}

static int nsym_only(const char *contents)
{
    char path[CLEED_TEST_PATH_SIZE];
    int result = -1;

    if (write_temp_file(contents, path, sizeof(path)) != 0) {
        return -1;
    }
    if (cleed_detect_nsym_only_file(path, &result) != 0) {
        result = -1;
    }
    cleed_test_remove_file(path);
    return result;
}

int main(void)
{
    CLEED_TEST_ASSERT(cleed_parse_mode_value("auto") == CLEED_MODE_AUTO);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("YES") == CLEED_MODE_SYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("true") == CLEED_MODE_SYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("1") == CLEED_MODE_SYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("no") == CLEED_MODE_NSYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("FALSE") == CLEED_MODE_NSYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("0") == CLEED_MODE_NSYM);
    CLEED_TEST_ASSERT(cleed_parse_mode_value("maybe") == CLEED_MODE_INVALID);

    {
        int has_symmetry = 1;
        CLEED_TEST_ASSERT(cleed_detect_symmetry_file(NULL, &has_symmetry) == -1);
        CLEED_TEST_ASSERT(has_symmetry == 0);
    }

    {
        int has_symmetry = 1;
        CLEED_TEST_ASSERT(cleed_detect_symmetry_file("cleed_mode_missing_file.tmp",
                                                     &has_symmetry) == -1);
        CLEED_TEST_ASSERT(has_symmetry == 0);
    }

    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("sr: 3 0.0 0.0\n", 1) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("sm: 2 0.0 0.0\n", 1) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("pb: Ni 0.0 0.0 0.0\n", 0) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("  \tSR: 4 0.0 0.0\n", 1) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("# sr: 4 2/m\n! sm: p4mm\n; SR: 2/m\n",
                                                          0) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("# comment line\nsr: 3 0.0 0.0\n", 1) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("sx: 1 2 3\n", 0) == 0);
    CLEED_TEST_ASSERT(cleed_assert_symmetry_from_contents("", 0) == 0);

    {
        char path[CLEED_TEST_PATH_SIZE];
        CLEED_TEST_ASSERT(write_temp_file("Sm: 2 0.0 0.0\n", path, sizeof(path)) == 0);
        CLEED_TEST_ASSERT(cleed_detect_symmetry_file(path, NULL) == 0);
        cleed_test_remove_file(path);
    }

    CLEED_TEST_ASSERT(nsym_only("") == 0);
    CLEED_TEST_ASSERT(nsym_only("sr: 3 0. 0.\nit: 0.0\npb: Ni 0. 0. 0. dr3 0.1 0.1 0.1\n") == 0);
    CLEED_TEST_ASSERT(nsym_only("sr: 3 0. 0.\nit: 10.\n") == 1);
    CLEED_TEST_ASSERT(nsym_only("  IT:-5\n") == 1);
    CLEED_TEST_ASSERT(nsym_only("it: 10.\nit: 0.\n") == 0);
    CLEED_TEST_ASSERT(nsym_only("# it: 10.\nc: it: 10.\nip: 10.\nitem: 1\n") == 0);
    CLEED_TEST_ASSERT(nsym_only("pb: Ni 0. 0. 0. nd3 0.1 0.1 0.1\nit: 0.\n") == 1);
    CLEED_TEST_ASSERT(nsym_only("po: Ni 0. 0. 0.\tnd3 0.1 0.1 0.1") == 1);
    CLEED_TEST_ASSERT(nsym_only("# po: Ni 0. 0. 0. nd3 0.1 0.1 0.1\nc: nd3\n") == 0);
    {
        int result = 1;
        CLEED_TEST_ASSERT(cleed_detect_nsym_only_file("cleed_mode_missing_file.tmp", &result) == -1);
        CLEED_TEST_ASSERT(result == 0);
        result = 1;
        CLEED_TEST_ASSERT(cleed_detect_nsym_only_file(NULL, &result) == -1);
        CLEED_TEST_ASSERT(result == 0);
    }

    return 0;
}
