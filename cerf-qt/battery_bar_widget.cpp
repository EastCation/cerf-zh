#include "bar_widget_source.h"
#include "ui_translation.h"

#include <cerfcore/core/cerf_emulator.h>
#include <cerfcore/host/battery.h>

#include <memory>
#include <string>

namespace cerffrontend {

namespace {

constexpr int kLevelHigh = 65;
constexpr int kLevelLow  = 20;

BatteryLevel LevelOf(int charge) {
    if (charge >= kLevelHigh) return BatteryLevel::kHigh;
    return charge >= kLevelLow ? BatteryLevel::kLow : BatteryLevel::kCritical;
}

class BatteryBarWidget final : public BarWidget {
public:
    explicit BatteryBarWidget(cerfcore::Battery& battery) : battery_(battery) {}

    std::string Name() const override { return battery_.ObjectName(); }
    BarGroup    Group() const override { return BarGroup::Power; }

    BarIcon Icon() const override {
        const int charge = battery_.ChargePercent();
        return BatteryIcon{charge, battery_.OnBattery(), LevelOf(charge)};
    }

    std::string Tooltip() const override {
        const int          charge = battery_.ChargePercent();
        const BatteryLevel level  = LevelOf(charge);
        const std::string word = level == BatteryLevel::kHigh  ? UiTextUtf8("High")
                                 : level == BatteryLevel::kLow ? UiTextUtf8("Low")
                                                               : UiTextUtf8("Critical");
        return UiTextUtf8("Battery") + " - " + word + ", " + std::to_string(charge) + "% (" +
               (battery_.OnBattery() ? UiTextUtf8("on battery") : UiTextUtf8("on AC")) + ")";
    }

    std::vector<MenuItem> Menu() override {
        const bool            on_battery = battery_.OnBattery();
        const int             charge     = battery_.ChargePercent();
        std::vector<MenuItem> levels;
        for (int preset : {100, 80, 60, 40, 20, 5})
            levels.push_back(MenuItem::Radio(std::to_string(preset) + "%", charge == preset,
                                             [this, preset] { battery_.SetChargePercent(preset); }));
        std::vector<MenuItem> items;
        if (battery_.ExternalPowerLever()) {
            items.push_back(MenuItem::Check(UiTextUtf8("On battery power"), on_battery,
                                            [this, on_battery] { battery_.SetOnBattery(!on_battery); }));
            items.push_back(MenuItem{});
        }
        items.push_back(MenuItem::Submenu(UiTextUtf8("Charge level"), std::move(levels)));
        return items;
    }

private:
    cerfcore::Battery& battery_;
};

class BatteryBarWidgetSource final : public BarWidgetSource {
public:
    using BarWidgetSource::BarWidgetSource;

protected:
    std::unique_ptr<BarWidget> Create(cerfcore::MachineObject& object) override {
        auto* battery = dynamic_cast<cerfcore::Battery*>(&object);
        if (!battery) return nullptr;
        return std::make_unique<BatteryBarWidget>(*battery);
    }
};

}

REGISTER_SERVICE(BatteryBarWidgetSource);

}
