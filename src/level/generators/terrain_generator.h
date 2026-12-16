#ifndef LEVEL_GENERATORS_TERRAIN_GENERATOR_H_
#define LEVEL_GENERATORS_TERRAIN_GENERATOR_H_

#include <cstdint>
#include <vector>

#include "level/stage_config.h"

class TerrainGenerator {
public:
	static std::vector<CellConfig> Generate(std::uint32_t seed, int width,
											int height,
											const GridConfig& config);
	static void ApplyOverrides(std::vector<CellConfig>& cells,
							   const std::vector<CellConfig>& overrides);
};

#endif