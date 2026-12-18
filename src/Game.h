
#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <thread>
#include "Board.h"
#include "Server.h"
#include "Client.h"

class Game
{
 public:
	Game(sf::RenderWindow& window);
	~Game();
	bool init();
	void update(float dt);
	void render();
	void mouseButtonPressed(const sf::Event::MouseButtonPressed* event);
	void mouseButtonReleased(const sf::Event::MouseButtonReleased* event);
	void keyPressed(const sf::Event::KeyPressed* event);
	void keyReleased(const sf::Event::KeyReleased* event);
	void mouseMoved(const sf::Event::MouseMoved* event);

 private:
	enum class GameState
	{
		MENU,
		GAME
	};

	sf::RenderWindow& window;

	std::shared_ptr<Board> board;

	GameState game_state = GameState::MENU;

	std::unique_ptr<Server> server;
	std::unique_ptr<Client> client;
	std::thread server_thread;
	std::thread client_thread;

	sf::Font font;
	std::unique_ptr<sf::Text> host_button;
	std::unique_ptr<sf::Text> join_button;
};

