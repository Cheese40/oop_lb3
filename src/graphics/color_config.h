#ifndef GRAPHICS_COLOR_CONFIG_H_
#define GRAPHICS_COLOR_CONFIG_H_

#include <ftxui/screen/color.hpp>

namespace color_config {
inline const ftxui::Color kTerminalLight = ftxui::Color::RGB(170, 180, 190);
inline const ftxui::Color kTerminalBackground = ftxui::Color::Default;

// accents and states
inline const ftxui::Color kAvailable = ftxui::Color::RGB(170, 180, 230);
inline const ftxui::Color kSelected = ftxui::Color::RGB(255, 205, 245);
inline const ftxui::Color kDisabled = ftxui::Color::RGB(120, 127, 134);
inline const ftxui::Color kInputText = ftxui::Color::RGB(255, 255, 255);

// stats
inline const ftxui::Color kStatLevel = ftxui::Color::RGB(150, 220, 170);
inline const ftxui::Color kStatHp = ftxui::Color::RGB(220, 150, 150);
inline const ftxui::Color kStatEnergy = ftxui::Color::RGB(150, 160, 220);
inline const ftxui::Color kStatMovePoints = ftxui::Color::RGB(150, 200, 220);
inline const ftxui::Color kStatAttack = ftxui::Color::RGB(220, 150, 210);

// map
inline const ftxui::Color kMapImpassable = ftxui::Color::RGB(75, 60, 65);
inline const ftxui::Color kMapImpassableGray = ftxui::Color::RGB(45, 48, 51);
inline const ftxui::Color kMapAbilityCanUse = ftxui::Color::RGB(105, 110, 117);
inline const ftxui::Color kMapAbilityInRange = ftxui::Color::RGB(60, 64, 67);

// ability highlight on the map
inline const ftxui::Color kAbilityAoeStrike = ftxui::Color::RGB(224, 85, 97);
inline const ftxui::Color kAbilityRangedStrike =
	ftxui::Color::RGB(230, 130, 80);
inline const ftxui::Color kAbilityHeal = ftxui::Color::RGB(120, 180, 85);
inline const ftxui::Color kAbilityTeleport = ftxui::Color::RGB(74, 165, 240);

// highlight modes
inline const ftxui::Color kNegative = ftxui::Color::RGB(160, 80, 85);
inline const ftxui::Color kPositive = ftxui::Color::RGB(70, 123, 63);
}  // namespace color_config
#endif