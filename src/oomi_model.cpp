#include "oomi_model.h"

namespace oomi {

Recommendation recommend(const Reading& reading, const Thresholds& thresholds) {
  const bool outsideKnown =
      reading.outsideDataFresh && reading.outside != OutsideStatus::kUnavailable;
  const bool outsideUnhealthy =
      outsideKnown && (reading.outside == OutsideStatus::kUnhealthy ||
                       reading.outsideAqi >= thresholds.unhealthyOutsideAqi);
  const bool co2Elevated = reading.co2Ppm >= thresholds.openWindowPpm;
  const bool co2Urgent = reading.co2Ppm >= thresholds.urgentCo2Ppm;

  if (!outsideKnown) {
    if (co2Urgent) {
      return {Action::kVentilateSafely, "VENTILATE SAFELY",
              "CO2 is high", "Outside status unavailable", 0};
    }
    if (co2Elevated) {
      return {Action::kIndoorOnly, "CO2 IS HIGH",
              "Outside status unavailable", "Check outside air first", 0};
    }
    return {Action::kIndoorOnly, "CO2 IS OKAY",
            "Outside status unavailable", "Can't advise on windows", 0};
  }

  if (outsideUnhealthy) {
    if (co2Urgent) {
      return {Action::kVentilateSafely, "VENTILATE SAFELY",
              "CO2 high + outside poor", "Use filtered ventilation", 0};
    }
    return {Action::kKeepClosed, "KEEP IT CLOSED",
            "Try again in 20 minutes", "Outside air is worse", 20};
  }

  if (co2Elevated) {
    return {Action::kOpenWindow, "OPEN A WINDOW",
            "For about 10 minutes", "Outside air is clear", 10};
  }

  return {Action::kGood, "YOU'RE GOOD", "No action needed",
          "Indoor air is fresh", 0};
}

}  // namespace oomi
