#include "HandleBase64.h"
#include "HandleFile.h"
#include "HttpClient.h"
#include "Log_Message.h"
#include "cJSON.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "So_DataTransfer_Mng.h"

extern void *DataTransfer_dataproc(void *args);

DataTransferMng::DataTransferMng()
{
    m_runing = 0;
    m_ipcCallback = NULL;
    clearConfigParam();
    pthread_rwlock_init(&m_configRwlock, NULL);
}
DataTransferMng ::~DataTransferMng()
{
    clearConfigParam();
}

int DataTransferMng ::Gettarget_Protocol_init(int type, const void *params)
{
    log_message(INFO, "call DataTransfer Gettarget_Protocol_init, type: %d", type);
    char configfile[1024] = {0};
    clearConfigParam();
    FileReadOnly(DATATRANSFER_CONFIG_PATH, configfile, sizeof(configfile));
    extractUpdateParam(configfile);
    m_runing = 1;
    pthread_create(&m_mthread, NULL, DataTransfer_dataproc, NULL);
    return 0;
}

int DataTransferMng ::Gettarget_Protocol_free(int type)
{
    log_message(INFO, "call DataTransfer Gettarget_Protocol_free, type: %d", type);
    m_runing = 0;
    pthread_join(m_mthread, NULL);
    m_ipcCallback = NULL;
    clearConfigParam();
    return 0;
}

int DataTransferMng ::Gettarget_Protocol_Process(int type, void *value, char *name)
{

    // printf("call DataTransfer Gettarget_Protocol_Process, type: %d, name: %s\r\n", type, name);
    log_message(INFO, "call DataTransfer Gettarget_Protocol_Process, type: %d, name: %s", type, name);

    if (type == 1010) // get config
    {
        if (DataTransfer_getconf((char *)value) == false)
        {
            log_message(ERROR, "DataTransfer ---DataTransfer_getconf content failed");
            return -1;
        }
        // printf("DataTransfer ---DataTransfer_getconf content: %s\r\n", (char *)value);
        log_message(INFO, "DataTransfer ---DataTransfer_getconf content success");
    }
    else if (type == 1011) // set config
    {
        if (DataTransfer_setconf((char *)value) == false)
        {
            log_message(ERROR, "DataTransfer ---DataTransfer_setconf failed");
            return -1;
        }
        log_message(INFO, "DataTransfer ---DataTransfer_setconf success");
    }
    else if (type == 0)
    {
        // printf("reav vehdata\n");
        char *pDataTmp = NULL;
        pDataTmp = (char*)value;
        // 万一数据带头部则启动
#if 0
        BUFF_DATA_HEAD *head = (BUFF_DATA_HEAD *)value;
        log_message(INFO, "DataTransfer ---Recv type(0) %s: %d %d", head->name, head->type, head->len);
        pDataTmp = (char *)value + sizeof(BUFF_DATA_HEAD);
#endif
        // FileWriteOnly("/data/ipc/ArtcLog/VTR_data.txt", pDataTmp, strlen(pDataTmp));
        pthread_rwlock_rdlock(&m_configRwlock);
        if(m_configParams.iPushSwitch != 0){
            sendPostRequest(m_configParams, DATA, pDataTmp);
            if(m_configParams.iVideoChoice != 0)
                handleVideoJson(m_configParams, (const char *)pDataTmp, strlen(pDataTmp));
        }
        if(m_configParams2.iPushSwitch != 0){
            sendPostRequest(m_configParams2, DATA, pDataTmp);
            if(m_configParams2.iVideoChoice != 0)
                handleVideoJson(m_configParams2, (const char *)pDataTmp, strlen(pDataTmp));
        }
        pthread_rwlock_unlock(&m_configRwlock);
    }
    else if (type == 2005)
    {
        // 接收到自己回调给自己的心跳，再转发出去
        BUFF_DATA_HEAD *head = (BUFF_DATA_HEAD *)value;
        log_message(INFO, "DataTransfer ---Recv type(2005) %s: %d %d", head->name, head->type, head->len);
        char data[128] = {0};
        memcpy(data, (char *)value + sizeof(BUFF_DATA_HEAD), head->len);
        pthread_rwlock_rdlock(&m_configRwlock);
        if(m_configParams.iPushSwitch && m_configParams.iHeartSwitch)
            sendPostRequest(m_configParams, HEART, data);
        if(m_configParams2.iPushSwitch && m_configParams2.iHeartSwitch)
            sendPostRequest(m_configParams2, HEART, data);
        pthread_rwlock_unlock(&m_configRwlock);
        // printf("Recv from %s data:%s\n",name, data);
        // log_message(INFO, "DataTransfer ---Recv from %s data:%s", name, data);
    }
    else
    {
        // printf("DataTransfer ---DataTransfer_type(%d) content: %s\r\n", type, (char *)value);
        if(strlen((char*)value) < 1024)
            log_message(INFO, "DataTransfer ---Gettarget_Protocol_Process type(%d) content:\r\n%s", type, (char *)value);
        else
            printf("DataTransfer ---Gettarget_Protocol_Process type(%d) content:\r\n%s", type, (char *)value);
    }

    return 0;
}

