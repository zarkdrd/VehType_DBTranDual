#include <iostream>
#include <string>

#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
    std::string EncodeBase64(const char *Data, size_t DataByte);
    std::string DecodeBase64(const char *Data, size_t DataByte, size_t &OutByte);
#ifdef __cplusplus
}
#endif //__cplusplus