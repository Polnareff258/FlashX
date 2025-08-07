#include <iostream>
#include <string>
#include <curl/curl.h> // 包含 curl 头文件
#include <fstream>
#include <regex>
#include<ctime>
#include <thread>
#include <chrono>
#include <mutex>
#include <boost/asio.hpp>
#include <boost/system/error_code.hpp>
#include <boost/asio/ip/tcp.hpp>
using namespace std;
bool running = true;
mutex mtx;
// 保存数据的函数
void saveData(const string& data, const string& filename) {
    lock_guard<mutex> lock(mtx); // 线程安全
    ofstream file(filename, ios::app);
    if (file.is_open()) {
        file << data << endl;
        cout << "数据已保存到: " << filename << endl;
    }
    else {
        cerr << "无法打开文件进行写入!" << endl;
    }
}

// 下载数据的函数
size_t writeData(void* ptr, size_t size, size_t nmemb, void* userp) {
    string* data = static_cast<string*>(userp);
    size_t totalBytesWritten = 0;
    for (size_t i = 0; i < nmemb; ++i) {
        const char* buffer = reinterpret_cast<const char*>(ptr) + i * size;
        totalBytesWritten += size;
        data->append(buffer, size);
    }
    return totalBytesWritten;
}

string downloadData(const string& url) {
    CURL* curl = curl_easy_init();
    if (curl) {
        string* data = new string();
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeData);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, data);
        curl_easy_perform(curl);
        string result = *data;
        delete data;
        curl_free(curl);
        return result;
    }
    else {
        cerr << "无法初始化 curl!" << endl;
        return "";
    }
}
// 函数：检查数据是否包含特定关键词且日期晚于指定阈值
bool checkData(const string& data, const string& keyword, int thresholdYear, int thresholdMonth, int thresholdDay) {
    regex dateRegex("(\\d{4})-(\\d{2})-(\\d{2})");
    smatch match;

    if (regex_search(data, match, dateRegex)) {
        int year = stoi(match[1].str());
        int month = stoi(match[2].str());
        int day = stoi(match[3].str());

        // 判断日期是否晚于阈值日期
        if (year > thresholdYear || (year == thresholdYear && month > thresholdMonth) ||
            (year == thresholdYear && month == thresholdMonth && day >= thresholdDay)) {
            // 检查数据是否包含关键词（忽略大小写）
            regex keywordRegex(keyword, regex_constants::icase);
            if (regex_search(data, keywordRegex)) {
                return true; // 满足条件，返回true
            }
        }
    }

    return false; // 不满足条件，返回false
}

// 定时任务函数
void taskFunction() {
    while (running) {
        string url = "https://flash.flashxsport.com/flash/activity/list?pageNo=1&pageSize=6&sortRule=0&city=%E9%95%BF%E6%B2%99%E5%B8%82&nearby=&date=&sportId=11"; // 替换为实际数据URL
        string data = downloadData(url);

        if (!data.empty()) {
            if (checkData(data, "关键词", 2025, 1, 1)) {
                saveData(data, "saved_data.txt");
            }
            else {
                cout << "数据不满足条件，未保存。" << endl;
            }
        }

        // 等待十分钟
        this_thread::sleep_for(chrono::minutes(1));
    }
}

