#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>  // 依赖第三方网络库 libcurl
#include "cJSON.h"      // 依赖轻量级 JSON 库 cJSON
#include "brix_assistant.h"

// 内部网络数据流接收回调函数
static size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    char **response_ptr = (char **)userp;
    
    // 动态扩展内存以容纳大模型返回的长文本
    *response_ptr = realloc(*response_ptr, strlen(*response_ptr) + realsize + 1);
    if(*response_ptr == NULL) {
        fprintf(stderr, "[错误] 内存分配失败！\n");
        return 0;
    }
    
    strcat(*response_ptr, (char *)contents);
    return realsize;
}

void Request_LLM_Advice(float brix, float height, float weight, const char* api_key) {
    CURL *curl;
    CURLcode res;
    
    // 初始化返回数据接收缓冲区
    char *response = malloc(1);
    if (response == NULL) return;
    response[0] = '\0';

    // 初始化 libcurl 会话
    curl = curl_easy_init();
    if(curl) {
        // 1. 动态格式化生成大模型深度提示词（Prompt）
        char prompt_buf[1024];
        snprintf(prompt_buf, sizeof(prompt_buf),
                 "你是一位专业的营养学和糖尿病预防专家。现有用户身高%.1fcm，体重%.1fkg，"
                 "当前通过光电系统测得准备饮用的饮料糖度(Brix)为%.2f%%。请结合世界卫生组织(WHO)"
                 "关于每日摄入游离糖不超过25克的健康建议，计算出该用户今天还能饮用多少ml该糖度饮料。"
                 "请严格、仅仅按照以下JSON格式返回，绝不要包含任何多余的markdown标记或开头结尾废话："
                 "{\"max_ml\":\"纯数字单位ml\",\"reason\":\"一句话专家建议\"}",
                 height, weight, brix);

        // 2. 利用 cJSON 构建 OpenAI/DeepSeek 标准的 API 请求载荷 (Payload)
        cJSON *root = cJSON_CreateObject();
        cJSON_AddStringToObject(root, "model", "deepseek-chat"); // 可根据实际需求换成 gpt-4o 等
        
        cJSON *messages = cJSON_CreateArray();
        cJSON *msg_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(msg_obj, "role", "user");
        cJSON_AddStringToObject(msg_obj, "content", prompt_buf);
        cJSON_AddItemToArray(messages, msg_obj);
        cJSON_AddItemToObject(root, "messages", messages);
        
        // 强制大模型开启 JSON Mode 返回标准结构
        cJSON *resp_fmt = cJSON_CreateObject();
        cJSON_AddStringToObject(resp_fmt, "type", "json_object");
        cJSON_AddItemToObject(root, "response_format", resp_fmt);

        // 将 cJSON 结构体序列化为没有多余空格的无损字符串
        char *post_data = cJSON_PrintUnformatted(root);

        // 3. 配置 HTTP 请求头（注入 API 认证凭证）
        struct curl_slist *headers = NULL;
        char auth_header[256];
        snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", api_key);
        
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, auth_header);

        // 4. 设置 cURL 核心网络请求参数
        curl_easy_setopt(curl, CURLOPT_URL, "https://api.deepseek.com/v1/chat/completions"); // 此处填写具体大模型厂商的Endpoint
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_data);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&response);

        // 5. 阻塞式执行网络同步请求
        printf("[系统] 正在上传云端算力中心进行数据分析...\n");
        res = curl_easy_perform(curl);
        
        // 6. 响应处理与双层 JSON 嵌套解析
        if(res == CURLE_OK) {
            // 解析大模型返回的外层协议 JSON
            cJSON *res_json = cJSON_Parse(response);
            if (res_json) {
                cJSON *choices = cJSON_GetObjectItem(res_json, "choices");
                cJSON *first_choice = cJSON_GetArrayItem(choices, 0);
                cJSON *message = cJSON_GetObjectItem(first_choice, "message");
                cJSON *content = cJSON_GetObjectItem(message, "content");
                
                if (content && content->valuestring) {
                    // 解析大模型在 content 字符串内部深度嵌套返回的健康 JSON
                    cJSON *health_json = cJSON_Parse(content->valuestring);
                    if (health_json) {
                        cJSON *max_ml = cJSON_GetObjectItem(health_json, "max_ml");
                        cJSON *reason = cJSON_GetObjectItem(health_json, "reason");
                        
                        // 终端格式化高亮输出结果，供答辩演示
                        printf("\n==================================================\n");
                        printf("【Brix Guard 智能控糖助手分析成功】\n");
                        printf("▶ 建议今日最大可饮用量: %s ml\n", max_ml ? max_ml->valuestring : "未知");
                        printf("▶ 控糖守卫专家健康建议: %s\n", reason ? reason->valuestring : "无");
                        printf("==================================================\n\n");
                        
                        cJSON_Delete(health_json);
                    }
                }
                cJSON_Delete(res_json);
            } else {
                fprintf(stderr, "[错误] 无法解析大模型返回的外层 JSON 报文。\n");
            }
        } else {
            fprintf(stderr, "[错误] API 握手失败，网络请求异常: %s\n", curl_easy_strerror(res));
        }

        // 7. 严格释放动态内存，防止内存泄漏（C语言工程必备）
        curl_slist_free_all(headers);
        free(post_data);
        cJSON_Delete(root);
        curl_easy_cleanup(curl);
    }
    free(response);
}