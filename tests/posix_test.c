#define DMOD_ENABLE_REGISTRATION ON
#include "dmod_test.h"
#include "sys/stat.h"
#include "dirent.h"
#include "unistd.h"
#include "errno.h"
#include "string.h"

#define DIR_NAME    "dmlibc_posix_test_dir"
#define FILE_NAME   DIR_NAME "/file.txt"

static void write_file(const char* path, const char* text)
{
    void* file = Dmod_FileOpen(path, "wb");
    if (file != NULL)
    {
        Dmod_FileWrite(text, 1, strlen(text), file);
        Dmod_FileClose(file);
    }
}

void dmod_test_setup(void)
{
    unlink(FILE_NAME);
    rmdir(DIR_NAME);
}

void dmod_test_teardown(void)
{
    unlink(FILE_NAME);
    rmdir(DIR_NAME);
}

DMOD_TEST_STEP(mkdir_and_stat)
{
    struct stat info;
    DMOD_TEST_EXPECT_EQ(stat(DIR_NAME, &info), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);

    DMOD_TEST_EXPECT_EQ(mkdir(DIR_NAME, 0755), 0);
    DMOD_TEST_EXPECT_EQ(stat(DIR_NAME, &info), 0);
    DMOD_TEST_EXPECT_TRUE(S_ISDIR(info.st_mode));
    DMOD_TEST_EXPECT_TRUE(!S_ISREG(info.st_mode));

    DMOD_TEST_EXPECT_EQ(mkdir(DIR_NAME, 0755), -1);
    DMOD_TEST_EXPECT_EQ(errno, EEXIST);
    DMOD_TEST_EXPECT_EQ(mkdir("dmlibc_posix_missing/child", 0755), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);

    write_file(FILE_NAME, "hello");
    DMOD_TEST_EXPECT_EQ(stat(FILE_NAME, &info), 0);
    DMOD_TEST_EXPECT_TRUE(S_ISREG(info.st_mode));
    DMOD_TEST_EXPECT_EQ((int)info.st_size, 5);
}

DMOD_TEST_STEP(directory_listing)
{
    mkdir(DIR_NAME, 0755);
    write_file(FILE_NAME, "x");

    DIR* directory = opendir(DIR_NAME);
    DMOD_TEST_EXPECT_TRUE(directory != NULL);
    if (directory == NULL)
    {
        return;
    }
    int found = 0;
    for (struct dirent* entry = readdir(directory); entry != NULL; entry = readdir(directory))
    {
        if (strcmp(entry->d_name, "file.txt") == 0)
        {
            found++;
            DMOD_TEST_EXPECT_EQ(entry->d_type, DT_REG);
        }
    }
    DMOD_TEST_EXPECT_EQ(found, 1);
    DMOD_TEST_EXPECT_EQ(closedir(directory), 0);

    DMOD_TEST_EXPECT_TRUE(opendir("dmlibc_posix_missing") == NULL);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);
    DMOD_TEST_EXPECT_TRUE(opendir(FILE_NAME) == NULL);
    DMOD_TEST_EXPECT_EQ(errno, ENOTDIR);
}

DMOD_TEST_STEP(removing)
{
    mkdir(DIR_NAME, 0755);
    write_file(FILE_NAME, "x");

    DMOD_TEST_EXPECT_EQ(access(FILE_NAME, F_OK), 0);
    DMOD_TEST_EXPECT_EQ(access(DIR_NAME "/none", F_OK), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);

    DMOD_TEST_EXPECT_EQ(rmdir(DIR_NAME), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOTEMPTY);
    DMOD_TEST_EXPECT_EQ(rmdir(FILE_NAME), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOTDIR);
    DMOD_TEST_EXPECT_EQ(unlink(DIR_NAME), -1);
    DMOD_TEST_EXPECT_TRUE(errno == EISDIR || errno == EPERM);

    DMOD_TEST_EXPECT_EQ(unlink(FILE_NAME), 0);
    DMOD_TEST_EXPECT_EQ(unlink(FILE_NAME), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);
    DMOD_TEST_EXPECT_EQ(rmdir(DIR_NAME), 0);
    DMOD_TEST_EXPECT_EQ(rmdir(DIR_NAME), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);
}

DMOD_TEST_STEP(process_and_directory)
{
    char buffer[512];
    DMOD_TEST_EXPECT_TRUE(getcwd(buffer, sizeof(buffer)) == buffer);
    DMOD_TEST_EXPECT_TRUE(strlen(buffer) > 0);
    char tiny[2];
    DMOD_TEST_EXPECT_TRUE(getcwd(tiny, sizeof(tiny)) == NULL);
    DMOD_TEST_EXPECT_EQ(errno, ERANGE);

    DMOD_TEST_EXPECT_EQ(chdir("dmlibc_posix_missing"), -1);
    DMOD_TEST_EXPECT_EQ(errno, ENOENT);
    DMOD_TEST_EXPECT_TRUE(getpid() == getpid());
    DMOD_TEST_EXPECT_EQ(usleep(1000), 0);
}
