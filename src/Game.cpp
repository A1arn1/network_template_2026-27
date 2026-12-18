
#include "Game.h"
#include "Tile.h"
#include <iostream>
#include <thread>

Game::Game(sf::RenderWindow& game_window)
  : window(game_window)
{
  
}

Game::~Game()
{
    // cleanly stop the server and client threads before closing
    if (server != nullptr)
    {
        server->stop();
    }
    if (server_thread.joinable())
    {
        server_thread.join();
    }
    if (client != nullptr)
    {
        client->stop();
    }
    if (client_thread.joinable())
    {
        client_thread.join();
    }
}

bool Game::init()
{
    board = std::make_shared<Board>(window);
    board->init();   

    // setup font and host/join buttons
    if (!font.openFromFile("../Data/Fonts/OpenSans-Bold.ttf"))
    {
        std::cout << "Error: Failed to load font" << std::endl;
        return false;
    }

    host_button = std::make_unique<sf::Text>(font, "Host Game", 64);
    host_button->setFillColor(sf::Color::White);
    host_button->setPosition({ 820.f, 220.f });

    join_button = std::make_unique<sf::Text>(font, "Join Game", 64);
    join_button->setFillColor(sf::Color::White);
    join_button->setPosition({ 820.f, 400.f });

    return true;
}

void Game::update(float dt)
{

}

void Game::render()
{
    board->render();    

    if (game_state == GameState::MENU)
    {
        window.draw(*host_button);
        window.draw(*join_button);
    }
}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{
    if (game_state == GameState::MENU)
    {
        if (event->button == sf::Mouse::Button::Left)
        {
            sf::Vector2f click = static_cast<sf::Vector2f>(event->position);

            if (host_button->getGlobalBounds().contains(click))
            {
                game_state = GameState::GAME;
                std::cout << "Creating server." << std::endl;
                server = std::make_unique<Server>();
                server->init();
                // run server on a thread so the window doesn't freeze
                server_thread = std::thread([this]() { server->run(); });
            }
            else if (join_button->getGlobalBounds().contains(click))
            {
                std::cout << "Attempting to connect to Server." << std::endl;
                client = std::make_unique<Client>();
                client->connect();
                if (client->connected)
                {
                    game_state = GameState::GAME;
                    // run client on a thread so the window doesn't freeze
                    client_thread = std::thread([this]() { client->run(); });
                }
            }
        }
        return;
    }

    board->mouseButtonPressed(event);
}

void Game::mouseButtonReleased(const sf::Event::MouseButtonReleased* event)
{
    board->mouseButtonReleased(event);    
}

void Game::keyPressed(const sf::Event::KeyPressed* event)
{

}

void Game::keyReleased(const sf::Event::KeyReleased* event)
{

}

void Game::mouseMoved(const sf::Event::MouseMoved* event)
{
    board->mouseMoved(event);
}




