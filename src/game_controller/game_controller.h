#ifndef GAME_CONTROLLER_GAME_CONTROLLER_H_
#define GAME_CONTROLLER_GAME_CONTROLLER_H_

#include <cstdint>
#include <memory>
#include <string>

#include <ftxui/component/component.hpp>
#include <ftxui/component/loop.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include "game/game_mode.h"
#include "input/key_bindings.h"
#include "types/random.h"

class GameSession;
class IGame;
class LoadGameMenu;
class MainMenu;
class NewGameMenu;
class PauseMenu;

class GameController {
private:
	enum class Screen : int {
		kMainMenu,
		kNewGame,
		kLoad,
		kGame,
		kPause
	};

	ftxui::ScreenInteractive screen_;
	Random random_;
	KeyBindings key_bindings_;
	std::string key_bindings_error_;
	int active_tab_ = 0;
	bool load_from_pause_ = false;

	std::unique_ptr<ftxui::Loop> loop_;
	ftxui::Component root_;
	std::unique_ptr<GameSession> session_;
	ftxui::Component game_slot_;

	std::unique_ptr<MainMenu> main_menu_;
	std::unique_ptr<NewGameMenu> new_game_menu_;
	std::unique_ptr<LoadGameMenu> load_menu_;
	std::unique_ptr<PauseMenu> pause_menu_;

	void BuildInterface();
	void ShowScreen(Screen screen);
	std::string LatestSavePath() const;
	std::string ContinueGame();
	std::uint32_t NextSeed();
	void StartSession(std::unique_ptr<IGame> game);
	std::string StartGame(GameMode mode, const std::string& level_path);
	std::string LoadGame(const std::string& path);
	void SaveGame(const std::string& name);
	void PumpFrames(int delay);

public:
	GameController();
	explicit GameController(std::uint32_t seed);
	~GameController();
	void Run();
};

#endif
