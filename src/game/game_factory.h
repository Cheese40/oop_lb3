#ifndef GAME_GAME_FACTORY_H_
#define GAME_GAME_FACTORY_H_

#include <cstdint>
#include <memory>

class IGame;
struct LevelConfig;
struct GameSnapshot;

class GameFactory {
public:
	static std::unique_ptr<IGame> CreateFixed(const LevelConfig& level,
											  std::uint32_t game_seed);
	static std::unique_ptr<IGame> CreateRandom(std::uint32_t game_seed);
	static std::unique_ptr<IGame> CreateEndless(std::uint32_t game_seed);
	static std::unique_ptr<IGame> Restore(const GameSnapshot& snapshot);
};

#endif
