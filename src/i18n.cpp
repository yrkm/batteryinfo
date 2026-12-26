// SPDX-License-Identifier: MIT
#include "i18n.h"

#include <cwctype>
#include <string>

namespace binfo {

namespace {

constexpr LocalizedStrings kEnglish = {
    L"EN",
    L"English",
    L"Segoe UI",

    L"Updated ",
    L"Auto: ON",
    L"Auto: OFF",
    L"Copy",
    L"Copied",
    L"Refresh",

    L"No Battery Detected",
    L"This appears to be a desktop PC or the battery is currently removed.",
    L"Power Status",
    L"AC Power Connected",
    L"Unknown",
    L"Power Plan",

    L"Battery %zu",

    L"Battery Health (vs. Design Capacity)",
    L"Wear %.1f%%",
    L"Excellent",
    L"Good",
    L"Fair",
    L"Degraded",
    L"Replace Soon",
    L"Unavailable",
    L"Capacity Lost: -%.2f Wh",
    L"Capacity Lost: -%lld",
    L"No capacity loss",
    L"At or above design",
    L"Cycle Count: %ls",
    L"Cycle Count: N/A (0)",
    L"Full %ls  /  Design %ls",
    L"Unavailable",
    L"Could not read design or full-charge capacity from the battery.",

    L"Current Charge",
    L"Full in ~%ls (est.)",
    L"~%ls remaining",
    L"~%ls remaining (est.)",
    L"Fully charged",
    L"Charging paused (battery protection)",
    L"Estimating time to full...",
    L"Estimating remaining time...",
    L"Remaining time: Unknown",

    L"Power & Rate",
    L"Saver ON",
    L"Charging (AC)",
    L"On Battery",
    L"Full (AC)",
    L"AC Connected (Idle)",
    L"Critical Low",
    L"Unknown",
    L"Charging",
    L"Discharging",
    L"Idle",
    L"Rate N/A",
    L"Voltage %.2f V",
    L"Voltage N/A",

    L"Details",
    L"▾ Hide",
    L"▸ Show Details",
    L"Manufacturer",
    L"Model / Device",
    L"Chemistry",
    L"Serial Number",
    L"Power Plan",
    L"Temperature",
    L"Mfg. Date",
    L"Alert Thresholds",
    L"No sensor",
    L"N/A",
    L"N/A",
    L"Relative Scale",
    L"Short-Term (UPS)",
    L"Non-Rechargeable",

    L"Li-Polymer",
    L"Li-Ion",
    L"LiFePO4",
    L"NiMH",
    L"NiCd",
    L"Lead-Acid",

    L"%u (rel.)",
    L"%uh %um",
    L"%uh",
    L"%um",
    L"%04u-%02u-%02u",

    L"[BatteryInfo Report] ",
    L"Battery: Not detected\r\n",
    L"Power Status: ",
    L"Power Plan: ",
    L"Battery: #%zu / %zu\r\n",
    L"Model / Manufacturer: ",
    L"Health: %.1f%% (%ls) / Wear: %.1f%%\r\n",
    L"Full / Design Capacity: ",
    L"Current Charge: ",
    L"Status: ",
    L"Cycle Count: %u\r\n",
    L"Cycle Count: N/A (0)\r\n",
    L"Chemistry: ",
    L"Temperature: %.1f °C\r\n",
    L"Serial Number: ",
    L" (Battery Saver ON)"
};

constexpr LocalizedStrings kJapanese = {
    L"JA",
    L"日本語",
    L"Yu Gothic UI",

    L"更新 ",
    L"自動: ON",
    L"自動: OFF",
    L"コピー",
    L"コピー済",
    L"更新",

    L"バッテリーが検出されませんでした",
    L"デスクトップPC、またはバッテリーが取り外されている環境です。",
    L"電源状態",
    L"AC電源に接続中",
    L"不明",
    L"現在の電源プラン",

    L"バッテリー %zu",

    L"バッテリー健全度（新品時の設計容量比）",
    L"劣化率 %.1f%%",
    L"非常に良好",
    L"良好",
    L"やや劣化",
    L"劣化あり",
    L"交換推奨",
    L"判定不可",
    L"失われた容量: -%.2f Wh",
    L"減少分: -%lld",
    L"劣化なし",
    L"新品時と同等以上",
    L"充放電回数: %ls 回",
    L"充放電回数: 未取得 / 0 回",
    L"満充電容量 %ls  /  新品時設計 %ls",
    L"算出不可",
    L"バッテリーから設計容量または満充電容量を取得できませんでした。",

    L"現在の充電残量",
    L"満充電まで 約%ls（目安）",
    L"残り駆動 約%ls",
    L"残り駆動 約%ls（目安）",
    L"満充電状態です",
    L"充電停止中（バッテリー保護など）",
    L"充電時間を計測中...",
    L"残り時間を計測中...",
    L"残り時間: 不明",

    L"電源・充放電状態",
    L"省電力ON",
    L"充電中（AC接続）",
    L"バッテリー駆動",
    L"満充電（AC接続）",
    L"AC接続・充電待機",
    L"残量低下（警告）",
    L"状態不明",
    L"充電電力",
    L"消費電力",
    L"充放電なし",
    L"電力未取得",
    L"電圧 %.2f V",
    L"電圧 不明",

    L"詳細情報",
    L"▾ 折りたたむ",
    L"▸ 詳細を表示",
    L"メーカー",
    L"型番 / デバイス",
    L"電池の種類",
    L"シリアル番号",
    L"電源プラン",
    L"バッテリー温度",
    L"製造年月日",
    L"警告 / 危険残量",
    L"センサー非対応",
    L"非対応 / 不明",
    L"非対応",
    L"相対容量スケール",
    L"短時間用 (UPS等)",
    L"非充電式バッテリー",

    L"リチウムポリマー",
    L"リチウムイオン",
    L"リン酸鉄リチウム",
    L"ニッケル水素",
    L"ニッカド",
    L"鉛蓄電池",

    L"%u (相対値)",
    L"%u時間%u分",
    L"%u時間",
    L"%u分",
    L"%04u年%02u月%02u日",

    L"[BatteryInfo レポート] ",
    L"バッテリー: 検出されませんでした\r\n",
    L"電源状態: ",
    L"電源プラン: ",
    L"対象バッテリー: #%zu / %zu\r\n",
    L"モデル / メーカー: ",
    L"健全度: %.1f%% (%ls) / 劣化率: %.1f%%\r\n",
    L"満充電容量 / 設計容量: ",
    L"現在の残量: ",
    L"状態: ",
    L"充放電回数: %u 回\r\n",
    L"充放電回数: 未取得/0回\r\n",
    L"バッテリー種類: ",
    L"温度: %.1f ℃\r\n",
    L"シリアル番号: ",
    L" (省電力モードON)"
};

constexpr LocalizedStrings kChineseSimplified = {
    L"简中",
    L"简体中文",
    L"Microsoft YaHei UI",

    L"更新 ",
    L"自动: 开",
    L"自动: 关",
    L"复制",
    L"已复制",
    L"刷新",

    L"未检测到电池",
    L"当前可能是台式电脑，或电池已被移除。",
    L"电源状态",
    L"已连接交流电源",
    L"未知",
    L"电源计划",

    L"电池 %zu",

    L"电池健康度（相对设计容量）",
    L"损耗率 %.1f%%",
    L"极佳",
    L"良好",
    L"轻微损耗",
    L"明显损耗",
    L"建议更换",
    L"无法评估",
    L"已损耗容量: -%.2f Wh",
    L"已损耗: -%lld",
    L"无损耗",
    L"等于或高于设计值",
    L"循环次数: %ls 次",
    L"循环次数: 未获取 / 0 次",
    L"满充容量 %ls  /  设计容量 %ls",
    L"无法计算",
    L"无法从电池读取设计容量或满充容量。",

    L"当前电量",
    L"充满约需 %ls（估算）",
    L"剩余约 %ls",
    L"剩余约 %ls（估算）",
    L"已充满电",
    L"已暂停充电（电池保护等）",
    L"正在估算充满时间...",
    L"正在估算剩余时间...",
    L"剩余时间: 未知",

    L"电源与充放电状态",
    L"节电模式",
    L"充电中（交流电源）",
    L"电池供电中",
    L"已充满（交流电源）",
    L"已接电源・待机",
    L"电量严重不足",
    L"状态未知",
    L"充电功率",
    L"放电功率",
    L"无充放电",
    L"功率未知",
    L"电压 %.2f V",
    L"电压 未知",

    L"详细信息",
    L"▾ 收起",
    L"▸ 展开详情",
    L"制造商",
    L"型号 / 设备",
    L"电池类型",
    L"序列号",
    L"电源计划",
    L"电池温度",
    L"生产日期",
    L"警告 / 低电阈值",
    L"无传感器",
    L"不支持 / 未知",
    L"不支持",
    L"相对容量模式",
    L"短时备用 (UPS等)",
    L"不可充电电池",

    L"锂聚合物",
    L"锂离子",
    L"磷酸铁锂",
    L"镍氢电池",
    L"镍镉电池",
    L"铅酸电池",

    L"%u (相对值)",
    L"%u小时%u分钟",
    L"%u小时",
    L"%u分钟",
    L"%04u-%02u-%02u",

    L"[BatteryInfo 报告] ",
    L"电池: 未检测到\r\n",
    L"电源状态: ",
    L"电源计划: ",
    L"目标电池: #%zu / %zu\r\n",
    L"型号 / 制造商: ",
    L"健康度: %.1f%% (%ls) / 损耗率: %.1f%%\r\n",
    L"满充容量 / 设计容量: ",
    L"当前电量: ",
    L"状态: ",
    L"循环次数: %u 次\r\n",
    L"循环次数: 未获取 / 0 次\r\n",
    L"电池类型: ",
    L"温度: %.1f ℃\r\n",
    L"序列号: ",
    L" (节电模式已开启)"
};

constexpr LocalizedStrings kChineseTraditional = {
    L"繁中",
    L"繁體中文",
    L"Microsoft JhengHei UI",

    L"更新 ",
    L"自動: 開",
    L"自動: 關",
    L"複製",
    L"已複製",
    L"重新整理",

    L"未偵測到電池",
    L"目前可能為桌上型電腦，或電池已被移除。",
    L"電源狀態",
    L"已連接交流電源",
    L"未知",
    L"電源計畫",

    L"電池 %zu",

    L"電池健康度（相較設計容量）",
    L"損耗率 %.1f%%",
    L"極佳",
    L"良好",
    L"輕微損耗",
    L"明顯損耗",
    L"建議更換",
    L"無法評估",
    L"已損耗容量: -%.2f Wh",
    L"已損耗: -%lld",
    L"無損耗",
    L"等於或高於設計值",
    L"循環次數: %ls 次",
    L"循環次數: 未取得 / 0 次",
    L"滿充容量 %ls  /  設計容量 %ls",
    L"無法計算",
    L"無法從電池讀取設計容量或滿充容量。",

    L"目前電量",
    L"充滿約需 %ls（估算）",
    L"剩餘約 %ls",
    L"剩餘約 %ls（估算）",
    L"已充滿電",
    L"已暫停充電（電池保護等）",
    L"正在估算充滿時間...",
    L"正在估算剩餘時間...",
    L"剩餘時間: 未知",

    L"電源與充放電狀態",
    L"省電模式",
    L"充電中（交流電源）",
    L"電池供電中",
    L"已充滿（交流電源）",
    L"已接電源・待機",
    L"電量嚴重不足",
    L"狀態未知",
    L"充電功率",
    L"放電功率",
    L"無充放電",
    L"功率未知",
    L"電壓 %.2f V",
    L"電壓 未知",

    L"詳細資訊",
    L"▾ 收合",
    L"▸ 展開詳情",
    L"製造商",
    L"型號 / 裝置",
    L"電池類型",
    L"序號",
    L"電源計畫",
    L"電池溫度",
    L"製造日期",
    L"警告 / 低電閾值",
    L"無感測器",
    L"不支援 / 未知",
    L"不支援",
    L"相對容量模式",
    L"短時備用 (UPS等)",
    L"不可充電電池",

    L"鋰聚合物",
    L"鋰離子",
    L"磷酸鐵鋰",
    L"鎳氫電池",
    L"鎳鎘電池",
    L"鉛酸電池",

    L"%u (相對值)",
    L"%u小時%u分鐘",
    L"%u小時",
    L"%u分鐘",
    L"%04u-%02u-%02u",

    L"[BatteryInfo 報告] ",
    L"電池: 未偵測到\r\n",
    L"電源狀態: ",
    L"電源計畫: ",
    L"目標電池: #%zu / %zu\r\n",
    L"型號 / 製造商: ",
    L"健康度: %.1f%% (%ls) / 損耗率: %.1f%%\r\n",
    L"滿充容量 / 設計容量: ",
    L"目前電量: ",
    L"狀態: ",
    L"循環次數: %u 次\r\n",
    L"循環次數: 未取得 / 0 次\r\n",
    L"電池類型: ",
    L"溫度: %.1f ℃\r\n",
    L"序號: ",
    L" (省電模式已開啟)"
};

constexpr LocalizedStrings kKorean = {
    L"KO",
    L"한국어",
    L"Malgun Gothic",

    L"업데이트 ",
    L"자동: 켜짐",
    L"자동: 꺼짐",
    L"복사",
    L"복사됨",
    L"새로고침",

    L"배터리가 감지되지 않았습니다",
    L"데스크톱 PC이거나 배터리가 분리된 상태입니다.",
    L"전원 상태",
    L"AC 전원 연결됨",
    L"알 수 없음",
    L"전원 관리 옵션",

    L"배터리 %zu",

    L"배터리 성능 상태 (설계 용량 대비)",
    L"노화율 %.1f%%",
    L"매우 좋음",
    L"좋음",
    L"보통",
    L"노화됨",
    L"교체 권장",
    L"판별 불가",
    L"감소된 용량: -%.2f Wh",
    L"감소분: -%lld",
    L"노화 없음",
    L"설계 용량 이상",
    L"사이클 횟수: %ls회",
    L"사이클 횟수: 미지원 / 0회",
    L"완전 충전 %ls  /  설계 용량 %ls",
    L"계산 불가",
    L"배터리에서 설계 용량 또는 완전 충전 용량을 가져올 수 없습니다.",

    L"현재 배터리 잔량",
    L"완충까지 약 %ls (예상)",
    L"약 %ls 남음",
    L"약 %ls 남음 (예상)",
    L"완전 충전됨",
    L"충전 일시 중지 (배터리 보호 등)",
    L"완충 시간 계산 중...",
    L"남은 시간 계산 중...",
    L"남은 시간: 알 수 없음",

    L"전원 및 충·방전 상태",
    L"절약 모드",
    L"충전 중 (AC 연결)",
    L"배터리 사용 중",
    L"완충 (AC 연결)",
    L"AC 연결・대기 중",
    L"배터리 부족 경고",
    L"상태 알 수 없음",
    L"충전 전력",
    L"소비 전력",
    L"충·방전 없음",
    L"전력 미지원",
    L"전압 %.2f V",
    L"전압 알 수 없음",

    L"상세 정보",
    L"▾ 접기",
    L"▸ 상세 보기",
    L"제조사",
    L"모델 / 장치",
    L"배터리 종류",
    L"일련번호",
    L"전원 옵션",
    L"배터리 온도",
    L"제조일자",
    L"경고 / 위험 잔량",
    L"센서 미지원",
    L"미지원 / 알 수 없음",
    L"미지원",
    L"상대 용량 모드",
    L"단시간용 (UPS 등)",
    L"비충전식 배터리",

    L"리튬 폴리머",
    L"리튬 이온",
    L"리튬인산철",
    L"니켈수소",
    L"니켈카드뮴",
    L"납축전지",

    L"%u (상대값)",
    L"%u시간 %u분",
    L"%u시간",
    L"%u분",
    L"%04u-%02u-%02u",

    L"[BatteryInfo 리포트] ",
    L"배터리: 감지되지 않음\r\n",
    L"전원 상태: ",
    L"전원 관리 옵션: ",
    L"대상 배터리: #%zu / %zu\r\n",
    L"모델 / 제조사: ",
    L"성능 상태: %.1f%% (%ls) / 노화율: %.1f%%\r\n",
    L"완전 충전 / 설계 용량: ",
    L"현재 잔량: ",
    L"상태: ",
    L"사이클 횟수: %u회\r\n",
    L"사이클 횟수: 미지원 / 0회\r\n",
    L"배터리 종류: ",
    L"온도: %.1f ℃\r\n",
    L"일련번호: ",
    L" (배터리 절약 모드 켜짐)"
};

} // namespace

Language DetectSystemLanguage() {
    LANGID langId = GetUserDefaultUILanguage();
    WORD primary = PRIMARYLANGID(langId);
    WORD sub = SUBLANGID(langId);

    switch (primary) {
        case LANG_JAPANESE:
            return Language::Japanese;
        case LANG_KOREAN:
            return Language::Korean;
        case LANG_CHINESE:
            if (sub == SUBLANG_CHINESE_TRADITIONAL ||
                sub == SUBLANG_CHINESE_HONGKONG ||
                sub == SUBLANG_CHINESE_MACAU) {
                return Language::ChineseTraditional;
            }
            return Language::ChineseSimplified;
        default:
            return Language::English;
    }
}

bool TryParseLanguageArg(const wchar_t* cmdLine, Language& outLang) {
    if (!cmdLine || !*cmdLine) return false;
    std::wstring s(cmdLine);
    for (auto& ch : s) {
        ch = static_cast<wchar_t>(std::towlower(ch));
    }

    size_t pos = s.find(L"--lang=");
    if (pos == std::wstring::npos) return false;

    size_t valStart = pos + 7;
    size_t valEnd = valStart;
    while (valEnd < s.size() && !std::iswspace(s[valEnd]) && s[valEnd] != L'"') {
        ++valEnd;
    }
    std::wstring code = s.substr(valStart, valEnd - valStart);
    if (code == L"en" || code == L"en-us") {
        outLang = Language::English;
        return true;
    }
    if (code == L"ja" || code == L"ja-jp" || code == L"jp") {
        outLang = Language::Japanese;
        return true;
    }
    if (code == L"zh" || code == L"zh-cn" || code == L"zh-hans") {
        outLang = Language::ChineseSimplified;
        return true;
    }
    if (code == L"zh-tw" || code == L"zh-hk" || code == L"zh-hant") {
        outLang = Language::ChineseTraditional;
        return true;
    }
    if (code == L"ko" || code == L"ko-kr") {
        outLang = Language::Korean;
        return true;
    }
    return false;
}

const LocalizedStrings& GetStrings(Language lang) {
    switch (lang) {
        case Language::Japanese:           return kJapanese;
        case Language::ChineseSimplified:  return kChineseSimplified;
        case Language::ChineseTraditional: return kChineseTraditional;
        case Language::Korean:             return kKorean;
        case Language::English:
        default:                           return kEnglish;
    }
}

} // namespace binfo
