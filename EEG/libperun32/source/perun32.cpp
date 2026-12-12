//
// Created by Szymon on 06/11/2026.
//Perun32::

#include "../include/perun32.h"

#include <chrono>
#include <iostream>
#include <thread>

namespace
{
    const Commands::Command *selectConfigCommand(const Perun32::SamplingRate rate, const bool impedance_mode)
    {
        switch (rate)
        {
            case Perun32::SamplingRate::Hz500: return impedance_mode ? &Commands::ConfigImp500 : &Commands::Config500;
            case Perun32::SamplingRate::Hz1000: return impedance_mode ? &Commands::ConfigImp1000 : &Commands::Config1000;
            case Perun32::SamplingRate::Hz2000: return impedance_mode ? &Commands::ConfigImp2000 : &Commands::Config2000;
            case Perun32::SamplingRate::Hz4000: return impedance_mode ? &Commands::ConfigImp4000 : &Commands::Config4000;
            case Perun32::SamplingRate::Hz8000: return impedance_mode ? &Commands::ConfigImp8000 : &Commands::Config8000;
            case Perun32::SamplingRate::Hz16000: return impedance_mode ? &Commands::ConfigImp16000 : &Commands::Config16000;
            case Perun32::SamplingRate::Undefined: break;
        }
        return nullptr;
    }

        double samplingRateHz(const Perun32::SamplingRate rate)
    {
        switch (rate)
        {
            case Perun32::SamplingRate::Hz500: return 500.0;
            case Perun32::SamplingRate::Hz1000: return 1000.0;
            case Perun32::SamplingRate::Hz2000: return 2000.0;
            case Perun32::SamplingRate::Hz4000: return 4000.0;
            case Perun32::SamplingRate::Hz8000: return 8000.0;
            case Perun32::SamplingRate::Hz16000: return 16000.0;
            case Perun32::SamplingRate::Undefined: break;
        }
        return 0.0;
    }
}

Perun32::pImplPerun32::pImplPerun32(const uint16_t vid, const uint16_t pid)
    : amp_details{.vid_ = vid, .pid_ = pid} {}

Perun32::pImplPerun32::~pImplPerun32()
{
    disconnect();
}

bool Perun32::pImplPerun32::connect()
{
    if (State::DISCONNECTED != state_)
    {
        last_error_ = "already connected";
        return false;
    }

    auto step{InitStep::INIT_LIBUSB};
    auto next = [&step](const bool ok, const InitStep on_ok)
    {
        step = ok ? on_ok : InitStep::FAILED;
    };

    while (InitStep::DONE != step && InitStep::FAILED != step)
    {
        switch (step)
        {
            case InitStep::INIT_LIBUSB:
                next(evaluateDeviceResponse(libusb_init_context(nullptr, nullptr, 0)), InitStep::OPEN_DEVICE);
                break;

            case InitStep::OPEN_DEVICE:
                device_handle_ = libusb_open_device_with_vid_pid(nullptr, amp_details.vid_, amp_details.pid_);
                if (nullptr == device_handle_)
                {
                    last_error_ = "amplifier not found or cannot be opened";
                    step = InitStep::FAILED;
                    break;
                }
                {
                    // model (A,B,C,D) from bcdDevice
                    libusb_device_descriptor descriptor{};
                    libusb_get_device_descriptor(libusb_get_device(device_handle_), &descriptor);
                    amp_details.device_model_ = descriptor.bcdDevice;
                }
                step = InitStep::PREPARE_INTERFACE;
                break;

            case InitStep::PREPARE_INTERFACE:
                libusb_set_auto_detach_kernel_driver(device_handle_, 1);
                next(evaluateDeviceResponse(libusb_claim_interface(device_handle_, PERUN_INTERFACE_ID))
                     && setAltSetting(AltSetting::CONTROL),
                     InitStep::WAIT_READY);
                break;

            case InitStep::WAIT_READY:
                next(setAltSetting(AltSetting::CONTROL) && checkIfAmplifierIsReady(), InitStep::CHECK_LINK);
                break;

            case InitStep::CHECK_LINK:
                next(setAltSetting(AltSetting::EP6_BULK_OUT_EP8_BULK_IN) && sendCommandByBulk(&Commands::CheckData),
                     InitStep::POWER_ON);
                break;

            case InitStep::POWER_ON:
                next(powerOnADCs(), InitStep::INIT_ADC);
                break;

            case InitStep::INIT_ADC:
                next(sendCommandByBulk(&Commands::InitData), InitStep::STOP_ADC);
                break;

            case InitStep::STOP_ADC:
                next(sendCommandByBulk(&Commands::Stop), InitStep::DONE);
                break;

            default:
                last_error_ = "invalid connect step";
                step = InitStep::FAILED;
                break;
        }
    }
    if (InitStep::FAILED == step)
    {
        disconnect(); // the only cleanup place; keeps last_error_
        return false;
    }
    state_ = State::IDLE;
    return true;
}

