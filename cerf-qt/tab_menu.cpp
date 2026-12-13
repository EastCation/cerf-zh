#include "tab_menu.h"
#include "ui_translation.h"

#include <cerfcore/core/cerf_emulator.h>

#include <string>

namespace cerffrontend {

REGISTER_SERVICE(TabMenu);

MenuItem TabMenu::Item(FrontendWindow::Tab tab) {
    const std::string label =
        tab == FrontendWindow::Tab::Hw ? UiTextUtf8("Hardware Screen") : UiTextUtf8("Framebuffer");
    return MenuItem::Radio(label, emu_.Get<FrontendWindow>().CurrentTab() == tab,
                           [this, tab] { emu_.Get<FrontendWindow>().SetTab(tab, true); });
}

}
