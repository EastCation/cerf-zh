#include <cerfcore/core/cerf_emulator.h>
#include <cerfcore/core/product_name.h>
#include <cerfcore/core/service.h>
#include <cerfcore/host/machine_object_tree.h>
#include <cerfcore/host/user_alert.h>

#include "ui_translation.h"

#include <string>

namespace cerffrontend {

namespace {

class QtMachineFailureAlerts : public cerfcore::Service {
public:
    using cerfcore::Service::Service;

    void OnReady() override {
        emu_.Get<cerfcore::MachineObjectTree>().Subscribe([this](const cerfcore::MachineEvent& event) {
            if (event.kind == cerfcore::MachineEventKind::kFailed) Alert(event);
        });
    }

private:
    static std::string SerialDetail(const cerfcore::MachineEvent& event) {
        const std::string code = std::to_string(event.code);
        if (event.reason == "link_open_failed") return UiTextUtf8("The port could not be opened (error ") + code + ").";
        if (event.reason == "read_failed") return UiTextUtf8("Reading from the port failed (error ") + code + ").";
        if (event.reason == "write_failed") return UiTextUtf8("Writing to the port failed (error ") + code + ").";
        if (event.reason == "link_failed")
            return UiTextUtf8("The port stopped taking connections (error ") + code + ").";
        if (event.reason == "link_unsupported") return UiTextUtf8("This computer does not support this kind of port.");
        return UiTextUtf8("The port stopped accepting data (write timed out).");
    }

    static bool SerialReason(const std::string& reason) {
        return reason == "read_failed" || reason == "write_failed" || reason == "write_timeout" ||
               reason == "link_failed";
    }

    static bool SerialRefusal(const std::string& reason) {
        return reason == "link_open_failed" || reason == "link_unsupported";
    }

    void Alert(const cerfcore::MachineEvent& event) {
        auto& alert = emu_.Get<cerfcore::UserAlert>();
        if (event.reason == "link_address_invalid") {
            alert.Post(cerfcore::AlertLevel::kWarning, UiTextUtf8("Serial port forwarder - " CERF_PRODUCT_NAME),
                       UiText("\"%1\" is not a valid address.").arg(QString::fromStdString(event.subject)).toStdString(),
                       [] {});
            return;
        }
        if (event.reason == "usbip_address_invalid") {
            alert.Post(cerfcore::AlertLevel::kWarning, UiTextUtf8("USB/IP server - " CERF_PRODUCT_NAME),
                       UiText("\"%1\" is not a valid address.").arg(QString::fromStdString(event.subject)).toStdString(),
                       [] {});
            return;
        }
        if (event.reason == "usbip_listen_failed") {
            alert.Post(cerfcore::AlertLevel::kWarning, UiTextUtf8("USB/IP server - " CERF_PRODUCT_NAME),
                       UiText("The USB/IP server could not listen on %1.\n\nCheck that no other program uses this "
                              "address, then insert the cable again.")
                           .arg(QString::fromStdString(event.subject))
                           .toStdString(),
                       [] {});
            return;
        }
        if (SerialRefusal(event.reason)) {
            const std::string advice = event.reason == "link_open_failed"
                                           ? UiTextUtf8("\n\nCheck that the port is not in use by another "
                                                        "application, then insert it again.")
                                           : std::string();
            alert.Post(
                cerfcore::AlertLevel::kWarning, UiTextUtf8("Serial port forwarder - " CERF_PRODUCT_NAME),
                UiText("The serial port forwarder could not open %1.\n\n%2%3")
                    .arg(QString::fromStdString(event.subject), QString::fromStdString(SerialDetail(event)),
                         QString::fromStdString(advice))
                    .toStdString(),
                [] {});
            return;
        }
        if (SerialReason(event.reason)) {
            alert.Post(
                cerfcore::AlertLevel::kWarning, UiTextUtf8("Serial port forwarder - " CERF_PRODUCT_NAME),
                UiText("The serial port forwarder lost %1.\n\n%2\n\nThe port has been ejected. Check that the port "
                       "exists and is not in use by another application, then insert it again.")
                    .arg(QString::fromStdString(event.subject), QString::fromStdString(SerialDetail(event)))
                    .toStdString(),
                [] {});
            return;
        }
        if (event.reason == "image_build_failed") {
            alert.Show(cerfcore::AlertLevel::kError, cerfcore::AlertPlacement::kOverWindow,
                       UiTextUtf8("Generate CompactFlash image"),
                       UiText("The CompactFlash image could not be written: %1")
                           .arg(QString::fromStdString(event.subject))
                           .toStdString());
            return;
        }
        if (event.reason == "image_open_failed") {
            alert.Show(cerfcore::AlertLevel::kError, cerfcore::AlertPlacement::kOverWindow,
                       UiTextUtf8("Media Hub"),
                       UiText("Cannot open existing media image: %1")
                           .arg(QString::fromStdString(event.subject))
                           .toStdString());
            return;
        }
        if (event.reason == "sec_package_open_failed") {
            alert.Post(cerfcore::AlertLevel::kWarning,
                       UiTextUtf8("Factory Flashing Tool - " CERF_PRODUCT_NAME),
                       UiText("This file is not a complete SYNC 2 update package: %1")
                           .arg(QString::fromStdString(event.subject))
                           .toStdString(),
                       [] {});
            return;
        }
#if !CERF_DEV_MODE
        if (event.reason == "panic_reboot_request") {
            alert.Show(cerfcore::AlertLevel::kWarning, cerfcore::AlertPlacement::kTopmost,
                       UiTextUtf8("Sync 2 panic reboot - " CERF_PRODUCT_NAME),
                       UiText("Sync 2 has panicked and requested a reboot over VMCU.\n\n"
                              "One possibility is a dirty/corrupted NAND image: delete %1 and try flashing again.\n\n"
                              "CERF does not restart the guest, so it stays alive for debugging.")
                           .arg(QString::fromStdString(event.subject))
                           .toStdString());
        }
#endif
    }
};

}

REGISTER_SERVICE(QtMachineFailureAlerts);

}
