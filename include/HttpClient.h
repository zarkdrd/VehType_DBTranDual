#ifndef __HTTPCLIENT_H_
#define __HTTPCLIENT_H_
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
    // url "http://192.168.11.129:10001/RegResult"
    int CheckURL(const char *url);
    int PostRequest(const char *url, const char *data);
#ifdef __cplusplus
}
#endif //__cplusplus

#endif