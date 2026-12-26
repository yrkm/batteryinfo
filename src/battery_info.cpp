// SPDX-License-Identifier: MIT
#include "battery_info.h"

#include <windows.h>
#include <winioctl.h>
#include <initguid.h>
#include <devguid.h>
#include <setupapi.h>
#include <batclass.h>
#include <powrprof.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwctype>

namespace binfo {

namespace {

struct ScopedHandle {
    HANDLE h = INVALID_HANDLE_VALUE;
    ~ScopedHandle() {
        if (h != INVALID_HANDLE_VALUE && h != nullptr) {
            CloseHandle(h);
        }
    }
    bool valid() const { return h != INVALID_HANDLE_VALUE && h != nullptr; }
};

struct ScopedDevInfo {
    HDEVINFO h = INVALID_HANDLE_VALUE;
    ~ScopedDevInfo() {
        if (h != INVALID_HANDLE_VALUE) {
            SetupDiDestroyDeviceInfoList(h);
        }
    }
    bool valid() const { return h != INVALID_HANDLE_VALUE; }
};

std::wstring TrimWhitespace(const std::wstring& s) {
    size_t start = 0;
    while (start < s.size() && (std::iswspace(s[start]) || s[start] == L'\0')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (std::iswspace(s[end - 1]) || s[end - 1] == L'\0')) {
        --end;
    }
    return s.substr(start, end - start);
}

std::wstring QueryBatteryString(HANDLE hBattery, ULONG tag, BATTERY_QUERY_INFORMATION_LEVEL level) {
    BATTERY_QUERY_INFORMATION bqi{};
    bqi.BatteryTag = tag;
    bqi.InformationLevel = level;

    wchar_t buf[256]{};
    DWORD bytesReturned = 0;
    if (DeviceIoControl(
            hBattery,
            IOCTL_BATTERY_QUERY_INFORMATION,
            &bqi,
            sizeof(bqi),
            buf,
            sizeof(buf) - sizeof(wchar_t),
            &bytesReturned,
            nullptr)) {
        size_t chars = bytesReturned / sizeof(wchar_t);
        if (chars > 255) chars = 255;
        buf[chars] = L'\0';
        return TrimWhitespace(std::wstring(buf));
    }
    return {};
}

HealthGrade ClassifyHealth(double healthPercent) {
    if (healthPercent >= 90.0) return HealthGrade::Excellent;
    if (healthPercent >= 80.0) return HealthGrade::Good;
    if (healthPercent >= 70.0) return HealthGrade::Fair;
    if (healthPercent >= 50.0) return HealthGrade::Poor;
    return HealthGrade::Replace;
}

std::wstring QueryActivePowerPlanName() {
    GUID* schemeGuid = nullptr;
    if (PowerGetActiveScheme(nullptr, &schemeGuid) != ERROR_SUCCESS || !schemeGuid) {
        return {};
    }

    DWORD bufSize = 0;
    std::wstring result;
    if (PowerReadFriendlyName(nullptr, schemeGuid, nullptr, nullptr, nullptr, &bufSize) == ERROR_SUCCESS && bufSize > 0) {
        std::vector<BYTE> buffer(bufSize, 0);
        if (PowerReadFriendlyName(nullptr, schemeGuid, nullptr, nullptr, buffer.data(), &bufSize) == ERROR_SUCCESS) {
            result = TrimWhitespace(std::wstring(reinterpret_cast<const wchar_t*>(buffer.data())));
        }
    }
    LocalFree(schemeGuid);
    return result;
}

std::wstring GetCurrentTimeString() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    wchar_t buf[32]{};
    swprintf_s(buf, L"%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
    return buf;
}

bool QuerySingleBattery(const std::wstring& devPath, int index, const SYSTEM_POWER_STATUS& sysPower, BatteryRecord& rec) {
    ScopedHandle hBattery;
    hBattery.h = CreateFileW(
        devPath.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    if (!hBattery.valid()) {
        hBattery.h = CreateFileW(
            devPath.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr);
        if (!hBattery.valid()) {
            return false;
        }
    }

    ULONG batteryTag = 0;
    ULONG wait = 0;
    DWORD bytesReturned = 0;
    if (!DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_TAG,
            &wait,
            sizeof(wait),
            &batteryTag,
            sizeof(batteryTag),
            &bytesReturned,
            nullptr) ||
        batteryTag == 0) {
        return false;
    }

    rec.index = index;
    rec.devicePath = devPath;

    BATTERY_QUERY_INFORMATION bqi{};
    bqi.BatteryTag = batteryTag;
    bqi.InformationLevel = BatteryInformation;

    BATTERY_INFORMATION bi{};
    if (DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_INFORMATION,
            &bqi,
            sizeof(bqi),
            &bi,
            sizeof(bi),
            &bytesReturned,
            nullptr)) {
        rec.capabilities = bi.Capabilities;
        rec.isSystemBattery = (bi.Capabilities & BATTERY_SYSTEM_BATTERY) != 0;
        rec.isRelativeCapacity = (bi.Capabilities & BATTERY_CAPACITY_RELATIVE) != 0;
        rec.isShortTerm = (bi.Capabilities & BATTERY_IS_SHORT_TERM) != 0;
        rec.isRechargeable = (bi.Technology == 1);

        if (bi.DesignedCapacity != 0 && bi.DesignedCapacity != BATTERY_UNKNOWN_CAPACITY) {
            rec.hasDesignedCapacity = true;
            rec.designedCapacity = bi.DesignedCapacity;
        }
        if (bi.FullChargedCapacity != 0 && bi.FullChargedCapacity != BATTERY_UNKNOWN_CAPACITY) {
            rec.hasFullChargedCapacity = true;
            rec.fullChargedCapacity = bi.FullChargedCapacity;
        }

        rec.alertLow = bi.DefaultAlert1;
        rec.alertWarning = bi.DefaultAlert2;

        if (bi.CycleCount > 0) {
            rec.hasCycleCount = true;
            rec.cycleCount = bi.CycleCount;
        }

        std::wstring chem;
        for (int i = 0; i < 4; ++i) {
            unsigned char c = bi.Chemistry[i];
            if (c == 0) break;
            if (c >= 0x20 && c < 0x7F) {
                chem.push_back(static_cast<wchar_t>(c));
            }
        }
        rec.chemistryRaw = TrimWhitespace(chem);

        if (rec.hasDesignedCapacity && rec.hasFullChargedCapacity && rec.designedCapacity > 0) {
            rec.hasHealth = true;
            rec.healthPercent = (static_cast<double>(rec.fullChargedCapacity) / static_cast<double>(rec.designedCapacity)) * 100.0;
            rec.wearPercent = std::max(0.0, 100.0 - rec.healthPercent);
            rec.lostCapacity = static_cast<int64_t>(rec.designedCapacity) - static_cast<int64_t>(rec.fullChargedCapacity);
            rec.healthGrade = ClassifyHealth(rec.healthPercent);
        }
    }

