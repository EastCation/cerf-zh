#pragma once

#include "shutdown_policy.h"

#include <cerfcore/core/service.h>

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace cerffrontend {

enum class ShutdownTrigger { WindowClose, GuestSleep };

class ShutdownPrompt : public cerfcore::Service {
public:
    using cerfcore::Service::Service;

    static constexpr uint32_t kCountdownMs = 15000u;

    static bool Exits(std::optional<ShutdownAction> action);

    std::string Title() const;
    std::string Heading() const;
    std::string Intro(ShutdownTrigger trigger) const;
    std::string ActionLabel(ShutdownAction action) const;
    std::string ActionDescription(ShutdownAction action) const;
    std::string CancelLabel(ShutdownTrigger trigger) const;
    std::string RememberLabel() const;
    std::string SaveTitle() const;
    std::string SaveDetail() const;
    const char* SaveLinkUrl() const;
    std::string SaveLinkText() const;
    bool        CountsDown(ShutdownTrigger trigger) const;
    bool        SaveByDefault() const;
    std::string PlugInAcQuestion() const;
    std::string PlugInAcReason() const;

    std::vector<ShutdownAction> Actions() const;
    bool                        Unattended() const;

    ShutdownAction Commit(ShutdownAction action, bool save, bool remember);
    ShutdownAction CommitUnattended();

    std::function<void()> AcOffer(ShutdownTrigger trigger, std::optional<ShutdownAction> action);

    bool BeginCloseRequest();
    void FinishCloseRequest(std::optional<ShutdownAction> action);
    void CancelCloseRequest();

private:
    unsigned long long SaveMegabytes() const;

    bool close_pending_ = false;
};

}
