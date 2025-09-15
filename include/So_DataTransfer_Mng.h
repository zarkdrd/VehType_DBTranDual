#ifndef __SO_DATATRANSFER_MNG_
#define __SO_DATATRANSFER_MNG_

#include <iostream>
#include <string>

#define DATATRANSFER_CONFIG_PATH "/data/ipc/so/DataTransfer/config.json"
#define DATATRANSFER_CONFIG_TEMPLATE_PATH "/data/ipc/so/DataTransfer/template.json"

using std::string;

typedef int (*callback)(int, void *, char *);

typedef struct _BUFF_DATA_HEAD
{
    char name[128]; // 动态库名字（自己）
    int type;       // 类型，双方约定
    int len;        // 后面数据长度
} BUFF_DATA_HEAD;

typedef struct ConfigParams
{
    int iPushSwitch;  // 推送平台开关 0-关 1-开
    string sDataUrl;  // 车型数据推送地址
    string sHeartUrl; // 心跳推送地址
    string sVideoUrl; // 视频推送地址
    int iHeartSwitch; // 心跳开关 0-关 1-开
    int iVideoChoice; // 视频选择 0-关 &1不为零-车头视频 &2不为零-车身视频 &4不为零-车尾视频
} CfgParams;

enum PC_TYPE
{
    LANE =  1,      // 车道平台
    OVERLOAD_CTRL   // 治超平台
};

enum URL_TYPE
{
    DATA,
    HEART,
    VIDEO
};

/* 数据转换管理类*/
typedef class DataTransferMng
{
public:
  static DataTransferMng &GetInstance(){
      static DataTransferMng instance;
      return instance;
  }
  DataTransferMng(const DataTransferMng &) = delete;            // 禁止拷贝构造
  DataTransferMng &operator=(const DataTransferMng &) = delete; // 禁止取值

  int Gettarget_Protocol_init(int type, const void *params);
  int Gettarget_Protocol_free(int type);
  int Gettarget_Protocol_Process(int type, void *value, char *name);
  int Gettarget_Protocol_set_callback(int type, int (*callback)(int, void *, char *));

  int GetRuningStatus();
  int GetHeartSwitch();
  callback GetCallback();

private:
  DataTransferMng();
  ~DataTransferMng();

  bool DataTransfer_getconf(char *content);
  bool DataTransfer_setconf(char *content);

  bool clearConfigParam();
  bool extractUpdateParam(const char *pchConfig);
  bool setConfigParam(int nPcType, const CfgParams *pConfigParams);

  bool sendPostRequest(const CfgParams& cfgParam, enum URL_TYPE urlType, const char *data);
  bool handleVideoJson(const CfgParams& cfgParam, const char *data, size_t dataLen);

  int m_runing;
  pthread_t m_mthread;
  callback m_ipcCallback;
  CfgParams m_configParams;       // 车道平台的推送配置
  CfgParams m_configParams2;      // 治超平台的推送配置
  pthread_rwlock_t m_configRwlock;// 保护配置参数的读写锁

} TransferMng;

#endif // __SO_DATATRANSFER_MNG_