int DataTransferMng ::Gettarget_Protocol_set_callback(int type, int (*callback)(int, void *, char *))
{
    log_message(INFO, "call DataTransfer Gettarget_set_callback, type: %d", type);
    if (callback != NULL)
    {
        log_message(INFO, "call DataTransfer Gettarget_set_callback, callback not null");
        m_ipcCallback = callback;
    }
    return 0;
}

// 获取配置文件与模板文件
bool DataTransferMng ::DataTransfer_getconf(char *content)
{
    char filecontent[1024] = {0};
    char filecontent_template[8192] = {0};

    // config.json
    FileReadOnly(DATATRANSFER_CONFIG_PATH, filecontent, sizeof(filecontent));

    // template.json
    FileReadOnly(DATATRANSFER_CONFIG_TEMPLATE_PATH, filecontent_template, sizeof(filecontent_template));

    if (content != NULL)
    {
        if (strlen(filecontent) > 0 && strlen(filecontent_template) > 0)
        {
            sprintf(content, "{\"config.json\":%s,\"template.json\":%s}", filecontent, filecontent_template);
        }
        else if (strlen(filecontent) > 0)
        {
            sprintf(content, "{\"config.json\":%s}", filecontent);
        }
        else if (strlen(filecontent_template) > 0)
        {
            sprintf(content, "{\"template.json\":%s}", filecontent_template);
        }
        else
        {
            return false;
        }
    }
    // printf("DataTransfer_getconf success:\r\n%s\r\n", content);
    return true;
}
// 设置配置文件
bool DataTransferMng::DataTransfer_setconf(char *content)
{
    char *filebuf = NULL;
    int filesize = 0;
    bool bRet = true;

    // json字符串解析为cJSON对象
    cJSON *json = cJSON_Parse((char *)content);
    if (json == NULL)
    {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr)
            log_message(ERROR, "cJSON_Parse failed :%s", error_ptr);
        else
            log_message(ERROR, "cJSON_Parse failed : unknow reson");
        return false;
    }

    // 解析出"config.json"文件内容
    cJSON *config_json = cJSON_GetObjectItemCaseSensitive(json, "config.json");
    if (cJSON_IsObject(config_json) == false)
    {
        log_message(ERROR, "cJSON_GetObjectItemCaseSensitive(json, \"config.json\") failed");
        bRet = false;
    }

    if (bRet){
        // 获取字符串
        filebuf = cJSON_Print(config_json);
        filesize = strlen(filebuf);
    }

    if (bRet && strstr(filebuf, "Import") == NULL)
    {
        bRet = false;
    }

    if (bRet && extractUpdateParam(filebuf))
    {
        FILE *fp;
        fp = fopen(DATATRANSFER_CONFIG_PATH, "w+");
        if (fp != NULL)
        {
            // printf("fopen %s success", DATATRANSFER_CONFIG_PATH);
            // log_message(INFO, "fopen %s success", DATATRANSFER_CONFIG_PATH);
            fwrite(filebuf, filesize, 1, fp);
        }
        else
        {
            // printf("fopen %s failed", DATATRANSFER_CONFIG_PATH);
            log_message(INFO, "fopen %s failed", DATATRANSFER_CONFIG_PATH);
            bRet = false;
        }
        fclose(fp);
    }
    else
    {
        // printf("extractUpdateParam failed");
        log_message(ERROR, "extractUpdateParam failed");
        bRet = false;
    }

    // 记得释放cJSON
    if (json)
        cJSON_Delete(json);
    else
        log_message(ERROR, "cJSON_Delete(json) failed");

    if (filebuf)
        cJSON_free(filebuf);
    else
        log_message(ERROR, "cJSON_free(filebuf) failed");
    return bRet;
}

