#include"FileCopier.h"
#include"Chunk_queue.h"
#include<iostream>
#include<fstream>
#include<thread>
#include<atomic>

bool execute_copy(const fs::path& source_path, const fs::path& target_path) {
	constexpr size_t CHUNK_SIZE = 64 * 1024;
	constexpr size_t MAX_QUEUE_SIZE = 16;
	Chunk_queue chunk_queue(MAX_QUEUE_SIZE, CHUNK_SIZE);
	std::atomic<bool> failed{ false };

	// Thread 1: Reader (Producer)
	std::thread the_reader([&source_path, &chunk_queue, &failed]() {
		std::ifstream src(source_path, std::ios::binary);
		if (!src) {
			std::cerr << "ERROR: Failed to open source file for reading\n";
			failed = true;
			chunk_queue.set_finished();
			return;
		}

		DataChunk chunk;
		chunk.data.resize(CHUNK_SIZE);

		while (src) {
			src.read(chunk.data.data(), CHUNK_SIZE);
			chunk.size = static_cast<size_t>(src.gcount());

			if (chunk.size > 0 && !chunk_queue.push(chunk))
				break;

			if (src.eof())
				break;
		}
		if (src.bad()) {
			std::cerr << "ERROR: Read error on source file\n";
			failed = true;
		}
		chunk_queue.set_finished();
		});

	// Thread 2: Writer (Consumer)
	std::thread the_writer([&target_path, &chunk_queue, &failed]() {
		std::ofstream dst(target_path, std::ios::binary);
		if (!dst) {
			std::cerr << "Error: Failed to open target file for writing.\n";
			failed = true;
			chunk_queue.set_finished();
			return;
		}
		DataChunk chunk;
		chunk.data.resize(CHUNK_SIZE);
		while (chunk_queue.pop(chunk))
		{
			dst.write(chunk.data.data(), static_cast<std::streamsize>(chunk.size));
			if (!dst) {
				std::cerr << "Error: Write error on target file.\n";
				failed = true;
				chunk_queue.set_finished();
				return;
			}
		}
		dst.flush();
		if (!dst) {
			std::cerr << "Error: Failed to flush target file.\n";
			failed = true;
		}

		});
	the_reader.join();
	the_writer.join();
	return !failed;
}
