#include "wire.hpp"
#include "config.hpp"

#include <asio.hpp>
#include <iostream>
#include <map>
#include <deque>

using asio::ip::tcp;

#ifdef _WIN32
constexpr bool reuseListerningAddress = false;
#else
constexpr bool reuseListerningAddress = true;
#endif

using rpg::Id;

class Server;

class Session : public std::enable_shared_from_this<Session> {
private:
	Server& server_;
	Id id_;
	tcp::socket socket_;
	asio::streambuf input_{ wire::maxLine + 2 };
	std::deque<std::string> output_;
	std::size_t pending_ = 0;
	bool finishing_ = false;
	bool closed_ = false;

	void write() {
		asio::async_write(socket_, asio::buffer(output_.front()),
			[self = shared_from_this()](std::error_code error, std::size_t) {
			if (error || self->closed_) {
				self->close();
				return;
			}
			self->pending_ -= self->output_.front().size();
			self->output_.pop_front();
			if (!self->output_.empty()) {
				self->write();
			}
			else if (self->finishing_) {
				self->close();
			}
		});
	}
public:
	Session(Server& server, Id id, tcp::socket socket)
		:server_(server), id_(id), socket_(std::move(socket)) {}

	void read();
	void send(std::string message) {
		if (finishing_ || closed_) return;
		message += '\n';
		pending_ += message.size();
		if (pending_ > 64 * 1024) {
			close();
			return;
		}
		output_.push_back(std::move(message));
		if (output_.size() == 1) {
			write();
		}
	}
	void finish() {
		finishing_ = true;
		if (output_.empty()) {
			close();
		}
	}
	void close();
};

class Server {
private:
	tcp::acceptor acceptor_;
	rpg::Game game_;
	std::map<Id, std::shared_ptr<Session>> sessions_;
	Id next_ = 1;

	void reply(Id id, const std::string& message) {
		const auto session = sessions_.find(id);
		if (session != sessions_.end()) {
			session->second->send(message);
		}
	}

	void deliver(const std::vector<rpg::Event>& events) {
		for (const auto& event : events)
			reply(event.recipient, event.text);
	}

	void accept() {
		acceptor_.async_accept([this](std::error_code error, tcp::socket socket) {
			if (error == asio::error::operation_aborted) {
				return;
			}
			if (!error && sessions_.size() < 64) {
				const auto id = next_++;
				auto session = std::make_shared<Session>(*this, id, std::move(socket));
				sessions_.emplace(id, session);
				std::cout << "Connected " << id << std::endl;
				session->send("HELLO " + std::to_string(id));
				deliver(game_.join(id));
				session->read();
			}
			accept();
		});
	}
public:
	Server(asio::io_context& io, tcp::endpoint endpoint, rpg::World world)
		:acceptor_(io, endpoint, reuseListerningAddress), game_(std::move(world)) {
		accept();
	}

	void command(Id id, const std::string& line) {
		if (line == "quit") {
			const auto session = sessions_.at(id);
			session->send("BYE");
			session->finish();
		} else {
			deliver(game_.command(id, line));
		}
	}

	void disconnected(Id id) {
		sessions_.erase(id);
		std::cout << "Disconnected: " << id << std::endl;
		deliver(game_.leave(id));
	}
};


void Session::read() {
	if (finishing_ || closed_) return;
	asio::async_read_until(socket_, input_, '\n',
		[self = shared_from_this()](std::error_code error, std::size_t) {
		if (error) {
			if (error == asio::error::not_found)
				self->send("ERROR Command too long");
			self->finish();
			return;
		}
		std::istream input(&self->input_);
		std::string line;
		std::getline(input, line);
		wire::stripCR(line);
		if (line.size() > wire::maxLine || line.find_first_of("\r\0", 0, 2) != std::string::npos) {
			self->send("ERROR Invalid command");
		}
		else {
			self->server_.command(self->id_, line);
		}
		self->read();
	});
}

void Session::close() {
	if (closed_) return;
	const auto keepAlive = shared_from_this();
	closed_ = true;
	std::error_code error;
	socket_.close(error);
	server_.disconnected(id_);
}



int main(int argc, char** argv) {
	try {
		if (argc > 3) {
			throw std::invalid_argument("Usage: rpg_server [port] [bind_address] [world_file]");
		}
		const auto port = wire::port(argc > 1 ? argv[1] : wire::defaultPort);
		const auto address = asio::ip::make_address(argc > 2 ? argv[2] : "127.0.0.1");
		asio::io_context io;
		Server server(io, { address, port }, rpg::loadWorld(argc > 3 ? argv[3] : "world/demo.ini"));
		std::cout << "Listening on " << address << ':' << port << std::endl;
		io.run();
	} catch (const std::exception& error) {
		std::cerr << "Server: " << error.what() << '\n';
		return 1;
	}
}