    rec.deviceName = QueryBatteryString(hBattery.h, batteryTag, BatteryDeviceName);
    rec.manufacturer = QueryBatteryString(hBattery.h, batteryTag, BatteryManufactureName);
    rec.serialNumber = QueryBatteryString(hBattery.h, batteryTag, BatterySerialNumber);
    rec.uniqueId = QueryBatteryString(hBattery.h, batteryTag, BatteryUniqueID);

    bqi.InformationLevel = BatteryManufactureDate;
    BATTERY_MANUFACTURE_DATE bmd{};
    if (DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_INFORMATION,
            &bqi,
            sizeof(bqi),
            &bmd,
            sizeof(bmd),
            &bytesReturned,
            nullptr)) {
        if (bmd.Year >= 1990 && bmd.Year <= 2100 && bmd.Month >= 1 && bmd.Month <= 12 && bmd.Day >= 1 && bmd.Day <= 31) {
            rec.hasManufactureDate = true;
            rec.mfgYear = bmd.Year;
            rec.mfgMonth = bmd.Month;
            rec.mfgDay = bmd.Day;
        }
    }

    bqi.InformationLevel = BatteryTemperature;
    ULONG tempTenthK = 0;
    if (DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_INFORMATION,
            &bqi,
            sizeof(bqi),
            &tempTenthK,
            sizeof(tempTenthK),
            &bytesReturned,
            nullptr)) {
        if (tempTenthK >= 2200 && tempTenthK <= 4000) {
            rec.hasTemperature = true;
            rec.temperatureC = (static_cast<double>(tempTenthK) / 10.0) - 273.15;
        }
    }

    BATTERY_WAIT_STATUS bws{};
    bws.BatteryTag = batteryTag;
    BATTERY_STATUS bs{};
    if (DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_STATUS,
            &bws,
            sizeof(bws),
            &bs,
            sizeof(bs),
            &bytesReturned,
            nullptr)) {
        rec.powerStateFlags = bs.PowerState;
        rec.acOnline = (bs.PowerState & BATTERY_POWER_ON_LINE) != 0;
        rec.charging = (bs.PowerState & BATTERY_CHARGING) != 0;
        rec.discharging = (bs.PowerState & BATTERY_DISCHARGING) != 0;
        rec.critical = (bs.PowerState & BATTERY_CRITICAL) != 0;

        if (bs.Capacity != BATTERY_UNKNOWN_CAPACITY) {
            rec.hasCurrentCapacity = true;
            rec.currentCapacity = bs.Capacity;
            if (rec.hasFullChargedCapacity && rec.fullChargedCapacity > 0) {
                rec.hasChargePercent = true;
                rec.chargePercent = std::clamp(
                    (static_cast<double>(rec.currentCapacity) / static_cast<double>(rec.fullChargedCapacity)) * 100.0,
                    0.0,
                    100.0);
            }
        }

        if (bs.Voltage != BATTERY_UNKNOWN_VOLTAGE && bs.Voltage > 0) {
            rec.hasVoltage = true;
            rec.voltageMv = bs.Voltage;
        }

        if (bs.Rate != static_cast<LONG>(BATTERY_UNKNOWN_RATE)) {
            rec.hasRate = true;
            int32_t rawRate = static_cast<int32_t>(bs.Rate);
            if (rec.discharging && rawRate > 0) {
                rawRate = -rawRate;
            } else if (rec.charging && rawRate < 0) {
                rawRate = -rawRate;
            }
            rec.rateMw = rawRate;

            if (rec.hasVoltage && rec.voltageMv > 0 && rawRate != 0) {
                rec.hasCurrentAmps = true;
                rec.currentAmps = std::abs(static_cast<double>(rawRate)) / static_cast<double>(rec.voltageMv);
            }
        }

        if (rec.critical) {
            rec.stateKind = PowerStateKind::Critical;
        } else if (rec.charging) {
            rec.stateKind = PowerStateKind::Charging;
        } else if (rec.discharging) {
            rec.stateKind = PowerStateKind::Discharging;
        } else if (rec.acOnline) {
            if (rec.hasChargePercent && rec.chargePercent >= 98.5) {
                rec.stateKind = PowerStateKind::FullOnAc;
            } else {
                rec.stateKind = PowerStateKind::PausedOnAc;
            }
        } else {
            rec.stateKind = PowerStateKind::Unknown;
        }
    }

    bqi.InformationLevel = BatteryEstimatedTime;
    bqi.AtRate = 0;
    ULONG estSeconds = BATTERY_UNKNOWN_TIME;
    if (DeviceIoControl(
            hBattery.h,
            IOCTL_BATTERY_QUERY_INFORMATION,
            &bqi,
            sizeof(bqi),
            &estSeconds,
            sizeof(estSeconds),
            &bytesReturned,
            nullptr)) {
        if (estSeconds != BATTERY_UNKNOWN_TIME && estSeconds > 0 && estSeconds < 360000) {
            rec.hasEstimatedSeconds = true;
            rec.estimatedSeconds = estSeconds;
            rec.estimatedIsToFull = false;
            rec.estimatedIsCalculated = false;
        }
    }

    if (!rec.hasEstimatedSeconds && rec.discharging &&
        sysPower.BatteryLifeTime != BATTERY_LIFE_UNKNOWN &&
        sysPower.BatteryLifeTime > 0 && sysPower.BatteryLifeTime < 360000) {
        rec.hasEstimatedSeconds = true;
        rec.estimatedSeconds = sysPower.BatteryLifeTime;
        rec.estimatedIsToFull = false;
        rec.estimatedIsCalculated = false;
    }

    if (!rec.hasEstimatedSeconds && rec.discharging && !rec.isRelativeCapacity &&
        rec.hasCurrentCapacity && rec.hasRate && rec.rateMw < -500) {
        double hours = static_cast<double>(rec.currentCapacity) / static_cast<double>(-rec.rateMw);
        uint32_t sec = static_cast<uint32_t>(std::round(hours * 3600.0));
        if (sec > 60 && sec < 360000) {
            rec.hasEstimatedSeconds = true;
            rec.estimatedSeconds = sec;
            rec.estimatedIsToFull = false;
            rec.estimatedIsCalculated = true;
        }
    }

    if (rec.charging && !rec.isRelativeCapacity &&
        rec.hasFullChargedCapacity && rec.hasCurrentCapacity &&
        rec.fullChargedCapacity > rec.currentCapacity &&
        rec.hasRate && rec.rateMw > 500) {
        double remainingMwh = static_cast<double>(rec.fullChargedCapacity - rec.currentCapacity);
        double hours = remainingMwh / static_cast<double>(rec.rateMw);
        uint32_t sec = static_cast<uint32_t>(std::round(hours * 3600.0));
        if (sec >= 60 && sec < 360000) {
            rec.hasEstimatedSeconds = true;
            rec.estimatedSeconds = sec;
            rec.estimatedIsToFull = true;
            rec.estimatedIsCalculated = true;
        }
    }

    return true;
}

} // namespace

