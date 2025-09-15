#include "Poco/JSON/Parser.h"
#include "Poco/Net/HTMLForm.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/StreamCopier.h"
#include "Poco/URI.h"
#include "Log_Message.h"
#include <iostream>
#include <sstream>
#include <string>
#include <errno.h>

#include "HttpClient.h"
using Poco::Net::HTTPClientSession;
using std::string;

int CheckURL(const char *url)
{
    string sUrl = url;
    size_t pos1 = sUrl.find("://");
    if (pos1 == string::npos)
    {
        log_message(WARN, "url Cann't find \"://\"");
        return -1;
    }
    size_t pos2 = sUrl.find(":", pos1 + 3);
    if (pos2 == string::npos)
    {
        log_message(WARN, "url Cann't second find \":\"");
        return -2;
    }
    size_t pointCount = std::count(sUrl.begin(), sUrl.end(), '.');
    if(pointCount < 3){
        log_message(WARN, "url Cann't find 3 '.'");
        return -3;
    }

    size_t pos3 = sUrl.find("/", pos2 + 1);
    if (pos3 == string::npos)
    {
        log_message(WARN, "url Cann't second find \"/\"");
        return -4;
    }
    string sScheme = sUrl.substr(0, pos1);
    if (sScheme != "http" && sScheme != "https")
    {
        log_message(WARN, "url Cann't second find \"http\" || \"https\"");
        return -5;
    }
    string sHost = sUrl.substr(pos1 + 3, pos2 - pos1 - 3);
    string sPort = sUrl.substr(pos2 + 1, pos3 - pos2 - 1);
    string sPath = sUrl.substr(pos3, sUrl.length() - pos3);
    int iPort = atoi(sPort.c_str());
    if (iPort < 0 || iPort > 65535)
    {
        log_message(WARN, "url's port(%d) error",iPort);
        return -6;
    }

    return 0;
}
// url "http://192.168.11.129:10001/RegResult"
int PostRequest(const char *url, const char *jsonData)
{
    string sUrl = url;
    size_t pos1 = sUrl.find("://");
    if (pos1 == string::npos)
    {
        return -1;
    }
    size_t pos2 = sUrl.find(":", pos1 + 3);
    if (pos2 == string::npos)
    {
        return -1;
    }
    size_t pos3 = sUrl.find("/", pos2 + 1);
    if (pos3 == string::npos)
    {
        return -1;
    }
    string sScheme = sUrl.substr(0, pos1);
    if (sScheme != "http" && sScheme != "https")
    {
        return -1;
    }
    string sHost = sUrl.substr(pos1 + 3, pos2 - pos1 - 3);
    string sPort = sUrl.substr(pos2 + 1, pos3 - pos2 - 1);
    string sPath = sUrl.substr(pos3, sUrl.length() - pos3);
    int iPort = atoi(sPort.c_str());
    if (iPort < 0 || iPort > 65535)
    {
        return -1;
    }

    Poco::Net::HTTPClientSession *pHttp_session = nullptr;
    try
    {
        string sJsonData = jsonData;
        Poco::URI uri;
        uri.setScheme(sScheme);
        uri.setHost(sHost);
        uri.setPort(iPort);
        uri.setPath(sPath);

        // 定义客户端
        pHttp_session = new HTTPClientSession();
        pHttp_session->setHost(uri.getHost());
        pHttp_session->setPort(uri.getPort());
        // 定义POST请求
        Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_POST, uri.getPathAndQuery(),
                                       Poco::Net::HTTPMessage::HTTP_1_1);
        request.add("Accept", "application/json");
        request.add("Content-type", "application/json;charset=UTF-8");
        request.setExpectContinue(true);
        request.add("Connection", "Keep-Alive");
        request.setContentLength(sJsonData.length());

        /**超时设置, 例 3*1000*1000 即 3秒**/
        Poco::Timespan timeout(1 * 1000 * 1000);
        pHttp_session->setTimeout(timeout);
        pHttp_session->sendRequest(request) << sJsonData;
        // pHttp_session->sendRequest(request).flush();

        // 发送请求等待响应
        Poco::Net::HTTPResponse response;
        std::istream &streamIn = pHttp_session->receiveResponse(response);
        
        if (response.getStatus() != Poco::Net::HTTPResponse::HTTP_OK)
        {
            delete pHttp_session;
            pHttp_session = nullptr;
            log_message(WARN,"Http 状态返回结果错误: %d", response.getStatus());
            return -1;
        }
        // 获取响应结果
        std::ostringstream responseStream;
        Poco::StreamCopier::copyStream(streamIn, responseStream);
        std::string sRecvStr = responseStream.str();
        // std::cout << "接收到Post请求的应答: " << resultStr << std::endl;
        if (sRecvStr.length() < 2024)
            log_message(INFO, "%s recv resp: %s", sPath.c_str(),sRecvStr.c_str());

        delete pHttp_session;
        pHttp_session = nullptr;
        return 0;
    }
    catch (Poco::Exception &e)
    {
        // 处理异常
        // std::cerr << "SendPostRequest Exception caught: " << e.displayText() << std::endl;
        log_message(ERROR, "SendPostRequest to %s:%d%s Exception caught: %s", sHost.c_str(), iPort,sPath.c_str(), e.displayText().c_str());
    }
    catch (std::exception &exc)
    {
        log_message(ERROR, "Http Post出错: %s", exc.what());
    }
    catch (...)
    {
        log_message(ERROR, "Http Post出错: 未知错误类型");
    }

    if(pHttp_session){
        delete pHttp_session;
        pHttp_session = nullptr;
    }
    return -1;
}
