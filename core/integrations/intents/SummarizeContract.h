#pragma once

namespace SummarizeContract {
static const char kSummarizeIntent[] = "X-AuroraAIHub-Summarize";
static const char kCancelIntent[] = "X-AuroraAIHub-CancelSummarize";
static const char kProgressIntent[] = "X-AuroraAIHub-SummaryProgress";
static const char kClientHandler[] = "ru.auroraaihub.sut";
static const char kPreferredHandler[] = "ru.auroraaihub.aurora_ai_hub";
static const int kProtocolVersion = 2;
static const int kMaximumInputLength = 32768;
static const int kMaximumResultLength = 262144;
static const int kMaximumSummaryTokens = 512;
static const int kRequestTimeoutMs = 600000;
static const int kProgressUpdateIntervalMs = 300;
}