SystemPowerSnapshot QuerySystemPowerSnapshot() {
    SystemPowerSnapshot snap{};
    snap.updatedTimeText = GetCurrentTimeString();
    snap.powerPlanName = QueryActivePowerPlanName();

    SYSTEM_POWER_STATUS sps{};
    if (GetSystemPowerStatus(&sps)) {
        snap.acLineOnline = (sps.ACLineStatus == 1);
        snap.batterySaverOn = (sps.SystemStatusFlag == 1);
        if (sps.BatteryLifePercent <= 100) {
            snap.osBatteryPercent = static_cast<int>(sps.BatteryLifePercent);
        }
    }

    ScopedDevInfo devInfo;
    devInfo.h = SetupDiGetClassDevsW(
        &GUID_DEVCLASS_BATTERY,
        nullptr,
        nullptr,
        DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);

    if (!devInfo.valid()) {
        return snap;
    }

    SP_DEVICE_INTERFACE_DATA did{};
    did.cbSize = sizeof(did);

    for (DWORD idx = 0; SetupDiEnumDeviceInterfaces(devInfo.h, nullptr, &GUID_DEVCLASS_BATTERY, idx, &did); ++idx) {
        DWORD requiredSize = 0;
        SetupDiGetDeviceInterfaceDetailW(devInfo.h, &did, nullptr, 0, &requiredSize, nullptr);
        if (requiredSize == 0) {
            continue;
        }

        std::vector<BYTE> detailBuf(requiredSize, 0);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(detailBuf.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

        if (SetupDiGetDeviceInterfaceDetailW(devInfo.h, &did, detail, requiredSize, nullptr, nullptr)) {
            BatteryRecord rec{};
            if (QuerySingleBattery(detail->DevicePath, static_cast<int>(snap.batteries.size()), sps, rec)) {
                snap.batteries.push_back(std::move(rec));
            }
        }
    }

    return snap;
}

std::wstring HealthGradeLabel(HealthGrade grade, Language lang) {
    const auto& tr = GetStrings(lang);
    switch (grade) {
        case HealthGrade::Excellent: return tr.gradeExcellent;
        case HealthGrade::Good:      return tr.gradeGood;
        case HealthGrade::Fair:      return tr.gradeFair;
        case HealthGrade::Poor:      return tr.gradePoor;
        case HealthGrade::Replace:   return tr.gradeReplace;
        default:                     return tr.gradeUnknown;
    }
}

std::wstring PowerStateLabel(PowerStateKind kind, Language lang) {
    const auto& tr = GetStrings(lang);
    switch (kind) {
        case PowerStateKind::Charging:    return tr.stateCharging;
        case PowerStateKind::Discharging: return tr.stateDischarging;
        case PowerStateKind::FullOnAc:    return tr.stateFullOnAc;
        case PowerStateKind::PausedOnAc:  return tr.statePausedOnAc;
        case PowerStateKind::Critical:    return tr.stateCritical;
        default:                          return tr.stateUnknown;
    }
}

std::wstring FormatChemistryDisplay(const std::wstring& raw, Language lang) {
    const auto& tr = GetStrings(lang);
    if (raw.empty()) {
        return tr.unknown;
    }
    std::wstring upper = raw;
    for (auto& ch : upper) {
        ch = static_cast<wchar_t>(std::towupper(ch));
    }
    const wchar_t* friendly = nullptr;
    if (upper == L"LIP" || upper == L"LIPO" || upper == L"LI-P") {
        friendly = tr.chemLiPo;
    } else if (upper == L"LION" || upper == L"LI-I" || upper == L"LIIO") {
        friendly = tr.chemLiIon;
    } else if (upper == L"LIFE") {
        friendly = tr.chemLiFe;
    } else if (upper == L"NIMH") {
        friendly = tr.chemNiMH;
    } else if (upper == L"NICD") {
        friendly = tr.chemNiCd;
    } else if (upper == L"PBAC") {
        friendly = tr.chemPbAc;
    }
    if (friendly) {
        return std::wstring(friendly) + L" (" + raw + L")";
    }
    return raw;
}

std::wstring FormatManufactureDate(const BatteryRecord& rec, Language lang) {
    const auto& tr = GetStrings(lang);
    if (!rec.hasManufactureDate) {
        return tr.unsupportedOrUnknown;
    }
    wchar_t buf[32]{};
    swprintf_s(buf, tr.dateFmt, rec.mfgYear, rec.mfgMonth, rec.mfgDay);
    return buf;
}

std::wstring FormatCapacityWh(uint32_t mwh, bool relative, Language lang) {
    const auto& tr = GetStrings(lang);
    wchar_t buf[64]{};
    if (relative) {
        swprintf_s(buf, tr.relativeUnitFmt, mwh);
        return buf;
    }
    swprintf_s(buf, L"%.2f Wh (%u mWh)", static_cast<double>(mwh) / 1000.0, mwh);
    return buf;
}

std::wstring FormatCapacityShort(uint32_t mwh, bool relative) {
    wchar_t buf[32]{};
    if (relative) {
        swprintf_s(buf, L"%u", mwh);
        return buf;
    }
    swprintf_s(buf, L"%.2f Wh", static_cast<double>(mwh) / 1000.0);
    return buf;
}

std::wstring FormatDurationLocalized(uint32_t seconds, Language lang) {
    const auto& tr = GetStrings(lang);
    uint32_t totalMinutes = (seconds + 30) / 60;
    uint32_t hours = totalMinutes / 60;
    uint32_t mins = totalMinutes % 60;
    wchar_t buf[48]{};
    if (hours > 0) {
        if (mins > 0) {
            swprintf_s(buf, tr.durHoursMinsFmt, hours, mins);
        } else {
            swprintf_s(buf, tr.durHoursFmt, hours);
        }
    } else {
        swprintf_s(buf, tr.durMinsFmt, std::max<uint32_t>(1, mins));
    }
    return buf;
}

std::wstring BuildSummaryClipboardText(const SystemPowerSnapshot& snap, size_t selectedIndex, Language lang) {
    const auto& tr = GetStrings(lang);
    std::wstring out;
    out.reserve(512);
    wchar_t buf[160]{};

    out += tr.clipHeader;
    out += snap.updatedTimeText;
    out += L"\r\n";

    std::wstring planName = snap.powerPlanName.empty() ? std::wstring(tr.unknown) : snap.powerPlanName;

    if (snap.batteries.empty()) {
        out += tr.clipNoBattery;
        out += tr.clipPowerStatus;
        out += snap.acLineOnline ? tr.acConnected : tr.unknown;
        out += L"\r\n";
        out += tr.clipPowerPlan;
        out += planName;
        out += L"\r\n";
        return out;
    }

    size_t idx = selectedIndex < snap.batteries.size() ? selectedIndex : 0;
    const auto& b = snap.batteries[idx];

    if (snap.batteries.size() > 1) {
        swprintf_s(buf, tr.clipBatteryTargetFmt, idx + 1, snap.batteries.size());
        out += buf;
    }
    if (!b.deviceName.empty() || !b.manufacturer.empty()) {
        out += tr.clipModelVendor;
        out += b.deviceName.empty() ? tr.unknown : b.deviceName.c_str();
        out += L" / ";
        out += b.manufacturer.empty() ? tr.unknown : b.manufacturer.c_str();
        out += L"\r\n";
    }
    if (b.hasHealth) {
        swprintf_s(buf, tr.clipHealthFmt,
            b.healthPercent, HealthGradeLabel(b.healthGrade, lang).c_str(), b.wearPercent);
        out += buf;
    }
    if (b.hasFullChargedCapacity && b.hasDesignedCapacity) {
        out += tr.clipFullDesign;
        out += FormatCapacityWh(b.fullChargedCapacity, b.isRelativeCapacity, lang);
        out += L" / ";
        out += FormatCapacityWh(b.designedCapacity, b.isRelativeCapacity, lang);
        out += L"\r\n";
    }
    if (b.hasChargePercent && b.hasCurrentCapacity) {
        out += tr.clipCurrentCharge;
        swprintf_s(buf, L"%.1f%% (", b.chargePercent);
        out += buf;
        out += FormatCapacityWh(b.currentCapacity, b.isRelativeCapacity, lang);
        out += L")\r\n";
    }
    out += tr.clipStatus;
    out += PowerStateLabel(b.stateKind, lang);
    if (b.hasRate && b.rateMw != 0) {
        swprintf_s(buf, L" / %ls%.1f W", b.rateMw > 0 ? L"+" : L"-",
            std::abs(static_cast<double>(b.rateMw)) / 1000.0);
        out += buf;
    }
    if (b.hasVoltage) {
        swprintf_s(buf, L" / %.2f V", static_cast<double>(b.voltageMv) / 1000.0);
        out += buf;
    }
    out += L"\r\n";

    if (b.hasCycleCount) {
        swprintf_s(buf, tr.clipCycleFmt, b.cycleCount);
        out += buf;
    } else {
        out += tr.clipCycleUnknown;
    }
    out += tr.clipChemistry;
    out += FormatChemistryDisplay(b.chemistryRaw, lang);
    out += L"\r\n";
    if (b.hasTemperature) {
        swprintf_s(buf, tr.clipTemperatureFmt, b.temperatureC);
        out += buf;
    }
    if (!b.serialNumber.empty()) {
        out += tr.clipSerial;
        out += b.serialNumber;
        out += L"\r\n";
    }
    out += tr.clipPowerPlan;
    out += planName;
    if (snap.batterySaverOn) {
        out += tr.clipSaverSuffix;
    }
    out += L"\r\n";

    return out;
}

} // namespace binfo
