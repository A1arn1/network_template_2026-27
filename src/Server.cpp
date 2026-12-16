#include "Server.h"

Server::~Server()
{
	stop();
}

void Server::stop()
{
	running = false;
}

void Server::init()
{
	// create listener and bind to port 53000
	if (listener == nullptr)
	{
		listener = std::make_unique<sf::TcpListener>();
	}

	listener->setBlocking(false);

	if (listener->listen(53000) != sf::Socket::Status::Done)
	{
		std::cout << "Couldn't bind listener to port 53000." << std::endl;
		running = false;
	}
	else
	{
		std::cout << "Server listening on port 53000" << std::endl;
	}
}

void Server::input()
{
	while (running)
	{
		std::string str;
		std::getline(std::cin, str);
		std::cin.clear();

		if (str.empty())
		{
			continue;
		}

		// send host message to every connected client
		std::lock_guard<std::mutex> lck(mutex);
		for (std::unique_ptr<sf::TcpSocket>& connection : connections)
		{
			auto status = connection->send(reinterpret_cast<const char*>(str.data()), str.length());
			if (status != sf::Socket::Status::Done)
			{
				std::cout << "Failed to send message to client" << std::endl;
			}
		}
	}
}

void Server::listen(sf::TcpSocket& c_socket)
{
	bool continue_receiving = true;
	char data[1028];
	std::size_t received = 0;

	// selector lets us check for messages without getting stuck on receive
	sf::SocketSelector selector;
	selector.add(c_socket);

	while (continue_receiving && running)
	{
		if (!selector.wait(sf::milliseconds(100)))
		{
			continue;
		}

		// leave one space at the end for the null terminator
		sf::Socket::Status status = c_socket.receive(data, 1027, received);

		if (status == sf::Socket::Status::Done)
		{
			data[received] = '\0';
			relay(data, c_socket);
			std::cout << reinterpret_cast<char*>(data) << std::endl;
		}
		else
		{
			continue_receiving = false;
			std::cout << "Disconnected" << std::endl;
		}
	}
}

void Server::relay(std::string buffer, sf::TcpSocket& c_socket)
{
	const char* message = reinterpret_cast<const char*>(buffer.data());

	std::lock_guard<std::mutex> lck(mutex);
	for (std::unique_ptr<sf::TcpSocket>& connection : connections)
	{
		// skip the client that sent the message
		if (connection->getRemotePort() != c_socket.getRemotePort())
		{
			auto status = connection->send(message, buffer.size());
			if (status != sf::Socket::Status::Done)
			{
				std::cout << "Failed to relay message" << std::endl;
			}
		}
	}
}

void Server::run()
{
	// let the host type messages in the console too
	std::thread input_thread([this] { input(); });
	input_thread.detach();

	while (running)
	{
		auto new_sock = std::make_unique<sf::TcpSocket>();
		sf::Socket::Status status = listener->accept(*new_sock);

		if (status == sf::Socket::Status::Done)
		{
			new_sock->setBlocking(true);
			sf::TcpSocket* sock_ptr = new_sock.get();
			unsigned short port = sock_ptr->getRemotePort();
			std::cout << "Client connected @ " << port << std::endl;

			{
				std::lock_guard<std::mutex> lck(mutex);
				connections.emplace_back(std::move(new_sock));
			}

			// listen for this client on a worker thread and clean it up on disconnect
			workers.emplace_back([this, sock_ptr] {
				listen(*sock_ptr);
				std::cout << "Disconnect detected" << std::endl;
				std::lock_guard<std::mutex> lck(mutex);
				for (std::size_t i = 0; i < connections.size(); i++)
				{
					if (connections[i].get() == sock_ptr)
					{
						connections.erase(std::next(connections.begin(), i));
						break;
					}
				}
			});
		}
		else if (status == sf::Socket::Status::NotReady)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
		else
		{
			if (running)
			{
				std::cout << "Connection failed on server side" << std::endl;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}
	}

	// wait for all the client threads to finish
	for (auto& worker : workers)
	{
		worker.join();
	}
	workers.clear();
}