void Perun32::pImplPerun32::disconnect()
{
    if (State::RUNNING == state_)
    {
        stop();
    }
    else if (State::IMPEDANCE == state_)
    {
        stopImpedance();
    }

    if (nullptr != device_handle_)
    {
        sendCommandByBulk(&Commands::PowerOff);
        libusb_release_interface(device_handle_, PERUN_INTERFACE_ID);
        libusb_close(device_handle_);
        device_handle_ = nullptr;
    }
    libusb_exit(nullptr);
    state_ = State::DISCONNECTED;
}

// Should we parse data when user wants it or automatically after acquisition?
bool Perun32::pImplPerun32::readSamples(std::vector<Sample> &out, const std::chrono::milliseconds timeout)
{
    out.clear();
    if (State::IMPEDANCE == state_)
    {
        last_error_ = "busy: impedance measurement is running";
        return false;
    }

    std::vector<std::uint8_t> chunk{};
    if (false == stream_.read(chunk, timeout))
    {
        return false;
    }
    parser_.push(chunk, out);
    return true;
}

bool Perun32::pImplPerun32::start(const std::function<double()> &clock)
{
    if (false == requireIdle())
    {
        return false;
    }

    // Sampling rate needs to be set before
    if (SamplingRate::Undefined == communication_details.sampling_rate)
    {
        last_error_ = "undefined sampling rate";
        return false;
    }

    // In impedance configuration the amp injects the test current into the electrodes, EEG would be spoiled by it
    if (true == communication_details.impedance_mode)
    {
        last_error_ = "amplifier is set for impedance, call setSamplingRate(rate, false) first";
        return false;
    }

    if (false == static_cast<bool>(clock))
    {
        last_error_ = "clock function not given";
        return false;
    }

    // Match amp clock with the given clock right before the acquisition starts
    std::uint32_t amp_start_time_us{};
    double pi_start_time_s{};
    if (false == matchClocks(clock, amp_start_time_us, pi_start_time_s))
    {
        return false;
    }

    // Start acquisition
    if (false == sendCommandByBulk(&Commands::Start))
    {
        return false;
    }

    parser_.init(amp_start_time_us, pi_start_time_s);
    if (false == beginStreaming())
    {
        return false;
    }
    state_ = State::RUNNING;
    return true;
}

bool Perun32::pImplPerun32::stop()
{
    if (State::RUNNING != state_)
    {
        last_error_ = "state not running";
        return false;
    }

    abortStreaming();
    state_ = State::IDLE;
    return true;
}

bool Perun32::pImplPerun32::startImpedance()
{
    if (false == requireIdle())
    {
        return false;
    }

    const SamplingRate rate = communication_details.sampling_rate;
    if (SamplingRate::Undefined == rate)
    {
        last_error_ = "undefined sampling rate";
        return false;
    }

    // the amp has to work in special configuration, in which it injects a small AC
    if (false == configureSampling(rate, true))
    {
        return false;
    }

    impedance_.start(samplingRateHz(rate), ImpedanceMeasurement::MICROVOLTS_PER_COUNT);
    parser_.init(0, 0.0); // timestamps are not needed, the parser just has to start from scratch

    if (false == sendCommandByBulk(&Commands::Start) || false == beginStreaming())
    {
        const std::string error = last_error_;
        configureSampling(rate, false); // best effort - give the amp its normal settings back
        last_error_ = error;
        return false;
    }
    state_ = State::IMPEDANCE;
    return true;
}

bool Perun32::pImplPerun32::stopImpedance()
{
    if (State::IMPEDANCE != state_)
    {
        last_error_ ="impedance measurement not running";
        return false;
    }

    const SamplingRate rate = communication_details.sampling_rate;
    const bool stopped = abortStreaming();
    state_ = State::IDLE;

    // normal setting back, so the next startAcquisition gets clean EEG
    return configureSampling(rate, false) && stopped;
}

