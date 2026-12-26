// SPDX-License-Identifier: MIT
#include "i18n.h"

#include <cwctype>
#include <string>

namespace binfo {

namespace {

constexpr LocalizedStrings kEnglish = {
    .shortCode = L"EN",
    .nativeName = L"English",
    .uiFontName = L"Segoe UI",

    .updatedPrefix = L"Updated ",
    .btnAutoOn = L"Auto: ON",
    .btnAutoOff = L"Auto: OFF",
    .btnCopy = L"Copy",
    .btnCopied = L"Copied",
    .btnRefresh = L"Refresh",

    .noBatteryTitle = L"No Battery Detected",
    .noBatteryDesc = L"This appears to be a desktop PC or the battery is currently removed.",
    .powerStatusLabel = L"Power Status",
    .acConnected = L"AC Power Connected",
    .unknown = L"Unknown",
    .activePowerPlan = L"Power Plan",

    .batteryTabFmt = L"Battery %zu",

    .healthSectionTitle = L"Battery Health (vs. Design Capacity)",
    .wearBadgeFmt = L"Wear %.1f%%",
    .gradeExcellent = L"Excellent",
    .gradeGood = L"Good",
    .gradeFair = L"Fair",
    .gradePoor = L"Degraded",
    .gradeReplace = L"Replace Soon",
    .gradeUnknown = L"Unavailable",
    .lostCapacityFmt = L"Capacity Lost: -%.2f Wh",
    .lostRelativeFmt = L"Capacity Lost: -%lld",
    .noWearText = L"No capacity loss",
    .asNewText = L"At or above design",
    .cycleCountFmt = L"Cycle Count: %ls",
    .cycleUnknown = L"Cycle Count: N/A (0)",
    .capSummaryFmt = L"Full %ls  /  Design %ls",
    .healthUnavailable = L"Unavailable",
    .healthUnavailableDesc = L"Could not read design or full-charge capacity from the battery.",

    .chargeSectionTitle = L"Current Charge",
    .estToFullFmt = L"Full in ~%ls (est.)",
    .estRemainFmt = L"~%ls remaining",
    .estRemainCalcFmt = L"~%ls remaining (est.)",
    .stateDescFull = L"Fully charged",
    .stateDescPaused = L"Charging paused (battery protection)",
    .stateDescChargingCalc = L"Estimating time to full...",
    .stateDescDischargingCalc = L"Estimating remaining time...",
    .stateDescTimeUnknown = L"Remaining time: Unknown",

    .powerSectionTitle = L"Power & Rate",
    .batterySaverOn = L"Saver ON",
    .stateCharging = L"Charging (AC)",
    .stateDischarging = L"On Battery",
    .stateFullOnAc = L"Full (AC)",
    .statePausedOnAc = L"AC Connected (Idle)",
    .stateCritical = L"Critical Low",
    .stateUnknown = L"Unknown",
    .rateSubCharging = L"Charging",
    .rateSubDischarging = L"Discharging",
    .rateSubIdle = L"Idle",
    .rateSubUnknown = L"Rate N/A",
    .voltageFmt = L"Voltage %.2f V",
    .voltageUnknown = L"Voltage N/A",

    .detailsSectionTitle = L"Details",
    .detailsCollapse = L"▾ Hide",
    .detailsExpand = L"▸ Show Details",
    .kvManufacturer = L"Manufacturer",
    .kvModel = L"Model / Device",
    .kvChemistry = L"Chemistry",
    .kvSerial = L"Serial Number",
    .kvPowerPlan = L"Power Plan",
    .kvTemperature = L"Temperature",
    .kvMfgDate = L"Mfg. Date",
    .kvAlerts = L"Alert Thresholds",
    .sensorUnsupported = L"No sensor",
    .unsupportedOrUnknown = L"N/A",
    .unsupported = L"N/A",
    .badgeRelative = L"Relative Scale",
    .badgeShortTerm = L"Short-Term (UPS)",
    .badgeNonRechargeable = L"Non-Rechargeable",

    .chemLiPo = L"Li-Polymer",
    .chemLiIon = L"Li-Ion",
    .chemLiFe = L"LiFePO4",
    .chemNiMH = L"NiMH",
    .chemNiCd = L"NiCd",
    .chemPbAc = L"Lead-Acid",

    .relativeUnitFmt = L"%u (rel.)",
    .durHoursMinsFmt = L"%uh %um",
    .durHoursFmt = L"%uh",
    .durMinsFmt = L"%um",
    .dateFmt = L"%04u-%02u-%02u",

    .clipHeader = L"[BatteryInfo Report] ",
    .clipNoBattery = L"Battery: Not detected\r\n",
    .clipPowerStatus = L"Power Status: ",
    .clipPowerPlan = L"Power Plan: ",
    .clipBatteryTargetFmt = L"Battery: #%zu / %zu\r\n",
    .clipModelVendor = L"Model / Manufacturer: ",
    .clipHealthFmt = L"Health: %.1f%% (%ls) / Wear: %.1f%%\r\n",
    .clipFullDesign = L"Full / Design Capacity: ",
    .clipCurrentCharge = L"Current Charge: ",
    .clipStatus = L"Status: ",
    .clipCycleFmt = L"Cycle Count: %u\r\n",
    .clipCycleUnknown = L"Cycle Count: N/A (0)\r\n",
    .clipChemistry = L"Chemistry: ",
    .clipTemperatureFmt = L"Temperature: %.1f °C\r\n",
    .clipSerial = L"Serial Number: ",
    .clipSaverSuffix = L" (Battery Saver ON)"
};

constexpr LocalizedStrings kJapanese = {
    .shortCode = L"JA",
    .nativeName = L"日本語",
    .uiFontName = L"Yu Gothic UI",

    .updatedPrefix = L"更新 ",
    .btnAutoOn = L"自動: ON",
    .btnAutoOff = L"自動: OFF",
    .btnCopy = L"コピー",
    .btnCopied = L"コピー済",
    .btnRefresh = L"更新",

    .noBatteryTitle = L"バッテリーが検出されませんでした",
    .noBatteryDesc = L"デスクトップPC、またはバッテリーが取り外されている環境です。",
    .powerStatusLabel = L"電源状態",
    .acConnected = L"AC電源に接続中",
    .unknown = L"不明",
    .activePowerPlan = L"現在の電源プラン",

    .batteryTabFmt = L"バッテリー %zu",

    .healthSectionTitle = L"バッテリー健全度（新品時の設計容量比）",
    .wearBadgeFmt = L"劣化率 %.1f%%",
    .gradeExcellent = L"非常に良好",
    .gradeGood = L"良好",
    .gradeFair = L"やや劣化",
    .gradePoor = L"劣化あり",
    .gradeReplace = L"交換推奨",
    .gradeUnknown = L"判定不可",
    .lostCapacityFmt = L"失われた容量: -%.2f Wh",
    .lostRelativeFmt = L"減少分: -%lld",
    .noWearText = L"劣化なし",
    .asNewText = L"新品時と同等以上",
    .cycleCountFmt = L"充放電回数: %ls 回",
    .cycleUnknown = L"充放電回数: 未取得 / 0 回",
    .capSummaryFmt = L"満充電容量 %ls  /  新品時設計 %ls",
    .healthUnavailable = L"算出不可",
    .healthUnavailableDesc = L"バッテリーから設計容量または満充電容量を取得できませんでした。",

    .chargeSectionTitle = L"現在の充電残量",
    .estToFullFmt = L"満充電まで 約%ls（目安）",
    .estRemainFmt = L"残り駆動 約%ls",
    .estRemainCalcFmt = L"残り駆動 約%ls（目安）",
    .stateDescFull = L"満充電状態です",
    .stateDescPaused = L"充電停止中（バッテリー保護など）",
    .stateDescChargingCalc = L"充電時間を計測中...",
    .stateDescDischargingCalc = L"残り時間を計測中...",
    .stateDescTimeUnknown = L"残り時間: 不明",

    .powerSectionTitle = L"電源・充放電状態",
    .batterySaverOn = L"省電力ON",
    .stateCharging = L"充電中（AC接続）",
    .stateDischarging = L"バッテリー駆動",
    .stateFullOnAc = L"満充電（AC接続）",
    .statePausedOnAc = L"AC接続・充電待機",
    .stateCritical = L"残量低下（警告）",
    .stateUnknown = L"状態不明",
    .rateSubCharging = L"充電電力",
    .rateSubDischarging = L"消費電力",
    .rateSubIdle = L"充放電なし",
    .rateSubUnknown = L"電力未取得",
    .voltageFmt = L"電圧 %.2f V",
    .voltageUnknown = L"電圧 不明",

    .detailsSectionTitle = L"詳細情報",
    .detailsCollapse = L"▾ 折りたたむ",
    .detailsExpand = L"▸ 詳細を表示",
    .kvManufacturer = L"メーカー",
    .kvModel = L"型番 / デバイス",
    .kvChemistry = L"電池の種類",
    .kvSerial = L"シリアル番号",
    .kvPowerPlan = L"電源プラン",
    .kvTemperature = L"バッテリー温度",
    .kvMfgDate = L"製造年月日",
    .kvAlerts = L"警告 / 危険残量",
    .sensorUnsupported = L"センサー非対応",
    .unsupportedOrUnknown = L"非対応 / 不明",
    .unsupported = L"非対応",
    .badgeRelative = L"相対容量スケール",
    .badgeShortTerm = L"短時間用 (UPS等)",
    .badgeNonRechargeable = L"非充電式バッテリー",

    .chemLiPo = L"リチウムポリマー",
    .chemLiIon = L"リチウムイオン",
    .chemLiFe = L"リン酸鉄リチウム",
    .chemNiMH = L"ニッケル水素",
    .chemNiCd = L"ニッカド",
    .chemPbAc = L"鉛蓄電池",

    .relativeUnitFmt = L"%u (相対値)",
    .durHoursMinsFmt = L"%u時間%u分",
    .durHoursFmt = L"%u時間",
    .durMinsFmt = L"%u分",
    .dateFmt = L"%04u年%02u月%02u日",

    .clipHeader = L"[BatteryInfo レポート] ",
    .clipNoBattery = L"バッテリー: 検出されませんでした\r\n",
    .clipPowerStatus = L"電源状態: ",
    .clipPowerPlan = L"電源プラン: ",
    .clipBatteryTargetFmt = L"対象バッテリー: #%zu / %zu\r\n",
    .clipModelVendor = L"モデル / メーカー: ",
    .clipHealthFmt = L"健全度: %.1f%% (%ls) / 劣化率: %.1f%%\r\n",
    .clipFullDesign = L"満充電容量 / 設計容量: ",
    .clipCurrentCharge = L"現在の残量: ",
    .clipStatus = L"状態: ",
    .clipCycleFmt = L"充放電回数: %u 回\r\n",
    .clipCycleUnknown = L"充放電回数: 未取得/0回\r\n",
    .clipChemistry = L"バッテリー種類: ",
    .clipTemperatureFmt = L"温度: %.1f ℃\r\n",
    .clipSerial = L"シリアル番号: ",
    .clipSaverSuffix = L" (省電力モードON)"
};

constexpr LocalizedStrings kChineseSimplified = {
    .shortCode = L"简中",
    .nativeName = L"简体中文",
    .uiFontName = L"Microsoft YaHei UI",

    .updatedPrefix = L"更新 ",
    .btnAutoOn = L"自动: 开",
    .btnAutoOff = L"自动: 关",
    .btnCopy = L"复制",
    .btnCopied = L"已复制",
    .btnRefresh = L"刷新",

    .noBatteryTitle = L"未检测到电池",
    .noBatteryDesc = L"当前可能是台式电脑，或电池已被移除。",
    .powerStatusLabel = L"电源状态",
    .acConnected = L"已连接交流电源",
    .unknown = L"未知",
    .activePowerPlan = L"电源计划",

    .batteryTabFmt = L"电池 %zu",

    .healthSectionTitle = L"电池健康度（相对设计容量）",
    .wearBadgeFmt = L"损耗率 %.1f%%",
    .gradeExcellent = L"极佳",
    .gradeGood = L"良好",
    .gradeFair = L"轻微损耗",
    .gradePoor = L"明显损耗",
    .gradeReplace = L"建议更换",
    .gradeUnknown = L"无法评估",
    .lostCapacityFmt = L"已损耗容量: -%.2f Wh",
    .lostRelativeFmt = L"已损耗: -%lld",
    .noWearText = L"无损耗",
    .asNewText = L"等于或高于设计值",
    .cycleCountFmt = L"循环次数: %ls 次",
    .cycleUnknown = L"循环次数: 未获取 / 0 次",
    .capSummaryFmt = L"满充容量 %ls  /  设计容量 %ls",
    .healthUnavailable = L"无法计算",
    .healthUnavailableDesc = L"无法从电池读取设计容量或满充容量。",

    .chargeSectionTitle = L"当前电量",
    .estToFullFmt = L"充满约需 %ls（估算）",
    .estRemainFmt = L"剩余约 %ls",
    .estRemainCalcFmt = L"剩余约 %ls（估算）",
    .stateDescFull = L"已充满电",
    .stateDescPaused = L"已暂停充电（电池保护等）",
    .stateDescChargingCalc = L"正在估算充满时间...",
    .stateDescDischargingCalc = L"正在估算剩余时间...",
    .stateDescTimeUnknown = L"剩余时间: 未知",

    .powerSectionTitle = L"电源与充放电状态",
    .batterySaverOn = L"节电模式",
    .stateCharging = L"充电中（交流电源）",
    .stateDischarging = L"电池供电中",
    .stateFullOnAc = L"已充满（交流电源）",
    .statePausedOnAc = L"已接电源・待机",
    .stateCritical = L"电量严重不足",
    .stateUnknown = L"状态未知",
    .rateSubCharging = L"充电功率",
    .rateSubDischarging = L"放电功率",
    .rateSubIdle = L"无充放电",
    .rateSubUnknown = L"功率未知",
    .voltageFmt = L"电压 %.2f V",
    .voltageUnknown = L"电压 未知",

    .detailsSectionTitle = L"详细信息",
    .detailsCollapse = L"▾ 收起",
    .detailsExpand = L"▸ 展开详情",
    .kvManufacturer = L"制造商",
    .kvModel = L"型号 / 设备",
    .kvChemistry = L"电池类型",
    .kvSerial = L"序列号",
    .kvPowerPlan = L"电源计划",
    .kvTemperature = L"电池温度",
    .kvMfgDate = L"生产日期",
    .kvAlerts = L"警告 / 低电阈值",
    .sensorUnsupported = L"无传感器",
    .unsupportedOrUnknown = L"不支持 / 未知",
    .unsupported = L"不支持",
    .badgeRelative = L"相对容量模式",
    .badgeShortTerm = L"短时备用 (UPS等)",
    .badgeNonRechargeable = L"不可充电电池",

    .chemLiPo = L"锂聚合物",
    .chemLiIon = L"锂离子",
    .chemLiFe = L"磷酸铁锂",
    .chemNiMH = L"镍氢电池",
    .chemNiCd = L"镍镉电池",
    .chemPbAc = L"铅酸电池",

    .relativeUnitFmt = L"%u (相对值)",
    .durHoursMinsFmt = L"%u小时%u分钟",
    .durHoursFmt = L"%u小时",
    .durMinsFmt = L"%u分钟",
    .dateFmt = L"%04u-%02u-%02u",

    .clipHeader = L"[BatteryInfo 报告] ",
    .clipNoBattery = L"电池: 未检测到\r\n",
    .clipPowerStatus = L"电源状态: ",
    .clipPowerPlan = L"电源计划: ",
    .clipBatteryTargetFmt = L"目标电池: #%zu / %zu\r\n",
    .clipModelVendor = L"型号 / 制造商: ",
    .clipHealthFmt = L"健康度: %.1f%% (%ls) / 损耗率: %.1f%%\r\n",
    .clipFullDesign = L"满充容量 / 设计容量: ",
    .clipCurrentCharge = L"当前电量: ",
    .clipStatus = L"状态: ",
    .clipCycleFmt = L"循环次数: %u 次\r\n",
    .clipCycleUnknown = L"循环次数: 未获取 / 0 次\r\n",
    .clipChemistry = L"电池类型: ",
    .clipTemperatureFmt = L"温度: %.1f ℃\r\n",
    .clipSerial = L"序列号: ",
    .clipSaverSuffix = L" (节电模式已开启)"
};

constexpr LocalizedStrings kChineseTraditional = {
    .shortCode = L"繁中",
    .nativeName = L"繁體中文",
    .uiFontName = L"Microsoft JhengHei UI",

    .updatedPrefix = L"更新 ",
    .btnAutoOn = L"自動: 開",
    .btnAutoOff = L"自動: 關",
    .btnCopy = L"複製",
    .btnCopied = L"已複製",
    .btnRefresh = L"重新整理",

    .noBatteryTitle = L"未偵測到電池",
    .noBatteryDesc = L"目前可能為桌上型電腦，或電池已被移除。",
    .powerStatusLabel = L"電源狀態",
    .acConnected = L"已連接交流電源",
    .unknown = L"未知",
    .activePowerPlan = L"電源計畫",

    .batteryTabFmt = L"電池 %zu",

    .healthSectionTitle = L"電池健康度（相較設計容量）",
    .wearBadgeFmt = L"損耗率 %.1f%%",
    .gradeExcellent = L"極佳",
    .gradeGood = L"良好",
    .gradeFair = L"輕微損耗",
    .gradePoor = L"明顯損耗",
    .gradeReplace = L"建議更換",
    .gradeUnknown = L"無法評估",
    .lostCapacityFmt = L"已損耗容量: -%.2f Wh",
    .lostRelativeFmt = L"已損耗: -%lld",
    .noWearText = L"無損耗",
    .asNewText = L"等於或高於設計值",
    .cycleCountFmt = L"循環次數: %ls 次",
    .cycleUnknown = L"循環次數: 未取得 / 0 次",
    .capSummaryFmt = L"滿充容量 %ls  /  設計容量 %ls",
    .healthUnavailable = L"無法計算",
    .healthUnavailableDesc = L"無法從電池讀取設計容量或滿充容量。",

    .chargeSectionTitle = L"目前電量",
    .estToFullFmt = L"充滿約需 %ls（估算）",
    .estRemainFmt = L"剩餘約 %ls",
    .estRemainCalcFmt = L"剩餘約 %ls（估算）",
    .stateDescFull = L"已充滿電",
    .stateDescPaused = L"已暫停充電（電池保護等）",
    .stateDescChargingCalc = L"正在估算充滿時間...",
    .stateDescDischargingCalc = L"正在估算剩餘時間...",
    .stateDescTimeUnknown = L"剩餘時間: 未知",

    .powerSectionTitle = L"電源與充放電狀態",
    .batterySaverOn = L"省電模式",
    .stateCharging = L"充電中（交流電源）",
    .stateDischarging = L"電池供電中",
    .stateFullOnAc = L"已充滿（交流電源）",
    .statePausedOnAc = L"已接電源・待機",
    .stateCritical = L"電量嚴重不足",
    .stateUnknown = L"狀態未知",
    .rateSubCharging = L"充電功率",
    .rateSubDischarging = L"放電功率",
    .rateSubIdle = L"無充放電",
    .rateSubUnknown = L"功率未知",
    .voltageFmt = L"電壓 %.2f V",
    .voltageUnknown = L"電壓 未知",

    .detailsSectionTitle = L"詳細資訊",
    .detailsCollapse = L"▾ 收合",
    .detailsExpand = L"▸ 展開詳情",
    .kvManufacturer = L"製造商",
    .kvModel = L"型號 / 裝置",
    .kvChemistry = L"電池類型",
    .kvSerial = L"序號",
    .kvPowerPlan = L"電源計畫",
    .kvTemperature = L"電池溫度",
    .kvMfgDate = L"製造日期",
    .kvAlerts = L"警告 / 低電閾值",
    .sensorUnsupported = L"無感測器",
    .unsupportedOrUnknown = L"不支援 / 未知",
    .unsupported = L"不支援",
    .badgeRelative = L"相對容量模式",
    .badgeShortTerm = L"短時備用 (UPS等)",
    .badgeNonRechargeable = L"不可充電電池",

    .chemLiPo = L"鋰聚合物",
    .chemLiIon = L"鋰離子",
    .chemLiFe = L"磷酸鐵鋰",
    .chemNiMH = L"鎳氫電池",
    .chemNiCd = L"鎳鎘電池",
    .chemPbAc = L"鉛酸電池",

    .relativeUnitFmt = L"%u (相對值)",
    .durHoursMinsFmt = L"%u小時%u分鐘",
    .durHoursFmt = L"%u小時",
    .durMinsFmt = L"%u分鐘",
    .dateFmt = L"%04u-%02u-%02u",

    .clipHeader = L"[BatteryInfo 報告] ",
    .clipNoBattery = L"電池: 未偵測到\r\n",
    .clipPowerStatus = L"電源狀態: ",
    .clipPowerPlan = L"電源計畫: ",
    .clipBatteryTargetFmt = L"目標電池: #%zu / %zu\r\n",
    .clipModelVendor = L"型號 / 製造商: ",
    .clipHealthFmt = L"健康度: %.1f%% (%ls) / 損耗率: %.1f%%\r\n",
    .clipFullDesign = L"滿充容量 / 設計容量: ",
    .clipCurrentCharge = L"目前電量: ",
    .clipStatus = L"狀態: ",
    .clipCycleFmt = L"循環次數: %u 次\r\n",
    .clipCycleUnknown = L"循環次數: 未取得 / 0 次\r\n",
    .clipChemistry = L"電池類型: ",
    .clipTemperatureFmt = L"溫度: %.1f ℃\r\n",
    .clipSerial = L"序號: ",
    .clipSaverSuffix = L" (省電模式已開啟)"
};

constexpr LocalizedStrings kKorean = {
    .shortCode = L"KO",
    .nativeName = L"한국어",
    .uiFontName = L"Malgun Gothic",

    .updatedPrefix = L"업데이트 ",
    .btnAutoOn = L"자동: 켜짐",
    .btnAutoOff = L"자동: 꺼짐",
    .btnCopy = L"복사",
    .btnCopied = L"복사됨",
    .btnRefresh = L"새로고침",

    .noBatteryTitle = L"배터리가 감지되지 않았습니다",
    .noBatteryDesc = L"데스크톱 PC이거나 배터리가 분리된 상태입니다.",
    .powerStatusLabel = L"전원 상태",
    .acConnected = L"AC 전원 연결됨",
    .unknown = L"알 수 없음",
    .activePowerPlan = L"전원 관리 옵션",

    .batteryTabFmt = L"배터리 %zu",

    .healthSectionTitle = L"배터리 성능 상태 (설계 용량 대비)",
    .wearBadgeFmt = L"노화율 %.1f%%",
    .gradeExcellent = L"매우 좋음",
    .gradeGood = L"좋음",
    .gradeFair = L"보통",
    .gradePoor = L"노화됨",
    .gradeReplace = L"교체 권장",
    .gradeUnknown = L"판별 불가",
    .lostCapacityFmt = L"감소된 용량: -%.2f Wh",
    .lostRelativeFmt = L"감소분: -%lld",
    .noWearText = L"노화 없음",
    .asNewText = L"설계 용량 이상",
    .cycleCountFmt = L"사이클 횟수: %ls회",
    .cycleUnknown = L"사이클 횟수: 미지원 / 0회",
    .capSummaryFmt = L"완전 충전 %ls  /  설계 용량 %ls",
    .healthUnavailable = L"계산 불가",
    .healthUnavailableDesc = L"배터리에서 설계 용량 또는 완전 충전 용량을 가져올 수 없습니다.",

    .chargeSectionTitle = L"현재 배터리 잔량",
    .estToFullFmt = L"완충까지 약 %ls (예상)",
    .estRemainFmt = L"약 %ls 남음",
    .estRemainCalcFmt = L"약 %ls 남음 (예상)",
    .stateDescFull = L"완전 충전됨",
    .stateDescPaused = L"충전 일시 중지 (배터리 보호 등)",
    .stateDescChargingCalc = L"완충 시간 계산 중...",
    .stateDescDischargingCalc = L"남은 시간 계산 중...",
    .stateDescTimeUnknown = L"남은 시간: 알 수 없음",

    .powerSectionTitle = L"전원 및 충·방전 상태",
    .batterySaverOn = L"절약 모드",
    .stateCharging = L"충전 중 (AC 연결)",
    .stateDischarging = L"배터리 사용 중",
    .stateFullOnAc = L"완충 (AC 연결)",
    .statePausedOnAc = L"AC 연결・대기 중",
    .stateCritical = L"배터리 부족 경고",
    .stateUnknown = L"상태 알 수 없음",
    .rateSubCharging = L"충전 전력",
    .rateSubDischarging = L"소비 전력",
    .rateSubIdle = L"충·방전 없음",
    .rateSubUnknown = L"전력 미지원",
    .voltageFmt = L"전압 %.2f V",
    .voltageUnknown = L"전압 알 수 없음",

    .detailsSectionTitle = L"상세 정보",
    .detailsCollapse = L"▾ 접기",
    .detailsExpand = L"▸ 상세 보기",
    .kvManufacturer = L"제조사",
    .kvModel = L"모델 / 장치",
    .kvChemistry = L"배터리 종류",
    .kvSerial = L"일련번호",
    .kvPowerPlan = L"전원 옵션",
    .kvTemperature = L"배터리 온도",
    .kvMfgDate = L"제조일자",
    .kvAlerts = L"경고 / 위험 잔량",
    .sensorUnsupported = L"센서 미지원",
    .unsupportedOrUnknown = L"미지원 / 알 수 없음",
    .unsupported = L"미지원",
    .badgeRelative = L"상대 용량 모드",
    .badgeShortTerm = L"단시간용 (UPS 등)",
    .badgeNonRechargeable = L"비충전식 배터리",

    .chemLiPo = L"리튬 폴리머",
    .chemLiIon = L"리튬 이온",
    .chemLiFe = L"리튬인산철",
    .chemNiMH = L"니켈수소",
    .chemNiCd = L"니켈카드뮴",
    .chemPbAc = L"납축전지",

    .relativeUnitFmt = L"%u (상대값)",
    .durHoursMinsFmt = L"%u시간 %u분",
    .durHoursFmt = L"%u시간",
    .durMinsFmt = L"%u분",
    .dateFmt = L"%04u-%02u-%02u",

    .clipHeader = L"[BatteryInfo 리포트] ",
    .clipNoBattery = L"배터리: 감지되지 않음\r\n",
    .clipPowerStatus = L"전원 상태: ",
    .clipPowerPlan = L"전원 관리 옵션: ",
    .clipBatteryTargetFmt = L"대상 배터리: #%zu / %zu\r\n",
    .clipModelVendor = L"모델 / 제조사: ",
    .clipHealthFmt = L"성능 상태: %.1f%% (%ls) / 노화율: %.1f%%\r\n",
    .clipFullDesign = L"완전 충전 / 설계 용량: ",
    .clipCurrentCharge = L"현재 잔량: ",
    .clipStatus = L"상태: ",
    .clipCycleFmt = L"사이클 횟수: %u회\r\n",
    .clipCycleUnknown = L"사이클 횟수: 미지원 / 0회\r\n",
    .clipChemistry = L"배터리 종류: ",
    .clipTemperatureFmt = L"온도: %.1f ℃\r\n",
    .clipSerial = L"일련번호: ",
    .clipSaverSuffix = L" (배터리 절약 모드 켜짐)"
};

constexpr bool IsNonEmpty(const wchar_t* s) {
    return s != nullptr && s[0] != L'\0';
}

constexpr bool ValidateTable(const LocalizedStrings& s) {
    return IsNonEmpty(s.shortCode) && IsNonEmpty(s.nativeName) && IsNonEmpty(s.uiFontName) &&
           IsNonEmpty(s.updatedPrefix) && IsNonEmpty(s.btnAutoOn) && IsNonEmpty(s.btnAutoOff) &&
           IsNonEmpty(s.btnCopy) && IsNonEmpty(s.btnCopied) && IsNonEmpty(s.btnRefresh) &&
           IsNonEmpty(s.noBatteryTitle) && IsNonEmpty(s.noBatteryDesc) && IsNonEmpty(s.powerStatusLabel) &&
           IsNonEmpty(s.acConnected) && IsNonEmpty(s.unknown) && IsNonEmpty(s.activePowerPlan) &&
           IsNonEmpty(s.batteryTabFmt) &&
           IsNonEmpty(s.healthSectionTitle) && IsNonEmpty(s.wearBadgeFmt) &&
           IsNonEmpty(s.gradeExcellent) && IsNonEmpty(s.gradeGood) && IsNonEmpty(s.gradeFair) &&
           IsNonEmpty(s.gradePoor) && IsNonEmpty(s.gradeReplace) && IsNonEmpty(s.gradeUnknown) &&
           IsNonEmpty(s.lostCapacityFmt) && IsNonEmpty(s.lostRelativeFmt) &&
           IsNonEmpty(s.noWearText) && IsNonEmpty(s.asNewText) &&
           IsNonEmpty(s.cycleCountFmt) && IsNonEmpty(s.cycleUnknown) &&
           IsNonEmpty(s.capSummaryFmt) && IsNonEmpty(s.healthUnavailable) && IsNonEmpty(s.healthUnavailableDesc) &&
           IsNonEmpty(s.chargeSectionTitle) && IsNonEmpty(s.estToFullFmt) &&
           IsNonEmpty(s.estRemainFmt) && IsNonEmpty(s.estRemainCalcFmt) &&
           IsNonEmpty(s.stateDescFull) && IsNonEmpty(s.stateDescPaused) &&
           IsNonEmpty(s.stateDescChargingCalc) && IsNonEmpty(s.stateDescDischargingCalc) &&
           IsNonEmpty(s.stateDescTimeUnknown) &&
           IsNonEmpty(s.powerSectionTitle) && IsNonEmpty(s.batterySaverOn) &&
           IsNonEmpty(s.stateCharging) && IsNonEmpty(s.stateDischarging) &&
           IsNonEmpty(s.stateFullOnAc) && IsNonEmpty(s.statePausedOnAc) &&
           IsNonEmpty(s.stateCritical) && IsNonEmpty(s.stateUnknown) &&
           IsNonEmpty(s.rateSubCharging) && IsNonEmpty(s.rateSubDischarging) &&
           IsNonEmpty(s.rateSubIdle) && IsNonEmpty(s.rateSubUnknown) &&
           IsNonEmpty(s.voltageFmt) && IsNonEmpty(s.voltageUnknown) &&
           IsNonEmpty(s.detailsSectionTitle) && IsNonEmpty(s.detailsCollapse) && IsNonEmpty(s.detailsExpand) &&
           IsNonEmpty(s.kvManufacturer) && IsNonEmpty(s.kvModel) && IsNonEmpty(s.kvChemistry) &&
           IsNonEmpty(s.kvSerial) && IsNonEmpty(s.kvPowerPlan) && IsNonEmpty(s.kvTemperature) &&
           IsNonEmpty(s.kvMfgDate) && IsNonEmpty(s.kvAlerts) &&
           IsNonEmpty(s.sensorUnsupported) && IsNonEmpty(s.unsupportedOrUnknown) && IsNonEmpty(s.unsupported) &&
           IsNonEmpty(s.badgeRelative) && IsNonEmpty(s.badgeShortTerm) && IsNonEmpty(s.badgeNonRechargeable) &&
           IsNonEmpty(s.chemLiPo) && IsNonEmpty(s.chemLiIon) && IsNonEmpty(s.chemLiFe) &&
           IsNonEmpty(s.chemNiMH) && IsNonEmpty(s.chemNiCd) && IsNonEmpty(s.chemPbAc) &&
           IsNonEmpty(s.relativeUnitFmt) && IsNonEmpty(s.durHoursMinsFmt) &&
           IsNonEmpty(s.durHoursFmt) && IsNonEmpty(s.durMinsFmt) && IsNonEmpty(s.dateFmt) &&
           IsNonEmpty(s.clipHeader) && IsNonEmpty(s.clipNoBattery) && IsNonEmpty(s.clipPowerStatus) &&
           IsNonEmpty(s.clipPowerPlan) && IsNonEmpty(s.clipBatteryTargetFmt) && IsNonEmpty(s.clipModelVendor) &&
           IsNonEmpty(s.clipHealthFmt) && IsNonEmpty(s.clipFullDesign) && IsNonEmpty(s.clipCurrentCharge) &&
           IsNonEmpty(s.clipStatus) && IsNonEmpty(s.clipCycleFmt) && IsNonEmpty(s.clipCycleUnknown) &&
           IsNonEmpty(s.clipChemistry) && IsNonEmpty(s.clipTemperatureFmt) &&
           IsNonEmpty(s.clipSerial) && IsNonEmpty(s.clipSaverSuffix);
}

static_assert(ValidateTable(kEnglish), "kEnglish has missing or empty fields");
static_assert(ValidateTable(kJapanese), "kJapanese has missing or empty fields");
static_assert(ValidateTable(kChineseSimplified), "kChineseSimplified has missing or empty fields");
static_assert(ValidateTable(kChineseTraditional), "kChineseTraditional has missing or empty fields");
static_assert(ValidateTable(kKorean), "kKorean has missing or empty fields");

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
