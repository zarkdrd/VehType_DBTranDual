#ifndef __HANDLE_FILE__H
#define __HANDLE_FILE__H
#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
    #include <stdio.h>
    size_t FileWriteOnly(const char *filename, void *data, size_t datalen);
    size_t FileReadOnly(const char *filename, void *buf, size_t buflen);
#ifdef __cplusplus
}
#endif //__cplusplus
#endif // __HANDLE_FILE__H