//
// Created by Szymon on 09/11/2026.
//

#include "../include/IsoStream.h"

#include <iostream>

#include "definitions.h"

void IsoStream::start()
{
    event_thread_ = std::thread(&IsoStream::eventLoop, this);
}

void IsoStream::stop()
{
    streaming_ = false;
    if (event_thread_.joinable())
    {
        event_thread_.join();
    } else
    {
        eventLoop();
    }

    for (auto *transfer: transfers_)
    {
        libusb_free_transfer(transfer);
    }
    transfers_.clear();
    transfer_buffers_.clear();
}

bool IsoStream::prepareAndSubmitTransfers(libusb_device_handle *handle)
{
    transfer_buffers_.assign(IsoCommunication::ISO_TRANSFERS,
                             std::vector<
                                 std::uint8_t>(IsoCommunication::ISO_PACKETS * IsoCommunication::ISO_PACKET_LEN));
    for (int i = 0; i < IsoCommunication::ISO_TRANSFERS; i++)
    {
        libusb_transfer *transfer = libusb_alloc_transfer(IsoCommunication::ISO_PACKETS);
        if (nullptr == transfer)
        {
            return false;
        }
        transfers_.push_back(transfer); // owned from now

        libusb_fill_iso_transfer(transfer, handle, ENDPOINT_2_ADDR, transfer_buffers_[i].data(),
                                 static_cast<int>(transfer_buffers_[i].size()), IsoCommunication::ISO_PACKETS,
                                 &IsoStream::onIsoTransfer, this, IsoCommunication::ISO_TIMEOUT);
        libusb_set_iso_packet_lengths(transfer, IsoCommunication::ISO_PACKET_LEN);

        const int rc = libusb_submit_transfer(transfer);
        if (0 != rc)
        {
            std::cerr << "[iso] submit #" << i << " failed: " << libusb_error_name(rc) << "\n";
            return false;
        }
        ++transfers_in_flight_;
    }
    return true;
}

bool IsoStream::read(std::vector<uint8_t> &out, const std::chrono::milliseconds timeout)
{
    std::unique_lock lock(queue_mutex_);
    if (false == queue_cv_.wait_for(lock, timeout, [this]
    {
        return false == queue_.empty();
    }))
    {
        std::cout<<"No data in queue lol\n";
        return false;
    }
    out = std::move(queue_.front());
    queue_.pop_front();
    return true;
}

void IsoStream::reset()
{
    // Reset all states and vars before
    details_.bytes_received_ = 0;
    details_.dropped_chunks_ = 0;
    details_.iso_packet_errors_ = 0;
    details_.partial_packets_ = 0;
    streaming_ = true;
    queue_.clear();
}

IsoCommunication::Details IsoStream::stats() const
{
    return details_;
}

void IsoStream::onIsoTransfer(libusb_transfer *transfer)
{
    static_cast<IsoStream *>(transfer->user_data)->handleIsoTransfer(transfer);
}

