#include "game_controller.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <chrono>
#include <ctime>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>

#include "game/game_factory.h"
#include "game/game_mode.h"
#include "game/igame.h"
#include "game_controller/game_session.h"
#include "input/key_bindings.h"
#include "input/key_bindings_config.h"
#include "level/level_loader.h"
#include "menu/load_game_menu.h"
#include "menu/main_menu.h"
#include "menu/new_game_menu.h"
#include "menu/pause_menu.h"
#include "save/save_service.h"

GameController::GameController()
	: GameController(static_cast<std::uint32_t>(std::time(nullptr))) {}

GameController::GameController(std::uint32_t seed)
	: screen_(ftxui::ScreenInteractive::Fullscreen()), random_(seed) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	std::cout << "\x1b[?2004h" << std::flush;
}

GameController::~GameController() {
	std::cout << "\x1b[?2004l" << std::flush;
}

void GameController::Run() {
	KeyBindingsLoadResult key_bindings =
		KeyBindings::Load(key_bindings_config::kPath);
	key_bindings_error_ = key_bindings.error;
	key_bindings_ = std::move(key_bindings.bindings);

	BuildInterface();
	ShowScreen(Screen::kMainMenu);
	if (!key_bindings_error_.empty())
		main_menu_->ShowNotice(key_bindings_error_);

	loop_ = std::make_unique<ftxui::Loop>(&screen_, root_);
	loop_->Run();
	loop_.reset();
}

void GameController::BuildInterface() {
	main_menu_ = std::make_unique<MainMenu>(
		[this] {
			return ContinueGame();
		},
		[this] {
			ShowScreen(Screen::kNewGame);
		},
		[this] {
			load_from_pause_ = false;
			ShowScreen(Screen::kLoad);
		},
		[this] {
			screen_.ExitLoopClosure()();
		});

	new_game_menu_ = std::make_unique<NewGameMenu>(
		[this](GameMode mode, const std::string& level_path) {
			return StartGame(mode, level_path);
		});

	load_menu_ =
		std::make_unique<LoadGameMenu>([this](const std::string& path) {
			return LoadGame(path);
		});

	pause_menu_ = std::make_unique<PauseMenu>(
		[this] {
			ShowScreen(Screen::kGame);
		},
		[this] {
			load_from_pause_ = true;
			ShowScreen(Screen::kLoad);
		},
		[this] {
			ShowScreen(Screen::kMainMenu);
		},
		[this](const std::string& name) {
			SaveGame(name);
		});

	game_slot_ = ftxui::Container::Vertical({});
	active_tab_ = static_cast<int>(Screen::kMainMenu);

	ftxui::Component tabs = ftxui::Container::Tab(
		{main_menu_->root(), new_game_menu_->root(), load_menu_->root(),
		 game_slot_, pause_menu_->root()},
		&active_tab_);

	root_ = ftxui::CatchEvent(tabs, [this](ftxui::Event event) {
		if (event != ftxui::Event::Escape)
			return false;

		switch (static_cast<Screen>(active_tab_)) {
			case Screen::kNewGame:
				ShowScreen(Screen::kMainMenu);
				return true;
			case Screen::kLoad:
				ShowScreen(load_from_pause_ ? Screen::kPause
											: Screen::kMainMenu);
				return true;
			case Screen::kPause:
				ShowScreen(Screen::kGame);
				return true;
			case Screen::kMainMenu:
			case Screen::kGame:
				break;
		}
		return false;
	});
}

void GameController::ShowScreen(Screen screen) {
	active_tab_ = static_cast<int>(screen);
	switch (screen) {
		case Screen::kMainMenu:
			main_menu_->OnShow(!LatestSavePath().empty());
			break;
		case Screen::kNewGame:
			new_game_menu_->OnShow();
			break;
		case Screen::kLoad:
			load_menu_->OnShow();
			break;
		case Screen::kPause:
			pause_menu_->OnShow();
			break;
		case Screen::kGame:
			break;
	}
}

std::string GameController::LatestSavePath() const {
	for (const SaveInfo& save : SaveService::List()) {
		if (save.valid)
			return save.path;
	}
	return {};
}

std::string GameController::ContinueGame() {
	std::string path = LatestSavePath();
	if (path.empty())
		return "no saved levels";
	return LoadGame(path);
}

std::uint32_t GameController::NextSeed() {
	return static_cast<std::uint32_t>(
		random_.Int(0, std::numeric_limits<int>::max()));
}

void GameController::StartSession(std::unique_ptr<IGame> game) {
	game_slot_->DetachAllChildren();
	session_.reset();
	session_ = std::make_unique<GameSession>(
		std::move(game), key_bindings_,
		[this](int delay) {
			PumpFrames(delay);
		},
		[this] {
			ShowScreen(Screen::kPause);
		},
		[this] {
			ShowScreen(Screen::kMainMenu);
		});
	game_slot_->Add(session_->component());
	ShowScreen(Screen::kGame);
}

std::string GameController::StartGame(GameMode mode,
									  const std::string& level_path) {
	std::uint32_t game_seed = NextSeed();
	std::unique_ptr<IGame> game;

	switch (mode) {
		case GameMode::kFixed: {
			if (level_path.empty())
				return "no level file selected";
			LevelFileResult level = LevelLoader::LoadFile(level_path);
			if (!level.success)
				return level.error;
			game = GameFactory::CreateFixed(level.level, game_seed);
			break;
		}
		case GameMode::kRandom:
			game = GameFactory::CreateRandom(game_seed);
			break;
		case GameMode::kEndless:
			game = GameFactory::CreateEndless(game_seed);
			break;
		case GameMode::kCount:
			return "unknown game mode";
	}

	if (!game || !game->has_stage())
		return "cannot create game";

	StartSession(std::move(game));
	return {};
}

std::string GameController::LoadGame(const std::string& path) {
	SaveLoadResult result = SaveService::Load(path);
	if (!result.success)
		return result.error;
	if (!result.game || !result.game->has_stage())
		return path + ": cannot restore game";
	StartSession(std::move(result.game));
	return {};
}

void GameController::SaveGame(const std::string& name) {
	if (!session_ || !pause_menu_)
		return;

	SaveFileResult result = SaveService::Save(session_->game(), name);
	pause_menu_->SetMessage(result.success ? "saved" : result.error,
							!result.success);
}

void GameController::PumpFrames(int delay) {
	if (!loop_)
		return;

	screen_.RequestAnimationFrame();
	loop_->RunOnce();

	const auto start = std::chrono::steady_clock::now();
	const auto end = start + std::chrono::milliseconds(delay);
	while (std::chrono::steady_clock::now() < end) {
		loop_->RunOnce();
		std::this_thread::sleep_for(std::chrono::milliseconds(16));
	}
}
