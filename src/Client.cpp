#include "Client.h"

void Client::connect()
{
	if (socket == nullptr)
	{
		socket = std::make_unique<sf::TcpSocket>();
	}

	// connect to localhost on port 53000
	if (socket->connect(*sf::IpAddress::fromString("127.0.0.1"), 53000) == sf::Socket::Status::Done)
	{
		std::cout << "You're connected!" << std::endl;
		connected = true;
	}
	else
	{
		std::cout << "failed to connect to 127.0.0.1:53000" << std::endl;
	}
}

void Client::input()
{
	while (running)
	{
		std::string str;
		std::getline(std::cin, str);
		std::cin.clear();

		if (connected && !str.empty())
		{
			auto status = socket->send(reinterpret_cast<const char*>(str.data()), str.length());
			if (status != sf::Socket::Status::Done)
			{
				std::cout << "Failed to send message" << std::endl;
			}
		}
	}
}

void Client::run()
{
	running = true;
	// run console input on its own thread so receiving doesn't block typing
	std::thread input_thread([this] { input(); });
	input_thread.detach();

	// selector lets us check for messages without getting stuck on receive
	sf::SocketSelector selector;
	selector.add(*socket);

	char static_buffer[1028];
	while (connected && running)
	{
		if (!selector.wait(sf::milliseconds(100)))
		{
			continue;
		}

		// leave one space at the end for the null terminator
		std::size_t received = 0;
		sf::Socket::Status status = socket->receive(static_buffer, 1027, received);

		if (status == sf::Socket::Status::Done)
		{
			static_buffer[received] = '\0';
			std::cout << static_buffer << std::endl;
		}
		else
		{
			connected = false;
			std::cout << "Clean disconnection" << std::endl;
		}
	}

	running = false;
}

void Client::stop()
{
	running = false;
}