// 清理公共配置变量
bool DataTransferMng::clearConfigParam()
{
    pthread_rwlock_wrlock(&m_configRwlock);
    m_configParams.iPushSwitch = 0;
    m_configParams.iHeartSwitch = 0;
    m_configParams.iVideoChoice = 0;
    m_configParams.sDataUrl = "";
    m_configParams.sHeartUrl = "";
    m_configParams.sVideoUrl = "";

    m_configParams2.iPushSwitch = 0;
    m_configParams2.iHeartSwitch = 0;
    m_configParams2.iVideoChoice = 0;
    m_configParams2.sDataUrl = "";
    m_configParams2.sHeartUrl = "";
    m_configParams2.sVideoUrl = "";
    pthread_rwlock_unlock(&m_configRwlock);
    return true;
}

// 提取与更新参数
bool DataTransferMng::extractUpdateParam(const char *pchConfig)
{
    bool bRet = false;
    CfgParams cfgParams;
    memset(&cfgParams, 0, sizeof(cfgParams));
    cJSON *pConfigjson = NULL, *pDataObj = NULL, *pPushSwitch = NULL, *pHeartSwitch = NULL, *pVideoChoices = NULL, \
    *pDataUrl = NULL, *pVideoUrl = NULL, *pHeartUrl = NULL, *pVideoChoice = NULL;

    //解析json
    pConfigjson = cJSON_Parse(pchConfig);
    if (pConfigjson == NULL){
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL){
            log_message(ERROR, "Error before: %s", error_ptr);
        }
        log_message(ERROR, "cJSON_Parse pchConfig error. pchConfig:%s", pchConfig);
        return false;
    }

    do{
        //最外层的data
        pDataObj = cJSON_GetObjectItem(pConfigjson, "data");
        if (!cJSON_IsObject(pDataObj)){
            log_message(ERROR, "data is not a object");
            break;
        }
        //推送配置开关
        pPushSwitch = cJSON_GetObjectItem(pDataObj, "PushSwitch");
        if (!cJSON_IsNumber(pPushSwitch)){
            log_message(ERROR, "PushSwitch is not a invalid");
            break;
        }
        //心跳推送开关
        pHeartSwitch = cJSON_GetObjectItem(pDataObj, "HeartSwitch");
        if (!cJSON_IsNumber(pHeartSwitch)){
            log_message(ERROR, "HeartSwitch is not a invalid");
            break;
        }
        //视频推送选项
        pVideoChoices = cJSON_GetObjectItem(pDataObj, "VideoChoices");
        if (!cJSON_IsArray(pVideoChoices)){
            log_message(ERROR, "VideoChoices is not a array");
            break;
        }
        //基础数据推送地址
        pDataUrl = cJSON_GetObjectItem(pDataObj, "DataPushURL");
        if (!cJSON_IsString(pDataUrl)){
            log_message(ERROR, "DataPushURL is not a string");
            break;
        }
        //视频推送地址
        pVideoUrl = cJSON_GetObjectItem(pDataObj, "VideoPushURL");
        if (!cJSON_IsString(pVideoUrl)){
            log_message(ERROR, "VideoPushURL is not a string");
            break;
        }
        //心跳推送地址
        pHeartUrl = cJSON_GetObjectItem(pDataObj, "HeartPushURL");
        if (!cJSON_IsString(pHeartUrl)){
            log_message(ERROR, "HeartPushURL is not a string");
            break;
        }

        //开始取值
        cfgParams.iPushSwitch = pPushSwitch->valueint;
        cfgParams.iHeartSwitch = pHeartSwitch->valueint;
        cfgParams.sDataUrl = pDataUrl->valuestring;
        cfgParams.sVideoUrl = pVideoUrl->valuestring;
        cfgParams.sHeartUrl = pHeartUrl->valuestring;
        // 遍历数组
        cJSON_ArrayForEach(pVideoChoice, pVideoChoices)
        {
            // 假设每个元素都是字符串
            if (cJSON_IsString(pVideoChoice))
            {
                // log_message(INFO,"VideoChoice: %s", pVideoChoice->valuestring);
                if (strstr(pVideoChoice->valuestring, "headVideo") != NULL)
                    cfgParams.iVideoChoice |= 1;
                else if (strstr(pVideoChoice->valuestring, "sideVideo") != NULL)
                    cfgParams.iVideoChoice |= 2;
                else if (strstr(pVideoChoice->valuestring, "tailVideo") != NULL)
                    cfgParams.iVideoChoice |= 4;
            }
        }

        // 设置配置参数
        if (setConfigParam(LANE, &cfgParams)){
            // log_message(INFO, "setConfigParam success");
            bRet = true;
        }else{
            log_message(ERROR, "setConfigParam[LANE] failed");
        }

        /* ------------------------ */
        bRet = false;
        memset(&cfgParams, 0, sizeof(cfgParams));
        //推送配置开关
        pPushSwitch = cJSON_GetObjectItem(pDataObj, "PushSwitch2");
        if (!cJSON_IsNumber(pPushSwitch)){
            log_message(ERROR, "PushSwitch2 is not a invalid");
            break;
        }
        //心跳推送开关
        pHeartSwitch = cJSON_GetObjectItem(pDataObj, "HeartSwitch2");
        if (!cJSON_IsNumber(pHeartSwitch)){
            log_message(ERROR, "HeartSwitch2 is not a invalid");
            break;
        }
        //视频推送选项
        pVideoChoices = cJSON_GetObjectItem(pDataObj, "VideoChoices2");
        if (!cJSON_IsArray(pVideoChoices)){
            log_message(ERROR, "VideoChoices2 is not a array");
            break;
        }
        //基础数据推送地址
        pDataUrl = cJSON_GetObjectItem(pDataObj, "DataPushURL2");
        if (!cJSON_IsString(pDataUrl)){
            log_message(ERROR, "DataPushURL2 is not a string");
            break;
        }
        //视频推送地址
        pVideoUrl = cJSON_GetObjectItem(pDataObj, "VideoPushURL2");
        if (!cJSON_IsString(pVideoUrl)){
            log_message(ERROR, "VideoPushURL2 is not a string");
            break;
        }
        //心跳推送地址
        pHeartUrl = cJSON_GetObjectItem(pDataObj, "HeartPushURL2");
        if (!cJSON_IsString(pHeartUrl)){
            log_message(ERROR, "HeartPushURL2 is not a string");
            break;
        }

        //开始取值
        cfgParams.iPushSwitch = pPushSwitch->valueint;
        cfgParams.iHeartSwitch = pHeartSwitch->valueint;
        cfgParams.sDataUrl = pDataUrl->valuestring;
        cfgParams.sVideoUrl = pVideoUrl->valuestring;
        cfgParams.sHeartUrl = pHeartUrl->valuestring;
        // 遍历数组
        cJSON_ArrayForEach(pVideoChoice, pVideoChoices)
        {
            // 假设每个元素都是字符串
            if (cJSON_IsString(pVideoChoice))
            {
                // log_message(INFO,"VideoChoice: %s", pVideoChoice->valuestring);
                if (strstr(pVideoChoice->valuestring, "headVideo") != NULL)
                    cfgParams.iVideoChoice |= 1;
                else if (strstr(pVideoChoice->valuestring, "sideVideo") != NULL)
                    cfgParams.iVideoChoice |= 2;
                else if (strstr(pVideoChoice->valuestring, "tailVideo") != NULL)
                    cfgParams.iVideoChoice |= 4;
            }
        }
        // 设置配置参数
        if (setConfigParam(OVERLOAD_CTRL, &cfgParams)){
            // log_message(INFO, "setConfigParam success");
            bRet = true;
        }else{
            log_message(ERROR, "setConfigParam[OVERLOAD_CTRL] failed");
        }

    }while(0);

    //释放解析的json
    if(pConfigjson)
        cJSON_Delete(pConfigjson);

    return bRet;
}

