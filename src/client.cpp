#include "wire.hpp"

#include <asio.hpp>
#include <iostream>
#include <thread>
#include <atomic>

using asio::ip::tcp;

int main(int argc, char** argv) {
	try {
		if (argc > 3) {
			throw std::invalid_argument("Usage: rpg_client [host] [port]");
		}
		asio::io_context io;
		tcp::resolver resolver(io);

		const auto port = wire::port(argc > 2 ? argv[2] : wire::defaultPort);
		tcp::socket socket(io);
		asio::connect(socket, resolver.resolve(argc > 1 ? argv[1] : "127.0.0.1", std::to_string(port)));

		std::atomic<bool> connected{ true };
		std::thread reader([&] {
			asio::streambuf buffer(64 * 1024);
			std::error_code error;
			while (asio::read_until(socket, buffer, '\n', error)) {
				std::istream input(&buffer);
				std::string line;
				std::getline(input, line);
				std::cout << line << std::endl;
			}
			connected = false;
			if (error != asio::error::eof)
				std::cerr << "Connection ended: " << error.message() << '\n';
		});

		std::error_code error;
		std::string line;
		while (connected && std::getline(std::cin, line) && connected) {
			wire::stripCR(line);
			if (line.size() > wire::maxLine) {
				std::cerr << "Command too long\n";
				continue;
			}
			asio::write(socket, asio::buffer(line + '\n'), error);
			if (error || line == "quit") break;
		}

		socket.shutdown(tcp::socket::shutdown_send, error);
		reader.join();
	}
	catch (const std::exception& error) {
		std::cerr << "Client: " << error.what() << '\n';
		return 1;
	}
}