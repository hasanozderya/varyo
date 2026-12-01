#pragma once

#include <freertos/FreeRTOS.h>

#include <cstring>
#include <vector>

struct HostQueue {
    explicit HostQueue(size_t size) : itemSize(size), data(size) {}

    size_t itemSize;
    std::vector<uint8_t> data;
    bool available = false;
};

using QueueHandle_t = HostQueue*;

inline QueueHandle_t xQueueCreate(unsigned, size_t itemSize) {
    return new HostQueue(itemSize);
}

inline int xQueueReceive(QueueHandle_t queue, void* destination, TickType_t) {
    if (!queue || !queue->available)
        return 0;
    std::memcpy(destination, queue->data.data(), queue->itemSize);
    queue->available = false;
    return pdTRUE;
}

inline int xQueueSend(QueueHandle_t queue, const void* source, TickType_t) {
    if (!queue || queue->available)
        return 0;
    std::memcpy(queue->data.data(), source, queue->itemSize);
    queue->available = true;
    return pdTRUE;
}

inline int xQueueOverwrite(QueueHandle_t queue, const void* source) {
    if (!queue)
        return 0;
    std::memcpy(queue->data.data(), source, queue->itemSize);
    queue->available = true;
    return pdTRUE;
}
