// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "i18n.h"

namespace binfo {

enum class HealthGrade {
    Unknown,
    Excellent, // >= 90%
    Good,      // 80% - 89.9%
    Fair,      // 70% - 79.9%
    Poor,      // 50% - 69.9%
    Replace    // < 50%
};

enum class PowerStateKind {
    Unknown,
    Charging,
    Discharging,
    FullOnAc,
    PausedOnAc,
    Critical
};

struct BatteryRecord {
    int index = 0;
    std::wstring devicePath;

    // Basic info
    std::wstring deviceName;
    std::wstring manufacturer;
    std::wstring serialNumber;
    std::wstring uniqueId;
    std::wstring chemistryRaw;

    bool hasManufactureDate = false;
    uint16_t mfgYear = 0;
    uint8_t mfgMonth = 0;
    uint8_t mfgDay = 0;

    // Capability flags
    bool isSystemBattery = false;
    bool isRelativeCapacity = false;
    bool isShortTerm = false;
    bool isRechargeable = true;
    uint32_t capabilities = 0;

    // Capacity (usually mWh; relative units when isRelativeCapacity == true)
    bool hasDesignedCapacity = false;
    uint32_t designedCapacity = 0;
    bool hasFullChargedCapacity = false;
    uint32_t fullChargedCapacity = 0;
    bool hasCurrentCapacity = false;
    uint32_t currentCapacity = 0;

    // Alert thresholds
    uint32_t alertLow = 0;
    uint32_t alertWarning = 0;

    // Health, wear & charge percentage
    bool hasHealth = false;
    double healthPercent = 0.0;
    double wearPercent = 0.0;
    int64_t lostCapacity = 0;
    HealthGrade healthGrade = HealthGrade::Unknown;

    bool hasChargePercent = false;
    double chargePercent = 0.0;

    // Real-time power state
    uint32_t powerStateFlags = 0;
    PowerStateKind stateKind = PowerStateKind::Unknown;
    bool acOnline = false;
    bool charging = false;
    bool discharging = false;
    bool critical = false;

    bool hasVoltage = false;
    uint32_t voltageMv = 0;

    bool hasRate = false;
    int32_t rateMw = 0; // positive = charging, negative = discharging
    bool hasCurrentAmps = false;
    double currentAmps = 0.0;

    bool hasEstimatedSeconds = false;
    uint32_t estimatedSeconds = 0;
    bool estimatedIsToFull = false;
    bool estimatedIsCalculated = false;

    bool hasCycleCount = false;
    uint32_t cycleCount = 0;

    bool hasTemperature = false;
    double temperatureC = 0.0;
};

struct SystemPowerSnapshot {
    std::vector<BatteryRecord> batteries;
    bool acLineOnline = false;
    bool batterySaverOn = false;
    int osBatteryPercent = -1;
    std::wstring powerPlanName;
    std::wstring updatedTimeText;
};

SystemPowerSnapshot QuerySystemPowerSnapshot();

// Pure calculation helpers (also covered by unit tests)
HealthGrade ClassifyHealth(double healthPercent);
void ComputeHealthMetrics(BatteryRecord& rec);
void ResolveEstimatedTime(BatteryRecord& rec, bool hasDriverEstSec, uint32_t driverEstSec, uint32_t osLifeTimeSec);

// Localized formatting helpers
std::wstring HealthGradeLabel(HealthGrade grade, Language lang);
std::wstring PowerStateLabel(PowerStateKind kind, Language lang);
std::wstring FormatChemistryDisplay(const std::wstring& raw, Language lang);
std::wstring FormatManufactureDate(const BatteryRecord& rec, Language lang);
std::wstring FormatCapacityWh(uint32_t mwh, bool relative, Language lang);
std::wstring FormatCapacityShort(uint32_t mwh, bool relative);
std::wstring FormatDurationLocalized(uint32_t seconds, Language lang);
std::wstring BuildSummaryClipboardText(const SystemPowerSnapshot& snap, size_t selectedIndex, Language lang);

} // namespace binfo
