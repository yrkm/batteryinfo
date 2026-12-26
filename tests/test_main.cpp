// SPDX-License-Identifier: MIT
#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "battery_info.h"
#include "i18n.h"

namespace {

int g_failed = 0;
int g_passed = 0;

void Check(bool cond, const char* expr, int line) {
    if (cond) {
        ++g_passed;
    } else {
        ++g_failed;
        std::fprintf(stderr, "[FAIL] line %d: %s\n", line, expr);
    }
}

#define EXPECT_TRUE(x) Check((x), #x, __LINE__)
#define EXPECT_EQ(a, b) Check(((a) == (b)), #a " == " #b, __LINE__)
#define EXPECT_NEAR(a, b, eps) Check((std::fabs((a) - (b)) <= (eps)), #a " ~= " #b, __LINE__)

void TestHealthClassificationAndClamping() {
    using namespace binfo;

    EXPECT_EQ(ClassifyHealth(100.0), HealthGrade::Excellent);
    EXPECT_EQ(ClassifyHealth(90.0), HealthGrade::Excellent);
    EXPECT_EQ(ClassifyHealth(89.9), HealthGrade::Good);
    EXPECT_EQ(ClassifyHealth(80.0), HealthGrade::Good);
    EXPECT_EQ(ClassifyHealth(79.9), HealthGrade::Fair);
    EXPECT_EQ(ClassifyHealth(70.0), HealthGrade::Fair);
    EXPECT_EQ(ClassifyHealth(69.9), HealthGrade::Poor);
    EXPECT_EQ(ClassifyHealth(50.0), HealthGrade::Poor);
    EXPECT_EQ(ClassifyHealth(49.9), HealthGrade::Replace);

    // Standard wear case
    {
        BatteryRecord r{};
        r.hasDesignedCapacity = true;
        r.designedCapacity = 48010;
        r.hasFullChargedCapacity = true;
        r.fullChargedCapacity = 41680;
        ComputeHealthMetrics(r);
        EXPECT_TRUE(r.hasHealth);
        EXPECT_NEAR(r.healthPercent, 86.815, 0.01);
        EXPECT_NEAR(r.wearPercent, 13.185, 0.01);
        EXPECT_EQ(r.lostCapacity, 6330);
        EXPECT_EQ(r.healthGrade, HealthGrade::Good);
    }

    // Over-design capacity (new battery reporting Full > Design) must clamp to 100% / 0% wear
    {
        BatteryRecord r{};
        r.hasDesignedCapacity = true;
        r.designedCapacity = 50000;
        r.hasFullChargedCapacity = true;
        r.fullChargedCapacity = 51500;
        ComputeHealthMetrics(r);
        EXPECT_TRUE(r.hasHealth);
        EXPECT_NEAR(r.healthPercent, 100.0, 1e-6);
        EXPECT_NEAR(r.wearPercent, 0.0, 1e-6);
        EXPECT_EQ(r.lostCapacity, -1500);
        EXPECT_EQ(r.healthGrade, HealthGrade::Excellent);
    }

    // Zero design capacity must not divide by zero
    {
        BatteryRecord r{};
        r.hasDesignedCapacity = true;
        r.designedCapacity = 0;
        r.hasFullChargedCapacity = true;
        r.fullChargedCapacity = 40000;
        ComputeHealthMetrics(r);
        EXPECT_TRUE(!r.hasHealth);
        EXPECT_EQ(r.healthGrade, HealthGrade::Unknown);
    }
}

void TestEstimatedTimeResolution() {
    using namespace binfo;

    // 1. Discharging: prefers driver value
    {
        BatteryRecord r{};
        r.discharging = true;
        r.hasCurrentCapacity = true;
        r.currentCapacity = 30000;
        r.hasRate = true;
        r.rateMw = -10000;
        ResolveEstimatedTime(r, true, 7200, 5400);
        EXPECT_TRUE(r.hasEstimatedSeconds);
        EXPECT_EQ(r.estimatedSeconds, 7200u);
        EXPECT_TRUE(!r.estimatedIsToFull);
        EXPECT_TRUE(!r.estimatedIsCalculated);
    }

    // 2. Discharging: falls back to OS BatteryLifeTime when driver is unavailable
    {
        BatteryRecord r{};
        r.discharging = true;
        ResolveEstimatedTime(r, false, 0, 5400);
        EXPECT_TRUE(r.hasEstimatedSeconds);
        EXPECT_EQ(r.estimatedSeconds, 5400u);
        EXPECT_TRUE(!r.estimatedIsToFull);
        EXPECT_TRUE(!r.estimatedIsCalculated);
    }

    // 3. Discharging: falls back to linear calculation when both driver and OS are unknown
    {
        BatteryRecord r{};
        r.discharging = true;
        r.hasCurrentCapacity = true;
        r.currentCapacity = 20000;
        r.hasRate = true;
        r.rateMw = -10000; // 2 hours
        ResolveEstimatedTime(r, false, 0, BATTERY_LIFE_UNKNOWN);
        EXPECT_TRUE(r.hasEstimatedSeconds);
        EXPECT_EQ(r.estimatedSeconds, 7200u);
        EXPECT_TRUE(!r.estimatedIsToFull);
        EXPECT_TRUE(r.estimatedIsCalculated);
    }

    // 4. Charging: calculates time-to-full when rate > 500 mW and never mislabels driver discharge estimate
    {
        BatteryRecord r{};
        r.charging = true;
        r.hasFullChargedCapacity = true;
        r.fullChargedCapacity = 40000;
        r.hasCurrentCapacity = true;
        r.currentCapacity = 30000; // 10,000 mWh remaining
        r.hasRate = true;
        r.rateMw = 20000; // 0.5 hours = 1800s
        ResolveEstimatedTime(r, true, 9999, 8888);
        EXPECT_TRUE(r.hasEstimatedSeconds);
        EXPECT_EQ(r.estimatedSeconds, 1800u);
        EXPECT_TRUE(r.estimatedIsToFull);
        EXPECT_TRUE(r.estimatedIsCalculated);
    }

    // 5. Charging with trickle rate <= 500 mW: must NOT show driver discharge time as "remaining"
    {
        BatteryRecord r{};
        r.charging = true;
        r.hasFullChargedCapacity = true;
        r.fullChargedCapacity = 40000;
        r.hasCurrentCapacity = true;
        r.currentCapacity = 39800;
        r.hasRate = true;
        r.rateMw = 300;
        ResolveEstimatedTime(r, true, 9999, 8888);
        EXPECT_TRUE(!r.hasEstimatedSeconds);
    }

    // 6. Idle / Full on AC: no estimated time
    {
        BatteryRecord r{};
        r.acOnline = true;
        ResolveEstimatedTime(r, true, 3600, 3600);
        EXPECT_TRUE(!r.hasEstimatedSeconds);
    }
}

void TestFormattingAndI18n() {
    using namespace binfo;

    EXPECT_EQ(FormatDurationLocalized(3600, Language::English), std::wstring(L"1h"));
    EXPECT_EQ(FormatDurationLocalized(5400, Language::English), std::wstring(L"1h 30m"));
    EXPECT_EQ(FormatDurationLocalized(120, Language::English), std::wstring(L"2m"));
    EXPECT_EQ(FormatDurationLocalized(5400, Language::Japanese), std::wstring(L"1時間30分"));
    EXPECT_EQ(FormatDurationLocalized(600, Language::Japanese), std::wstring(L"10分"));

    EXPECT_EQ(FormatCapacityShort(48010, false), std::wstring(L"48.01 Wh"));
    EXPECT_EQ(FormatCapacityShort(85, true), std::wstring(L"85"));

    EXPECT_EQ(FormatChemistryDisplay(L"LiP", Language::English), std::wstring(L"Li-Polymer (LiP)"));
    EXPECT_EQ(FormatChemistryDisplay(L"LION", Language::Japanese), std::wstring(L"リチウムイオン (LION)"));
    EXPECT_EQ(FormatChemistryDisplay(L"", Language::English), std::wstring(L"Unknown"));

    BatteryRecord rec{};
    rec.hasManufactureDate = true;
    rec.mfgYear = 2025;
    rec.mfgMonth = 3;
    rec.mfgDay = 9;
    EXPECT_EQ(FormatManufactureDate(rec, Language::English), std::wstring(L"2025-03-09"));
    EXPECT_EQ(FormatManufactureDate(rec, Language::Japanese), std::wstring(L"2025年03月09日"));

    Language parsed = Language::English;
    EXPECT_TRUE(TryParseLanguageArg(L"--lang=ja", parsed) && parsed == Language::Japanese);
    EXPECT_TRUE(TryParseLanguageArg(L"foo --lang=zh-cn bar", parsed) && parsed == Language::ChineseSimplified);
    EXPECT_TRUE(TryParseLanguageArg(L"--lang=ZH-TW", parsed) && parsed == Language::ChineseTraditional);
    EXPECT_TRUE(TryParseLanguageArg(L"--lang=ko", parsed) && parsed == Language::Korean);
    EXPECT_TRUE(TryParseLanguageArg(L"--lang=en", parsed) && parsed == Language::English);
    EXPECT_TRUE(!TryParseLanguageArg(L"--lang=invalid", parsed));
    EXPECT_TRUE(!TryParseLanguageArg(L"", parsed));

    // Runtime check that every language enum maps to valid strings
    for (int i = 0; i < static_cast<int>(Language::Count); ++i) {
        const auto& s = GetStrings(static_cast<Language>(i));
        EXPECT_TRUE(s.shortCode != nullptr && s.shortCode[0] != L'\0');
        EXPECT_TRUE(s.nativeName != nullptr && s.nativeName[0] != L'\0');
        EXPECT_TRUE(s.uiFontName != nullptr && s.uiFontName[0] != L'\0');
    }
}

} // namespace

int main() {
    TestHealthClassificationAndClamping();
    TestEstimatedTimeResolution();
    TestFormattingAndI18n();

    std::printf("Tests finished: %d passed, %d failed.\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
