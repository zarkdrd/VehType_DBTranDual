#include "HandleFile.h"
#include "Log_Message.h"

// 清空并写文件
size_t FileWriteOnly(const char *filename, void *data, size_t datalen)
{
    FILE *fp;
    fp = fopen(filename, "w");
    if (fp == NULL)
    {
        printf("fopen %s error\n", filename);
        log_message(ERROR, "fopen %s error\n", filename);
        return 0;
    }

    size_t nRet = fwrite(data, datalen, 1, fp);
    fclose(fp);
    return nRet;
}

// 只读文件
size_t FileReadOnly(const char *filename, void *buf, size_t buflen)
{
    FILE *fp;
    fp = fopen(filename, "r");

    if (fp == NULL)
    {
        perror("fopen error");
        if (filename != NULL)
        {
            printf("fopen %s error\n", filename);
            log_message(ERROR, "fopen %s error", filename);
        }
        else
        {
            printf("filename == NULL\n");
            log_message(ERROR, "fopen error, filename == NULL");
        }
        return 0;
    }

    fseek(fp, 0, SEEK_END);
    size_t filesize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (filesize >= buflen)
    {
        printf("filesize(%lu) is bigger than buflen(%lu)\n", filesize, buflen);
        log_message(ERROR, "filesize(%lu) is bigger than buflen(%lu)", filesize, buflen);
        return 0;
    }
    size_t ret = fread(buf, 1, filesize, fp);
    if (ret < 1)
    {
        perror("fread error");
        log_message(ERROR, "fread error :%s", strerror(errno));
    }
    fclose(fp);
    return ret;
}