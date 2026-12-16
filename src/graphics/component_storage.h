#ifndef GRAPHICS_COMPONENT_STORAGE_H_
#define GRAPHICS_COMPONENT_STORAGE_H_

#include <array>
#include <cstddef>

#include <ftxui/component/component.hpp>

template <typename Enum, std::size_t Count>
class ComponentStorage {
private:
	std::array<ftxui::Component, Count> storage_;

public:
	ftxui::Component& operator[](Enum index) {
		return storage_[static_cast<std::size_t>(index)];
	}
	const ftxui::Component& operator[](Enum index) const {
		return storage_[static_cast<std::size_t>(index)];
	}
};

#endif