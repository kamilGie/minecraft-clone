#pragma once
#include <imgui.h>
#include <magic_enum.h>

namespace ImGui {
    template<typename T>
    bool EnumCombo(const char *label, T &currentValue) {
        bool valueChanged = false;
        auto currentName = magic_enum::enum_name(currentValue);

        if (ImGui::BeginCombo(label, currentName.data())) {
            for (const auto value: magic_enum::enum_values<T>()) {
                const bool isSelected = (currentValue == value);
                auto name = magic_enum::enum_name(value);

                if (ImGui::Selectable(name.data(), isSelected)) {
                    currentValue = value;
                    valueChanged = true;
                }

                if (isSelected) {
                    SetItemDefaultFocus();
                }
            }
            EndCombo();
        }

        return valueChanged;
    }
}
