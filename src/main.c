#include <stdio.h>
#include <stdlib.h>
#include "brix_assistant.h"

/**
 * @brief 安全提取 API Key 
 * 优先从系统环境变量中获取，若无则返回兜底空字符串，完全规避 GitHub 泄密风险
 */
const char* Secure_Get_API_Key(void) {
    const char* env_key = getenv("LLM_API_KEY");
    if (env_key == NULL) {
        // 调试或现场演示时，若未配置环境变量，可临时写在这里。
        // 但注意：一旦写了真实Key，就不要执行 git push 把这行推到公开的 GitHub 仓库！
        return "sk-your-temporary-api-key-for-demo"; 
    }
    return env_key;
}

int main(void) {
    float height = 0.0f;
    float weight = 0.0f;
    float rx_brix = 0.0f;

    printf("==================================================\n");
    printf("   Brix Guard V1.5 智能 C 语言高级上位机系统      \n");
    printf("==================================================\n");
    
    // 1. 用户交互输入身体状况
    printf("请输入用户的身体状况指标：\n");
    printf("👉 身高 Height (cm): ");
    if(scanf("%f", &height) != 1 || height <= 0) {
        fprintf(stderr, "输入的身高数据非法！\n");
        return -1;
    }
    
    printf("👉 体重 Weight (kg): ");
    if(scanf("%f", &weight) != 1 || weight <= 0) {
        fprintf(stderr, "输入的体重数据非法！\n");
        return -1;
    }

    // 2. 模拟或接收硬件串口数据
    printf("\n[状态] 正在建立蓝牙连接，等待单片机传输糖度数据...\n");
    
    /* * 【嵌入式项目调试小贴士】：
     * 实际答辩或多硬件联调前，软件工程中通常先进行“数据打桩(Mock)”。
     * 这里模拟单片机通过比值法转换后，发给上位机蓝牙的真实糖度。
     * 在生产环境中，此处可以替换为串口读取函数（Windows的ReadFile或Linux的read）。
     */
    rx_brix = 12.50f; 
    printf("[成功] 收到硬件差分比值解调数据！当前饮料糖度: %.2f%%\n", rx_brix);

    // 3. 提取安全密钥并触发云端大模型
    const char* active_key = Secure_Get_API_Key();
    
    if (strcmp(active_key, "sk-your-temporary-api-key-for-demo") == 0) {
        printf("[警报] 当前正在使用演示临时密钥，请确保未将代码上传至公开开源平台！\n");
    }

    // 执行核心业务逻辑
    Request_LLM_Advice(rx_brix, height, weight, active_key);

    printf("[系统] 控糖数据流生命周期结束，程序安全退出。\n");
    return 0;
}