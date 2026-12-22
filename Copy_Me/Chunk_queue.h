// CopyMe.h : Include file for standard system include files,
// or project specific include files.

#pragma once

#include<vector>
#include<mutex>
#include<condition_variable>

struct DataChunk {
	std::vector<char> data;
	size_t size = 0;
};

class Chunk_queue {
	std::vector<DataChunk> slots;
	size_t head = 0;
	size_t tail = 0;
	size_t count = 0;
	std::mutex mtx;
	std::condition_variable cv_producer;
	std::condition_variable cv_consumer;
	bool is_finished = false;

public:
	Chunk_queue(size_t slot_count, size_t chunk_bytes);

	bool push(DataChunk&);

	bool pop(DataChunk&);

	void set_finished();
};

// TODO: Reference additional headers your program requires here.
