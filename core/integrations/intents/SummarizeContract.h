#pragma once

namespace SummarizeContract {
static const char kSummarizeIntent[] = "X-AuroraAIHub-Summarize";
static const char kCancelIntent[] = "X-AuroraAIHub-CancelSummarize";
static const char kPreferredHandler[] = "ru.auroraaihub.aurora_ai_hub";
static const int kProtocolVersion = 1;
static const int kMaximumInputLength = 32768;
static const int kMaximumResultLength = 262144;
static const int kRequestTimeoutMs = 125000;
}