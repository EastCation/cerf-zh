#include "shutdown_prompt.h"

#include <cerfcore/core/cerf_emulator.h>
#include <cerfcore/core/product_name.h>
#include <cerfcore/cpu/emulated_memory.h>
#include <cerfcore/host/battery.h>
#include <cerfcore/host/guest_deep_sleep.h>
#include <cerfcore/host/machine_object_tree.h>
#include "enterprise_config.h"
#include "frontend_config.h"
#include "product_links.h"
#include "shutdown_teardown.h"
#include "ui_translation.h"

#include <cstdio>

namespace cerffrontend {

REGISTER_SERVICE(ShutdownPrompt);

std::string ShutdownPrompt::Title() const { return UiTextUtf8("Shut down - " CERF_PRODUCT_NAME); }

std::string ShutdownPrompt::Heading() const { return UiTextUtf8("Shut down"); }

std::string ShutdownPrompt::Intro(ShutdownTrigger trigger) const {
    return trigger == ShutdownTrigger::GuestSleep ? UiTextUtf8("The guest OS has requested a shut down.")
                                                  : UiTextUtf8("You have requested a shut down.");
}

std::string ShutdownPrompt::ActionLabel(ShutdownAction action) const {
    switch (action) {
        case ShutdownAction::Exit:                  return UiTextUtf8("Exit emulator");
        case ShutdownAction::SoftReset:             return UiTextUtf8("Soft reset");
        case ShutdownAction::HardReset:             return UiTextUtf8("Hard reset");
        case ShutdownAction::SaveStateExit:         return UiTextUtf8("Save state and exit");
        case ShutdownAction::SaveStateSuspendHost:  return UiTextUtf8("Save state and suspend host");
        case ShutdownAction::SaveStatePoweroffHost: return UiTextUtf8("Save state and power off host");
        case ShutdownAction::SaveStateRestartHost:  return UiTextUtf8("Save state and restart host");
    }
    return std::string();
}

std::string ShutdownPrompt::ActionDescription(ShutdownAction action) const {
    switch (action) {
        case ShutdownAction::Exit: return std::string();
        case ShutdownAction::SoftReset:
            return UiTextUtf8("The guest operating system restarts and keeps everything in RAM, so the "
                              "object store and any open data survive.\n\n"
                              "A ROM that does not support a warm start can still clear that data itself.");
        case ShutdownAction::HardReset:
            return UiTextUtf8("All guest RAM is wiped and the operating system starts with no earlier "
                              "context, the same as a battery pull.\n\n"
                              "Data that lives in persistent storage - flash, NAND or a disk image - is "
                              "not touched.");
        case ShutdownAction::SaveStateExit: return UiTextUtf8("The emulator saves the state and exits.");
        case ShutdownAction::SaveStateSuspendHost:
            return UiTextUtf8("The emulator saves the state and exits. Then this computer goes to sleep.");
        case ShutdownAction::SaveStatePoweroffHost:
            return UiTextUtf8("The emulator saves the state and exits. Then this computer powers off.");
        case ShutdownAction::SaveStateRestartHost:
            return UiTextUtf8("The emulator saves the state and exits. Then this computer restarts.");
    }
    return std::string();
}

std::string ShutdownPrompt::CancelLabel(ShutdownTrigger trigger) const {
    return trigger == ShutdownTrigger::GuestSleep ? UiTextUtf8("Resume") : UiTextUtf8("Cancel");
}

std::string ShutdownPrompt::RememberLabel() const {
    return UiTextUtf8("Remember this choice");
}

std::string ShutdownPrompt::SaveTitle() const {
    return UiTextUtf8("Save the state");
}

unsigned long long ShutdownPrompt::SaveMegabytes() const {
    return emu_.Get<cerfcore::EmulatedMemory>().VolatileByteCount() >> 20;
}

std::string ShutdownPrompt::SaveDetail() const {
    char text[32];
    std::snprintf(text, sizeof(text), "%llu MB", SaveMegabytes());
    return text;
}

const char* ShutdownPrompt::SaveLinkUrl() const {
    return kHibernationWarningUrl.text;
}

std::string ShutdownPrompt::SaveLinkText() const {
    return UiTextUtf8("data might be lost");
}

bool ShutdownPrompt::CountsDown(ShutdownTrigger trigger) const {
    return trigger == ShutdownTrigger::WindowClose && !emu_.Get<cerfcore::GuestDeepSleep>().Suspended() &&
           Actions().front() == ShutdownAction::Exit;
}

std::vector<ShutdownAction> ShutdownPrompt::Actions() const { return emu_.Get<ShutdownPolicy>().Actions(); }

bool ShutdownPrompt::Unattended() const {
    return emu_.Get<EnterpriseConfig>().Enabled() && Actions().size() == 1;
}

bool ShutdownPrompt::Exits(std::optional<ShutdownAction> action) {
    return action == ShutdownAction::Exit || action == ShutdownAction::SaveStateExit ||
           action == ShutdownAction::SaveStateSuspendHost;
}

bool ShutdownPrompt::SaveByDefault() const {
    return emu_.Get<FrontendConfig>().LastSaveStateMode();
}

std::string ShutdownPrompt::PlugInAcQuestion() const { return UiTextUtf8("Plug in AC?"); }

std::string ShutdownPrompt::PlugInAcReason() const {
    return UiTextUtf8("A guest OS might deadlock in sleep if the battery is low.");
}

std::function<void()> ShutdownPrompt::AcOffer(ShutdownTrigger trigger, std::optional<ShutdownAction> action) {
    const bool resumes = trigger == ShutdownTrigger::GuestSleep && !action;
    const bool resets  = action == ShutdownAction::SoftReset || action == ShutdownAction::HardReset;
    if (!resumes && !resets) return {};
    for (cerfcore::MachineObject* object : emu_.Get<cerfcore::MachineObjectTree>().Roots()) {
        auto* battery = dynamic_cast<cerfcore::Battery*>(object);
        if (battery != nullptr && battery->ExternalPowerLever() && battery->OnBattery())
            return [battery] { battery->SetOnBattery(false); };
    }
    return {};
}

ShutdownAction ShutdownPrompt::Commit(ShutdownAction action, bool save, bool remember) {
    if (action != ShutdownAction::Exit) return action;
    if (remember) emu_.Get<FrontendConfig>().SaveLastSaveStateMode(save);
    return save ? ShutdownAction::SaveStateExit : ShutdownAction::Exit;
}

ShutdownAction ShutdownPrompt::CommitUnattended() { return Commit(Actions().front(), false, false); }

bool ShutdownPrompt::BeginCloseRequest() {
    if (close_pending_ || emu_.Get<ShutdownTeardown>().Active()) return false;
    close_pending_ = true;
    return true;
}

void ShutdownPrompt::FinishCloseRequest(std::optional<ShutdownAction> action) {
    if (!Exits(action)) close_pending_ = false;
}

void ShutdownPrompt::CancelCloseRequest() {
    close_pending_ = false;
}

}
