#ifndef __SO_INTERFACE_
#define __SO_INTERFACE_

#ifdef __cplusplus
extern "C"
{
#endif //__cplusplus
    // 在头文件中声明导出函数时添加属性
    __attribute__((visibility("default"))) 
    int Gettarget_Protocol_init(int type, const void *params);
    __attribute__((visibility("default"))) 
    int Gettarget_Protocol_free(int type);
    __attribute__((visibility("default"))) 
    int Gettarget_Protocol_Process(int type, void *value, char *name);
    __attribute__((visibility("default"))) 
    int Gettarget_Protocol_set_callback(int type, int (*callback)(int, void *, char *));
#ifdef __cplusplus
}
#endif //__cplusplus

#endif //__SO_INTERFACE_
