#pragma once
#include <windows.h>
#include "imgui.h"
namespace ui {
inline void theme(){
    ImGui::GetIO().IniFilename=nullptr;
    ImGui::StyleColorsDark();
}
inline void draw(HWND){
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("BlackBox",nullptr,ImGuiWindowFlags_NoDecoration);
    ImGui::Text("BlackBox | Windows %d-bit",int(sizeof(void*)*8));
    ImGui::Text("Uptime: %llu seconds",GetTickCount64()/1000);
    ImGui::End();
}
}