bool Perun32::pImplPerun32::readImpedance(std::array<double, 32> &out, std::chrono::milliseconds timeout)
{
    if (State::IMPEDANCE != state_)
    {
        last_error_ = "impedance measurement not running";
        return false;
    }

    std::vector<std::uint8_t> chunk{};
    if (false == stream_.read(chunk, timeout))
    {
        return false;
    }

    std::vector<Sample> samples{};
    parser_.push(chunk, samples);
    for (const auto& sample : samples)
    {
        impedance_.push(sample.channels);
    }
    out = impedance_.kiloOhms();

    // Models A and B have GSR instead of the last aux channel, the amp does not inject the test current there
    if (ImpedanceMeasurement::MODEL_A == amp_details.device_model_ || ImpedanceMeasurement::MODEL_B == amp_details.device_model_)
    {
        out[31] = std::numeric_limits<double>::infinity();
    }
    return true;
}

bool Perun32::pImplPerun32::setSamplingRate(const SamplingRate sampling_rate, const bool impedance_mode)
{
    if (false == requireIdle())
    {
        return false;
    }
    return configureSampling(sampling_rate, impedance_mode);
}

bool Perun32::pImplPerun32::sendCommandByBulk(const Commands::Command *command_data,
                                              std::vector<std::uint8_t> *response)
{
    int transferred{0};
    // send command to bulk OUT endpoint
    int status = libusb_bulk_transfer(
        device_handle_,
        ENDPOINT_6_BULK_OUT_ADDR,
        const_cast<uint8_t *>(command_data->data_out.data()),
        static_cast<int>(command_data->data_out.size()),
        &transferred,
        DEFAULT_TIMEOUT);

    if (false == evaluateDeviceResponse(status) || transferred != static_cast<int>(command_data->data_out.size()))
    {
        return false;
    }

    // read response from bulk IN endpoint
    std::vector<uint8_t> response_buffer(ResponseLength::BULK);
    status = libusb_bulk_transfer(
        device_handle_,
        ENDPOINT_8_BULK_IN_ADDR,
        response_buffer.data(),
        static_cast<int>(response_buffer.size()),
        &transferred,
        DEFAULT_TIMEOUT);

    if (false == evaluateDeviceResponse(status) || transferred != static_cast<int>(command_data->data_in.size()))
    {
        return false;
    }

    // masked verification
    int mismatches{0};
    for (size_t i = 0; i < command_data->data_in.size(); i++)
    {
        const uint8_t masked_response = response_buffer[i] & command_data->data_in_mask[i];
        if (const uint8_t expected_byte = command_data->data_in[i];
            masked_response != expected_byte)
        {
            mismatches++;
        }
        if (mismatches > 10)
        {
            last_error_ = ">10 mismatches in response";
            break;
        }
    }

    // MISMATCHES allowed value according to Braintech's driver
    if (0 != mismatches)
    {
        return false;
    }

    if (nullptr != response)
    {
        response_buffer.resize(command_data->data_in.size());
        *response = std::move(response_buffer);
    }
    return true;
}

bool Perun32::pImplPerun32::abortStreaming()
{
    stream_.stop();

    // back to bulk settings
    setAltSetting(AltSetting::EP6_BULK_OUT_EP8_BULK_IN);
    return sendCommandByBulk(&Commands::Stop);
}

bool Perun32::pImplPerun32::requireIdle()
{
    switch(state_)
    {
        case State::IDLE:
            return true;
        case State::RUNNING:
            last_error_ = "busy: EEG acquisition is running";
            break;
        case State::IMPEDANCE:
            last_error_ = "busy: EEG acquisition is impedance";
            break;
        default:
            last_error_ = "amplifier not connected";
            break;
    }
    return false;
}

bool Perun32::pImplPerun32::configureSampling(const SamplingRate rate, const bool impedance_mode)
{
    const Commands::Command *command = selectConfigCommand(rate, impedance_mode);
    if (nullptr == command)
    {
        last_error_ = "undefined sampling rate";
        return false;
    }

    communication_details.sampling_rate = SamplingRate::Undefined;
    if (false == sendCommandByBulk(command))
    {
        return false;
    }

    communication_details.sampling_rate = rate;
    communication_details.impedance_mode = impedance_mode;
    return true;
}

