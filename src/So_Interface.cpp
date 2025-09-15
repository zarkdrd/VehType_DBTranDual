#include "So_Interface.h"
#include "HandleBase64.h"
#include "HandleFile.h"
#include "HttpClient.h"
#include "Log_Message.h"
#include "So_DataTransfer_Mng.h"
#include "cJSON.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// 用于转发数据给其他动态库的线程
void *DataTransfer_dataproc(void *args)
{
    char heartdata[128] = {0};
    char ipcName[] = "DataTransfer"; // 转发给哪个动态库处理
    time_t time_now = 0;
    time_t time_pre = 0;
    char *vrtValue = NULL;
    // 申请心跳头部结构体+数据的缓冲区
    char *heartBuf =
        (char *)malloc(sizeof(BUFF_DATA_HEAD) + sizeof(heartdata) + 1);
    // 给模拟的车型数据初始化以及申请缓冲区
    // char VTRFilename[] = "/data/ipc/ArtcLog/vrtdata_demo.json";
    // size_t valueSize = 10 * 1024 * 1024;
    // vrtValue = (char *)malloc(valueSize);
    log_message(INFO, "DataTransfer_dataproc thread starting");
    while (DataTransferMng::GetInstance().GetRuningStatus() == 1) {
        // 获取心跳开关
        if (DataTransferMng::GetInstance().GetHeartSwitch() == 0) {
            sleep(1);
            continue;
        }
        // 判断间隔时间 10秒
        time_now = time(NULL);
        if (time_now - time_pre > 9) {
            time_pre = time_now;
            callback ipc_callback =
                DataTransferMng::GetInstance().GetCallback();
            if (ipc_callback != NULL) {
                // 清空数据缓冲区
                memset(heartdata, 0, sizeof(heartdata));
                memset(heartBuf, 0,
                       sizeof(BUFF_DATA_HEAD) + sizeof(heartdata) + 1);
                // 构建心跳的数据
                sprintf(heartdata, "{\"timestamp\": %ld}", time_now);
                // 准备给头部结构体赋值
                BUFF_DATA_HEAD *head = (BUFF_DATA_HEAD *)heartBuf;
                // 回调给DataTransfer动态库
                strncpy(head->name, ipcName, sizeof(head->name));
                // 与订阅者的对上，可当验证密码
                head->type = 123456;
                // 数据长度
                head->len = strlen(heartdata) + 1;
                // 数据
                memcpy(heartBuf + sizeof(BUFF_DATA_HEAD), heartdata, head->len);
                // 记录打印
                // printf("DataTransfer dataproc pull data (2005) to %s. data
                // val: %s\n", ipcName, heartdata); log_message(INFO,
                // "DataTransfer dataproc pull data (2005) to %s. data val: %s",
                // ipcName, heartdata);
                // 回调自定义心跳
                if (ipc_callback)
                    ipc_callback(2005, (void *)heartBuf, "DataTransfer");

                // // 模拟测试车型数据上传
                // #if 0
                //                 sleep(1);
                //                 memset(vrtValue, 0, valueSize);
                //                 head = (BUFF_DATA_HEAD *)vrtValue;
                //                 strcpy(head->name , "DataTransfer");
                //                 head->type = 0;
                //                 FileReadOnly(VTRFilename, vrtValue +
                //                 sizeof(BUFF_DATA_HEAD), valueSize -
                //                 sizeof(BUFF_DATA_HEAD)); head->len =
                //                 strlen(vrtValue + sizeof(BUFF_DATA_HEAD)); if
                //                 (ipc_callback)
                //                     ipc_callback(0, vrtValue, ipcName);
                // #else
                //                 memset(vrtValue, 0, valueSize);
                //                 FileReadOnly(VTRFilename, vrtValue,
                //                 valueSize); if (ipc_callback)
                //                     ipc_callback(0, vrtValue, ipcName);
                // #endif
            }
        }
        sleep(1);
    }
    if (vrtValue)
        free(vrtValue);
    if (heartBuf)
        free(heartBuf);
    else
        log_message(ERROR, "dataproc free heartBuf failed");
    log_message(INFO, "DataTransfer_dataproc thread stop ...");
    return NULL;
}

int Gettarget_Protocol_init(int type, const void *params)
{
    return DataTransferMng::GetInstance().Gettarget_Protocol_init(type, params);
}

int Gettarget_Protocol_free(int type)
{
    return DataTransferMng::GetInstance().Gettarget_Protocol_free(type);
}

int Gettarget_Protocol_Process(int type, void *value, char *name)
{
    return DataTransferMng::GetInstance().Gettarget_Protocol_Process(
        type, value, name);
}

int Gettarget_Protocol_set_callback(int type,
                                    int (*callback)(int, void *, char *))
{
    return DataTransferMng::GetInstance().Gettarget_Protocol_set_callback(
        type, callback);
}
