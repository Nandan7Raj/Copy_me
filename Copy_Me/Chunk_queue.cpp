#include"Chunk_queue.h"
#include<utility>

Chunk_queue::Chunk_queue(size_t slot_count, size_t chunk_bytes) : slots(slot_count) {
	for (auto& slot : slots)
		slot.data.resize(chunk_bytes);
}

bool Chunk_queue::push(DataChunk& chunk) {
	std::unique_lock<std::mutex> lock(mtx);
	cv_producer.wait(lock, [this]() {
		return count < slots.size() || is_finished;
		});

	if (is_finished)
		return false;
	std::swap(chunk, slots[tail]);
	tail = (tail + 1) % slots.size();
	++count;
	cv_consumer.notify_one();
	return true;
}

bool Chunk_queue::pop(DataChunk& chunk) {
	std::unique_lock<std::mutex> lock(mtx);
	cv_consumer.wait(lock, [this]() {
		return count > 0 || is_finished;
		});
	if (count == 0) return false;
	std::swap(chunk, slots[head]);
	head = (head + 1) % slots.size();
	--count;
	cv_producer.notify_one();
	return true;
}

void Chunk_queue::set_finished() {
	std::lock_guard<std::mutex> lock(mtx);
	is_finished = true;
	cv_consumer.notify_all();
	cv_producer.notify_all();
}