void IsoStream::handleIsoTransfer(libusb_transfer *transfer)
{
    static std::atomic<std::uint64_t> callbacks{0};
    static const char *status_names[] = {"COMPLETED", "ERROR", "TIMED_OUT", "CANCELLED", "STALL", "NO_DEVICE", "OVERFLOW"};
    const auto n = ++callbacks;
    const bool verbose = n <= 20 || n % 200 == 0;
    const auto status = static_cast<unsigned>(transfer->status);

    if (verbose)
    {
        std::cerr << "[iso] cb#" << n << " status=" << (status < 7 ? status_names[status] : "?")
                  << " actual_length=" << transfer->actual_length
                  << " packets=" << transfer->num_iso_packets << "\n";
    }

    if (LIBUSB_TRANSFER_COMPLETED == transfer->status)
    {
        std::vector<std::uint8_t> chunk;
        chunk.reserve(transfer->actual_length);
        int with_data = 0, empty = 0, bad = 0, partial = 0;
        int first_bad_status = -1;
        for (int i = 0; i < transfer->num_iso_packets; i++)
        {
            const auto &packet = transfer->iso_packet_desc[i];
            if (LIBUSB_TRANSFER_COMPLETED != packet.status)
            {
                ++details_.iso_packet_errors_;
                ++bad;
                if (first_bad_status < 0) { first_bad_status = packet.status; }
                continue;
            }
            if (0 == packet.actual_length)
            {
                ++empty;
                continue;
            }
            // Every packet must hold whole frames only. If not, we cannot know where a frame starts,
            // so the whole packet is dropped and counted. The next packet starts clean again.
            if (0 != packet.actual_length % IsoCommunication::FRAME_SIZE)
            {
                const auto total = ++details_.partial_packets_;
                ++partial;
                // Log the first 50, then every 1000th, so a broken stream does not flood the log
                if (total <= 50 || total % 1000 == 0)
                {
                    std::cerr << "[iso] partial packet #" << total << " cb#" << n << " index=" << i
                              << " length=" << packet.actual_length
                              << " (" << packet.actual_length / IsoCommunication::FRAME_SIZE << " frames + "
                              << packet.actual_length % IsoCommunication::FRAME_SIZE << " bytes)\n";
                }
                continue;
            }
            ++with_data;
            const std::uint8_t *data = libusb_get_iso_packet_buffer_simple(transfer, i);
            chunk.insert(chunk.end(), data, data + packet.actual_length);
        }

        if (verbose)
        {
            std::cerr << "[iso]   packets: with_data=" << with_data << " empty=" << empty << " bad=" << bad
                      << " partial=" << partial << " partial_total=" << details_.partial_packets_.load()
                      << (bad ? " first_bad_status=" + std::to_string(first_bad_status) : std::string{})
                      << " chunk_bytes=" << chunk.size() << "\n";
        }

        if (false == chunk.empty())
        {
            details_.bytes_received_ += chunk.size();
            {
                std::lock_guard lock(queue_mutex_);
                if (queue_.size() >= IsoCommunication::MAX_QUEUED_CHUNKS)
                {
                    std::cerr << "[iso] queue full, dropping oldest chunk\n";
                    queue_.pop_front();
                    ++details_.dropped_chunks_;
                }
                queue_.push_back(std::move(chunk));
                if (verbose)
                {
                    std::cerr << "[iso]   queue size now " << queue_.size() << "\n";
                    static auto last = std::chrono::steady_clock::now();
                    const auto now = std::chrono::steady_clock::now();
                    std::cerr << "[iso]   ms since previous cb: " << std::chrono::duration<double, std::milli>(now - last).count() << "\n";
                    last = now;
                }
            }
            queue_cv_.notify_one();
        }
    }

    // if we're still streaming, resubmit the same transfer to get continuous flow of data
    const bool dead = LIBUSB_TRANSFER_CANCELLED == transfer->status || LIBUSB_TRANSFER_NO_DEVICE == transfer->status;
    if (streaming_ && false == dead)
    {
        const int rc = libusb_submit_transfer(transfer);
        if (0 == rc)
        {
            return;
        }
        std::cerr << "[iso] RESUBMIT FAILED: " << libusb_error_name(rc) << "\n";
    } else
    {
        std::cerr << "[iso] not resubmitting: streaming=" << streaming_.load() << " dead=" << dead << "\n";
    }
    --transfers_in_flight_;
    std::cerr << "[iso] transfer finished, in_flight=" << transfers_in_flight_ << "\n";
}

void IsoStream::eventLoop() const
{
    timeval tv{0, 100'000};
    while (transfers_in_flight_ > 0)
    {
        if (false == streaming_)
        {
            // not found / already done / already canceled - we need to also check it here
            for (auto *transfer: transfers_)
            {
                libusb_cancel_transfer(transfer);
            }
        }
        // sleeps until OS reports that some transfer finished or until timeout
        libusb_handle_events_timeout_completed(nullptr, &tv, nullptr);
    }
}
