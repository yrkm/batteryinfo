// SPDX-License-Identifier: MIT
#pragma once

#include <windows.h>

namespace binfo {

enum class Language : int {
    English = 0,
    Japanese = 1,
    ChineseSimplified = 2,
    ChineseTraditional = 3,
    Korean = 4,
    Count = 5
};

struct LocalizedStrings {
    const wchar_t* shortCode;
    const wchar_t* nativeName;
    const wchar_t* uiFontName;

    // Header
    const wchar_t* updatedPrefix;
    const wchar_t* btnAutoOn;
    const wchar_t* btnAutoOff;
    const wchar_t* btnCopy;
    const wchar_t* btnCopied;
    const wchar_t* btnRefresh;

    // No battery fallback
    const wchar_t* noBatteryTitle;
    const wchar_t* noBatteryDesc;
    const wchar_t* powerStatusLabel;
    const wchar_t* acConnected;
    const wchar_t* unknown;
    const wchar_t* activePowerPlan;

    // Multi-battery tab
    const wchar_t* batteryTabFmt;

    // Hero card (Health & Wear)
    const wchar_t* healthSectionTitle;
    const wchar_t* wearBadgeFmt;
    const wchar_t* gradeExcellent;
    const wchar_t* gradeGood;
    const wchar_t* gradeFair;
    const wchar_t* gradePoor;
    const wchar_t* gradeReplace;
    const wchar_t* gradeUnknown;
    const wchar_t* lostCapacityFmt;
    const wchar_t* lostRelativeFmt;
    const wchar_t* noWearText;
    const wchar_t* asNewText;
    const wchar_t* cycleCountFmt;
    const wchar_t* cycleUnknown;
    const wchar_t* capSummaryFmt;
    const wchar_t* healthUnavailable;
    const wchar_t* healthUnavailableDesc;

    // Charge card
    const wchar_t* chargeSectionTitle;
    const wchar_t* estToFullFmt;
    const wchar_t* estRemainFmt;
    const wchar_t* estRemainCalcFmt;
    const wchar_t* stateDescFull;
    const wchar_t* stateDescPaused;
    const wchar_t* stateDescChargingCalc;
    const wchar_t* stateDescDischargingCalc;
    const wchar_t* stateDescTimeUnknown;

    // Power card
    const wchar_t* powerSectionTitle;
    const wchar_t* batterySaverOn;
    const wchar_t* stateCharging;
    const wchar_t* stateDischarging;
    const wchar_t* stateFullOnAc;
    const wchar_t* statePausedOnAc;
    const wchar_t* stateCritical;
    const wchar_t* stateUnknown;
    const wchar_t* rateSubCharging;
    const wchar_t* rateSubDischarging;
    const wchar_t* rateSubIdle;
    const wchar_t* rateSubUnknown;
    const wchar_t* voltageFmt;
    const wchar_t* voltageUnknown;

    // Details card
    const wchar_t* detailsSectionTitle;
    const wchar_t* detailsCollapse;
    const wchar_t* detailsExpand;
    const wchar_t* kvManufacturer;
    const wchar_t* kvModel;
    const wchar_t* kvChemistry;
    const wchar_t* kvSerial;
    const wchar_t* kvPowerPlan;
    const wchar_t* kvTemperature;
    const wchar_t* kvMfgDate;
    const wchar_t* kvAlerts;
    const wchar_t* sensorUnsupported;
    const wchar_t* unsupportedOrUnknown;
    const wchar_t* unsupported;
    const wchar_t* badgeRelative;
    const wchar_t* badgeShortTerm;
    const wchar_t* badgeNonRechargeable;

    // Chemistry names
    const wchar_t* chemLiPo;
    const wchar_t* chemLiIon;
    const wchar_t* chemLiFe;
    const wchar_t* chemNiMH;
    const wchar_t* chemNiCd;
    const wchar_t* chemPbAc;

    // Unit & time formatting
    const wchar_t* relativeUnitFmt;
    const wchar_t* durHoursMinsFmt;
    const wchar_t* durHoursFmt;
    const wchar_t* durMinsFmt;
    const wchar_t* dateFmt;

    // Clipboard summary labels
    const wchar_t* clipHeader;
    const wchar_t* clipNoBattery;
    const wchar_t* clipPowerStatus;
    const wchar_t* clipPowerPlan;
    const wchar_t* clipBatteryTargetFmt;
    const wchar_t* clipModelVendor;
    const wchar_t* clipHealthFmt;
    const wchar_t* clipFullDesign;
    const wchar_t* clipCurrentCharge;
    const wchar_t* clipStatus;
    const wchar_t* clipCycleFmt;
    const wchar_t* clipCycleUnknown;
    const wchar_t* clipChemistry;
    const wchar_t* clipTemperatureFmt;
    const wchar_t* clipSerial;
    const wchar_t* clipSaverSuffix;
};

Language DetectSystemLanguage();
bool TryParseLanguageArg(const wchar_t* cmdLine, Language& outLang);
const LocalizedStrings& GetStrings(Language lang);

} // namespace binfo