// 设置公共配置变量
bool DataTransferMng::setConfigParam(int nPcType, const CfgParams *pConfigParams)
{
    int iRet = 0;
    // 检查URL格式
    iRet = CheckURL(pConfigParams->sDataUrl.c_str());
    if (iRet != 0){
        log_message(ERROR, "CheckURL \"%s\" failed", pConfigParams->sDataUrl.c_str());
        return false;
    }
    iRet = CheckURL(pConfigParams->sHeartUrl.c_str());
    if (iRet != 0){
        log_message(ERROR, "CheckURL \"%s\" failed", pConfigParams->sHeartUrl.c_str());
        return false;
    }
    iRet = CheckURL(pConfigParams->sVideoUrl.c_str());
    if (iRet != 0){
        log_message(ERROR, "CheckURL \"%s\" failed", pConfigParams->sVideoUrl.c_str());
        return false;
    }

    pthread_rwlock_wrlock(&m_configRwlock);
    if(nPcType == LANE){
        m_configParams.iPushSwitch  = pConfigParams->iPushSwitch;
        m_configParams.sDataUrl     = pConfigParams->sDataUrl;
        m_configParams.sHeartUrl    = pConfigParams->sHeartUrl;
        m_configParams.sVideoUrl    = pConfigParams->sVideoUrl;
        m_configParams.iHeartSwitch = pConfigParams->iHeartSwitch;
        m_configParams.iVideoChoice = pConfigParams->iVideoChoice;
        log_message(INFO, "cfgParams1.iPushSwitch = %d", m_configParams.iPushSwitch);
        log_message(INFO, "cfgParams1.iHeartSwitch = %d", m_configParams.iHeartSwitch);
        log_message(INFO, "cfgParams1.iVideoChoice = %d", m_configParams.iVideoChoice);
        log_message(INFO, "cfgParams1.sDataUrl = %s", m_configParams.sDataUrl.c_str());
        log_message(INFO, "cfgParams1.sVideoUrl = %s", m_configParams.sVideoUrl.c_str());
        log_message(INFO, "cfgParams1.sHeartUrl = %s", m_configParams.sHeartUrl.c_str());
    }else{
        m_configParams2.iPushSwitch  = pConfigParams->iPushSwitch;
        m_configParams2.sDataUrl     = pConfigParams->sDataUrl;
        m_configParams2.sHeartUrl    = pConfigParams->sHeartUrl;
        m_configParams2.sVideoUrl    = pConfigParams->sVideoUrl;
        m_configParams2.iHeartSwitch = pConfigParams->iHeartSwitch;
        m_configParams2.iVideoChoice = pConfigParams->iVideoChoice;
        log_message(INFO, "cfgParams2.iPushSwitch = %d", m_configParams2.iPushSwitch);
        log_message(INFO, "cfgParams2.iHeartSwitch = %d", m_configParams2.iHeartSwitch);
        log_message(INFO, "cfgParams2.iVideoChoice = %d", m_configParams2.iVideoChoice);
        log_message(INFO, "cfgParams2.sDataUrl = %s", m_configParams2.sDataUrl.c_str());
        log_message(INFO, "cfgParams2.sVideoUrl = %s", m_configParams2.sVideoUrl.c_str());
        log_message(INFO, "cfgParams2.sHeartUrl = %s", m_configParams2.sHeartUrl.c_str());
    }
    pthread_rwlock_unlock(&m_configRwlock);
    return true;
}