// 回调函数：用于接收和处理从 curl 获取的数据
size_t WriteCallback(void* contents, size_t sz, size_t nmemb, void* userp) {
    std::ofstream* outfile = (std::ofstream*)userp;
    if (!outfile) return 0;

    // 计算要写入的总字节数
    size_t totalBytes = sz * nmemb;

    // 将数据写入文件
    outfile->write((const char*)contents, totalBytes);

    // 返回已写入的字节数
    return totalBytes;
}
int savefile(int argc, char* argv[])
{
    // 定义默认 URL 和文件名
 std::string url = "https://flash.flashxsport.com/flash/activity/list?pageNo=1&pageSize=6&sortRule=0&city=%E9%95%BF%E6%B2%99%E5%B8%82&nearby=&date=&sportId=11";
 std::string filename = "downloaded_data.html";

 // 处理命令行参数：如果提供了 URL 或文件名，则使用提供的参数
 if (argc > 1) {
     url = argv[1];
 }
 if (argc > 2) {
     filename = argv[2];
 }

 std::cout << "正在发送 GET 请求到: " << url << std::endl;
 std::cout << "将数据保存到: " << filename << std::endl;

 // 初始化 curl 对象
 CURL* curl = curl_easy_init();
 if (!curl) {
     std::cerr << "初始化 curl 失败!" << std::endl;
     return 1;
 }

 // 设置请求选项
 curl_easy_setopt(curl, CURLOPT_URL, url.c_str()); // 设置 URL

 // 设置 User-Agent (可选，但推荐)
 std::string userAgent = "MyDownloader/1.0";
 curl_easy_setopt(curl, CURLOPT_USERAGENT, userAgent.c_str());

 // 启用跟随重定向
 curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

 // 设置写入回调函数和数据
 std::ofstream outfile(filename, std::ios::binary); // 以二进制模式打开文件
 if (!outfile.is_open()) {
     std::cerr << "无法打开文件进行写入!" << std::endl;
     curl_easy_cleanup(curl);
     return 1;
 }
 curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback); // 设置回调函数
 curl_easy_setopt(curl, CURLOPT_WRITEDATA, &outfile); // 传入文件对象

 // 执行请求
 CURLcode result = curl_easy_perform(curl);
 if (result != CURLE_OK) {
     std::cerr << "curl 错误: " << curl_easy_strerror(result) << std::endl;
 }
 else {
     std::cout << "下载完成!" << std::endl;
 }

 // 清理资源
 curl_easy_cleanup(curl);
 outfile.close();
}
// 修复字符串拼接问题，使用 std::string 的 operator+，而不是 C 风格字符串指针相加
bool sendEmail(const std::string& to, const std::string& subject, const std::string& body) 
{
    try {
        boost::asio::io_context ioContext;
        boost::asio::ip::tcp::resolver resolver(ioContext);
        auto endpoints = resolver.resolve("smtp-mail.outlook.com", "587");

        boost::asio::ip::tcp::socket socket(ioContext);
        connect(socket, endpoints);

        // 发送 EHLO 命令
        std::string ehloCommand = "EHLO yourdomain.com\r\n";
        boost::asio::write(socket, boost::asio::buffer(ehloCommand));

        // 身份验证 (如果需要)
        std::string authCommand = std::string("AUTH LOGIN\r\n") + ".com\r\n" + ".\r\n";
        boost::asio::write(socket, boost::asio::buffer(authCommand));

        // 发送 MAIL FROM 命令
        std::string mailFromCommand = "MAIL FROM: your_email@example.com\r\n";
        boost::asio::write(socket, boost::asio::buffer(mailFromCommand));

        // 发送 RCPT TO 命令
        std::string rcptToCommand = "RCPT TO: " + to + "\r\n";
        boost::asio::write(socket, boost::asio::buffer(rcptToCommand));

        // 发送 DATA 命令
        std::string dataCommand = "DATA\r\n";
        boost::asio::write(socket, boost::asio::buffer(dataCommand));

        // 构建邮件内容，修复字符串拼接
        std::string message = std::string("From: your_email@example.com\r\n") +
                              "To: " + to + "\r\n" +
                              "Subject: " + subject + "\r\n" +
                              "\r\n" + body + "\r\n";

        // 发送邮件内容
        boost::asio::write(socket, boost::asio::buffer(message));

        // 发送结束标志
        std::string dotCommand = ".\r\n";
        boost::asio::write(socket, boost::asio::buffer(dotCommand));

        // 关闭连接
        socket.close();

        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "发送邮件失败: " << e.what() << std::endl;
        return false;
    }
}
int main() {
    // 初始化 libcurl
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "初始化 curl 失败!" << std::endl;
        return 1;
    }
    // 创建并启动定时任务线程
    thread taskThread(taskFunction);
    cout << "程序已启动，每隔 分钟自动检查数据。" << endl;
    cout << "按 Ctrl+C 停止程序。" << endl;

    while (running) {
        // 可以做一些其他事情，或者空循环等待

        if (checkData("data", "关键词", 2025, 1, 1) == true)
        {
            savefile(0, nullptr); // 调用保存文件函数
			//sendEmail("@qq.com", "新场地出现了", "已有新的排球场预约活动。请检查。");
        }
        else
        {
            cout << "数据不满足条件，未保存。" << endl;
            //sendEmail("", "新场地出现了", "已有新的排球场预约活动。请检查。");
        }
		Sleep(60000); // 等待60000ms
    }

    taskThread.join(); // 等待任务线程结束
    curl_global_cleanup(); // 清理 libcurl
    return 0;
}