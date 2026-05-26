#ifndef BRIX_ASSISTANT_H
#define BRIX_ASSISTANT_H

/**
 * @brief 调用云端大模型，结合糖度和身体数据获取个性化饮用建议
 * * @param brix    测得的饮料糖度值 (Brix%)
 * @param height  用户身高 (cm)
 * @param weight  用户体重 (kg)
 * @param api_key 大模型的 API 密钥 (API Key)
 */
void Request_LLM_Advice(float brix, float height, float weight, const char* api_key);

#endif /* BRIX_ASSISTANT_H */