// 发送不同类型post
bool DataTransferMng:: sendPostRequest(const CfgParams& cfgParam, enum URL_TYPE urlType, const char *data)
{
    string sendUrl;
    if (urlType == DATA)
        sendUrl = cfgParam.sDataUrl;
    else if (urlType == HEART)
        sendUrl = cfgParam.sHeartUrl;
    else if (urlType == VIDEO)
        sendUrl = cfgParam.sVideoUrl;
    else{
        log_message(ERROR, "param urlType error");
        return false;
    }

    if (sendUrl.empty())
    {
        printf("sendUrl(URL_TYPE(%d)) is empty\n", urlType);
        log_message(ERROR, "sendUrl(URL_TYPE(%d)) is empty", urlType);
        return false;
    }

    log_message(INFO, "SendPostRequest to %s", sendUrl.c_str());
    if (PostRequest(sendUrl.c_str(), data) < 0)
    {
        log_message(ERROR, "PostRequest to \"%s\" failed", sendUrl.c_str());
        return false;
    }else{
        log_message(INFO, "PostRequest to \"%s\" success: %lu bytes", sendUrl.c_str(), strlen(data));
        return true;
    }
}

// 处理视频数据并发送
bool DataTransferMng::handleVideoJson(const CfgParams& cfgParam, const char *data, size_t dataLen)
{
    int iVideoChoice = cfgParam.iVideoChoice;

    if (iVideoChoice == 0)
    {
        log_message(WARN, "视频开关状态为关闭,不推送视频");
        return true;
    }
    if (data == NULL || dataLen < 1)
    {
        log_message(ERROR, "handleVideoJson error: 数据空");
        return false;
    }

    string sHeadVideoPath = "";    // 车头视频路径
    string sSideVideoPath = "";    // 车身视频路径
    string sTailVideoPath = "";    // 车尾视频路径
    std::string headVideoBase64 = ""; // 车头视频base64数据
    std::string sideVideoBase64 = ""; // 车身视频base64数据
    std::string tailVideoBase64 = ""; // 车尾视频base64数据
    size_t bufsize = 10 * 1024 * 1024;
    unsigned char *filedata = (unsigned char *)malloc(bufsize);
    size_t filesize = 0;

    cJSON *pJson = cJSON_Parse(data);
    if (cJSON_IsObject(pJson) == false)
    {
        log_message(ERROR, "handleVideoJson error: cJSON_Parse failed");
        return false;
    }

    if (iVideoChoice & 0x01)
    {
        // 提取车头视频文件路径
        cJSON *cJsonVideoPath = cJSON_GetObjectItem(pJson, "video_path");
        if (cJSON_IsString(cJsonVideoPath))
        {
            sHeadVideoPath = cJsonVideoPath->valuestring;
        }
        else
        {
            log_message(WARN, "get video_path is no a string");
        }

        // 加密车头视频
        if (!sHeadVideoPath.empty())
        {
            memset(filedata, 0, bufsize);
            filesize = FileReadOnly(sHeadVideoPath.c_str(), filedata, bufsize);
            if (filesize > 0)
                headVideoBase64 = EncodeBase64((const char *)filedata, filesize);
        }
        else
        {
            log_message(WARN, "sHeadVideoPath is empty");
        }
    }

    if (iVideoChoice & 0x02)
    {
        // 提取车身视频文件路径
        cJSON *cJsonVideoPath1 = cJSON_GetObjectItem(pJson, "video_path1");
        if (cJSON_IsString(cJsonVideoPath1))
        {
            sSideVideoPath = cJsonVideoPath1->valuestring;
        }
        else
        {
            log_message(WARN, "get video_path1 is no a string");
        }

        // 加密车身视频
        if (!sSideVideoPath.empty())
        {
            memset(filedata, 0, bufsize);
            filesize = FileReadOnly(sSideVideoPath.c_str(), filedata, bufsize);
            if (filesize > 0)
                sideVideoBase64 = EncodeBase64((const char *)filedata, filesize);
        }
        else
        {
            log_message(WARN, "sSideVideoPath is empty");
        }
    }

    if (iVideoChoice & 0x04)
    {
        // 提取车尾视频文件路径
        cJSON *cJsonVideoPath2 = cJSON_GetObjectItem(pJson, "video_path2");
        if (cJSON_IsString(cJsonVideoPath2))
        {
            sTailVideoPath = cJsonVideoPath2->valuestring;
        }
        else
        {
            log_message(WARN, "get video_path2 is no a string");
        }
        // 加密车尾视频
        if (!sTailVideoPath.empty())
        {
            memset(filedata, 0, bufsize);
            filesize = FileReadOnly(sTailVideoPath.c_str(), filedata, bufsize);
            if (filesize > 0)
                tailVideoBase64 = EncodeBase64((const char *)filedata, filesize);
        }
        else
        {
            log_message(WARN, "sTailVideoPath is empty");
        }
    }

    // 封装json
    cJSON *pPackObject = cJSON_CreateObject();
    if (pPackObject){
        cJSON_AddStringToObject(pPackObject, "headVideoBase64", headVideoBase64.c_str());
        cJSON_AddStringToObject(pPackObject, "sideVideoBase64", sideVideoBase64.c_str());
        cJSON_AddStringToObject(pPackObject, "tailVideoBase64", tailVideoBase64.c_str());
    }else{
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL)
            log_message(ERROR, "cJSON_CreateObject error: %s", error_ptr);
        else
            log_message(ERROR, "cJSON_CreateObject error");
    }

    // 提取成字符串，Post发送出去
    char *sendJson = cJSON_Print(pPackObject);
    if(sendJson != NULL){
        // 发送推送视频Post
        sendPostRequest(cfgParam, VIDEO, sendJson);
    }
    else
    {
        log_message(ERROR, "cJSON_Print error");
    }

    // 释放内存
    if (filedata)
        free(filedata);
    else
        log_message(ERROR, "free filedata failed");

    if (sendJson)
        cJSON_free(sendJson);
    else
        log_message(ERROR, "cJSON_free(sendJson) failed");

    cJSON_Delete(pJson);
    cJSON_Delete(pPackObject);

    return true;
}

int DataTransferMng::GetRuningStatus()
{
    return m_runing;
}
int DataTransferMng::GetHeartSwitch()
{
    pthread_rwlock_rdlock(&m_configRwlock);
    int nRet = m_configParams.iHeartSwitch | m_configParams2.iHeartSwitch;
    pthread_rwlock_unlock(&m_configRwlock);
    return nRet;
}
callback DataTransferMng::GetCallback()
{
    return m_ipcCallback;
}