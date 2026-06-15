#pragma once
#define IMGUI_DEFINE_MATH_OPERATORS
#include "imgui.h"
#include "imgui_internal.h"
#include <string>

#define IMADD_ANIMATIONS_SPEED 0.07f

namespace ImAdd {
    inline ImVec4 HexToColorVec4(uint32_t hex, float alpha = 1.0f) {
        return ImVec4(
            ((hex >> 16) & 0xFF) / 255.0f,
            ((hex >> 8) & 0xFF) / 255.0f,
            (hex & 0xFF) / 255.0f,
            alpha
        );
    }

    inline float GetColorPickerWidth() {
        return ImGui::GetFrameHeight();
    }

    inline bool CheckBox(const char* label, bool* v) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiContext& g = *GImGui;
        const ImGuiStyle& style = g.Style;
        const ImGuiID id = window->GetID(label);
        const ImVec2 label_size = ImGui::CalcTextSize(label, NULL, true);

        const float square_sz = ImGui::GetFrameHeight();
        const ImVec2 pos = window->DC.CursorPos;
        const ImRect total_bb(pos, pos + ImVec2(square_sz + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f), label_size.y + style.FramePadding.y * 2.0f));
        
        ImGui::ItemSize(total_bb, style.FramePadding.y);
        if (!ImGui::ItemAdd(total_bb, id)) return false;

        bool hovered, held;
        bool pressed = ImGui::ButtonBehavior(total_bb, id, &hovered, &held);
        if (pressed) { *v = !(*v); ImGui::MarkItemEdited(id); }

        const ImRect check_bb(pos, pos + ImVec2(square_sz, square_sz));
        
        // Animation
        float t = *v ? 1.0f : 0.0f;
        float anim = ImGui::GetStateStorage()->GetFloat(id, t);
        anim = ImLerp(anim, t, IMADD_ANIMATIONS_SPEED);
        ImGui::GetStateStorage()->SetFloat(id, anim);

        ImU32 col_bg = ImGui::GetColorU32(ImLerp(style.Colors[ImGuiCol_FrameBg], style.Colors[ImGuiCol_HeaderActive], anim));
        ImU32 col_border = ImGui::GetColorU32(ImGuiCol_Border);

        window->DrawList->AddRectFilled(check_bb.Min, check_bb.Max, col_bg, style.FrameRounding);
        window->DrawList->AddRect(check_bb.Min, check_bb.Max, col_border, style.FrameRounding);

        if (anim > 0.05f) {
            const float pad = ImMax(1.0f, (float)(int)(square_sz / 6.0f));
            window->DrawList->AddRectFilled(check_bb.Min + ImVec2(pad, pad), check_bb.Max - ImVec2(pad, pad), ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
        }

        if (label_size.x > 0.0f) {
            ImGui::RenderText(ImVec2(check_bb.Max.x + style.ItemInnerSpacing.x, check_bb.Min.y + style.FramePadding.y), label);
        }

        return pressed;
    }

    inline void ColorEdit4(const char* label, float col[4]) {
        ImGui::ColorEdit4(label, col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar);
    }
}