bool Perun32::pImplPerun32::beginStreaming()
{
    // For 16khz we need to change for iso endpoint for better bandwidth
    const auto iso_alt_setting = SamplingRate::Hz16000 == communication_details.sampling_rate
                                     ? AltSetting::EP2_ISO1_IN_EP6_BULK_OUT_EP8_BULK_IN
                                     : AltSetting::EP2_ISO2_IN_EP6_BULK_OUT_EP8_BULK_IN;
    auto ok = setAltSetting(iso_alt_setting);
    if (true == ok)
    {
        stream_.reset();
        ok = stream_.prepareAndSubmitTransfers(device_handle_);
    }

    if (false == ok)
    {
        abortStreaming();
        return false;
    }

    // start acquiring data to stream queue
    stream_.start();
    return true;
}

std::string Perun32::pImplPerun32::getLastError()
{
    return last_error_;
}

bool Perun32::pImplPerun32::checkIfAmplifierIsReady()
{
    std::vector<std::uint8_t> data(AmpStatus::RESPONSE_LENGTH);
    for (int attempt = 0; attempt < AmpStatus::CHECK_MAX_ATTEMPTS; attempt++)
    {
        int response = libusb_control_transfer(
            device_handle_,
            0xC0, // bit 7 - device-to-host, bit 6-5 - vendor specific request, bit 4-0 - usb device
            AmpStatus::COMMAND, // perun32's own specific command for report vendor status,
            0,
            0,
            data.data(),
            data.size(),
            DEFAULT_TIMEOUT);

        if (true == evaluateDeviceResponse(response) && response == 9)
        {
            if (data.at(0) == static_cast<std::uint8_t>(AmpStatus::VC_STATUS::VERSION))
            {
                if (data.at(1) == static_cast<std::uint8_t>(AmpStatus::VC_STATUS::READY)) // VC_ST_READY
                {
                    return evaluateDeviceResponse(response);
                }
                if (data.at(1) == static_cast<std::uint8_t>(AmpStatus::VC_STATUS::STARTUP)) // VS_ST_STARTUP
                {
                    // if chipset is starting then wait and try again
                    std::this_thread::sleep_for(std::chrono::milliseconds(300));
                    continue;
                }
            }
        }
        // if USB transfer failed or returned unknown status, wait briefly before retrying
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return false;
}

bool Perun32::pImplPerun32::evaluateDeviceResponse(const int &response)
{
    if (response >= 0)
    {
        return true;
    }
    last_error_ = libusb_strerror(response);
    return false;
}

bool Perun32::pImplPerun32::powerOnADCs()
{
    for (int attempt = 0; attempt < POWER_ON_ADCS_MAX_ATTEMPTS; attempt++)
    {
        if (sendCommandByBulk(&Commands::PowerOn))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (sendCommandByBulk(&Commands::CheckData))
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(150));
                return true;
            }
        }
        setAltSetting(AltSetting::CONTROL);
        setAltSetting(AltSetting::EP6_BULK_OUT_EP8_BULK_IN);
    }
    last_error_ = "cannot power on ADC controller";
    return false;
}

bool Perun32::pImplPerun32::matchClocks(const std::function<double()> &clock, std::uint32_t &amp_start_time_us, double &pi_start_time_s)
{
    // The amp read its counter somewhere between us sending the command and getting the answer,
    // so as the clock time we take the middle (the Braintech driver does the same)
    std::vector<std::uint8_t> response;
    const double before_s = clock();
    if (false == sendCommandByBulk(&Commands::GetTime, &response))
    {
        return false;
    }
    const double after_s = clock();

    // The counter is in the low 4 bits of response bytes 1..6, least significant nibble first
    amp_start_time_us = 0;
    for (int nibble = 0; nibble < 6; nibble++)
    {
        amp_start_time_us |= static_cast<std::uint32_t>(response[1 + nibble] & 0x0F) << (4 * nibble);
    }
    pi_start_time_s = (before_s + after_s) / 2.0;
    return true;
}

bool Perun32::pImplPerun32::setAltSetting(const AltSetting alt)
{
    if (true == evaluateDeviceResponse(
            libusb_set_interface_alt_setting(device_handle_, PERUN_INTERFACE_ID, static_cast<uint8_t>(alt))))
    {
        current_alt_setting_ = alt;
        return true;
    }
    return false;
}
