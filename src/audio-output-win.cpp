/*
Multidestination Studio
Copyright (C) 2026 sebts

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "audio-output.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <initguid.h>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <ksmedia.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace AudioOutput {

namespace {

template<typename T> void SafeRelease(T *&p)
{
	if (p) {
		p->Release();
		p = nullptr;
	}
}

std::string Utf8(const wchar_t *w)
{
	if (!w)
		return std::string();
	const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
	std::string s(n > 0 ? size_t(n - 1) : 0, '\0');
	if (n > 1)
		WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr);
	return s;
}

std::wstring Wide(const std::string &s)
{
	const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
	std::wstring w(n > 0 ? size_t(n - 1) : 0, L'\0');
	if (n > 1)
		MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
	return w;
}

/* COM sur le fil appelant (déjà initialisé par Qt sur le fil principal). */
struct ComScope {
	bool ok;
	ComScope() : ok(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {}
	~ComScope()
	{
		if (ok)
			CoUninitialize();
	}
};

IMMDeviceEnumerator *Enumerator()
{
	IMMDeviceEnumerator *e = nullptr;
	CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
			 reinterpret_cast<void **>(&e));
	return e;
}

bool IsFloat(const WAVEFORMATEX *f)
{
	if (f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT)
		return true;
	if (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE) {
		auto *x = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(f);
		return IsEqualGUID(x->SubFormat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT) != 0;
	}
	return false;
}

class WasapiStream : public Stream {
public:
	WasapiStream(const std::string &id, Pull pull_) : pull(std::move(pull_))
	{
		stopEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
		thread = std::thread([this, id]() { Run(id); });
		std::unique_lock<std::mutex> lock(mutex);
		cv.wait_for(lock, std::chrono::seconds(3), [this]() { return started; });
	}

	~WasapiStream() override
	{
		SetEvent(stopEvent);
		if (thread.joinable())
			thread.join();
		CloseHandle(stopEvent);
	}

	bool Ok() const { return ok.load(); }
	uint32_t SampleRate() const override { return rate; }
	uint32_t Channels() const override { return channels; }

private:
	void Signal(bool success)
	{
		std::lock_guard<std::mutex> lock(mutex);
		ok = success;
		started = true;
		cv.notify_all();
	}

	void Run(const std::string &id)
	{
		ComScope com;
		IMMDeviceEnumerator *enumerator = Enumerator();
		IMMDevice *device = nullptr;
		IAudioClient *client = nullptr;
		IAudioRenderClient *render = nullptr;
		WAVEFORMATEX *format = nullptr;
		HANDLE ready = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		const std::wstring wid = Wide(id);
		bool good = enumerator && SUCCEEDED(enumerator->GetDevice(wid.c_str(), &device)) &&
			    SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
						       reinterpret_cast<void **>(&client))) &&
			    SUCCEEDED(client->GetMixFormat(&format));
		if (good) {
			const REFERENCE_TIME buffer = 200000; /* 20 ms */
			good = SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
							    buffer, 0, format, nullptr)) &&
			       SUCCEEDED(client->SetEventHandle(ready)) &&
			       SUCCEEDED(client->GetService(__uuidof(IAudioRenderClient),
							    reinterpret_cast<void **>(&render)));
		}
		const bool isFloat = good && IsFloat(format);
		const bool isInt16 = good && !isFloat && format->wBitsPerSample == 16;
		UINT32 bufferFrames = 0;
		good = good && (isFloat || isInt16) && SUCCEEDED(client->GetBufferSize(&bufferFrames));
		if (good) {
			rate = format->nSamplesPerSec;
			channels = format->nChannels;
			good = SUCCEEDED(client->Start());
		}
		Signal(good);

		std::vector<float> temp;
		const HANDLE waits[2] = {stopEvent, ready};
		while (good) {
			const DWORD r = WaitForMultipleObjects(2, waits, FALSE, 200);
			if (r == WAIT_OBJECT_0)
				break;
			UINT32 padding = 0;
			if (FAILED(client->GetCurrentPadding(&padding)))
				break;
			const UINT32 frames = bufferFrames - padding;
			if (frames == 0)
				continue;
			BYTE *data = nullptr;
			if (FAILED(render->GetBuffer(frames, &data)))
				break;
			temp.assign(size_t(frames) * channels, 0.0f);
			pull(temp.data(), frames, channels);
			if (isFloat) {
				memcpy(data, temp.data(), temp.size() * sizeof(float));
			} else {
				auto *out = reinterpret_cast<int16_t *>(data);
				for (size_t i = 0; i < temp.size(); i++) {
					const float v = std::max(-1.0f, std::min(1.0f, temp[i]));
					out[i] = int16_t(v * 32767.0f);
				}
			}
			render->ReleaseBuffer(frames, 0);
		}

		if (client)
			client->Stop();
		SafeRelease(render);
		SafeRelease(client);
		SafeRelease(device);
		SafeRelease(enumerator);
		if (format)
			CoTaskMemFree(format);
		CloseHandle(ready);
		if (!started)
			Signal(false);
	}

	Pull pull;
	HANDLE stopEvent = nullptr;
	std::thread thread;
	std::mutex mutex;
	std::condition_variable cv;
	bool started = false;
	std::atomic<bool> ok{false};
	uint32_t rate = 48000;
	uint32_t channels = 2;
};

} // namespace

bool Supported()
{
	return true;
}

std::vector<Device> Devices()
{
	std::vector<Device> list;
	ComScope com;
	IMMDeviceEnumerator *enumerator = Enumerator();
	IMMDeviceCollection *collection = nullptr;
	if (!enumerator || FAILED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection))) {
		SafeRelease(enumerator);
		return list;
	}
	UINT count = 0;
	collection->GetCount(&count);
	for (UINT i = 0; i < count; i++) {
		IMMDevice *device = nullptr;
		if (FAILED(collection->Item(i, &device)))
			continue;
		Device d;
		LPWSTR id = nullptr;
		if (SUCCEEDED(device->GetId(&id))) {
			d.id = Utf8(id);
			CoTaskMemFree(id);
		}
		IPropertyStore *props = nullptr;
		if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &props))) {
			PROPVARIANT name;
			PropVariantInit(&name);
			if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &name)) && name.vt == VT_LPWSTR)
				d.name = Utf8(name.pwszVal);
			PropVariantClear(&name);
			SafeRelease(props);
		}
		IAudioClient *client = nullptr;
		if (SUCCEEDED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
					       reinterpret_cast<void **>(&client)))) {
			WAVEFORMATEX *format = nullptr;
			if (SUCCEEDED(client->GetMixFormat(&format))) {
				d.channels = format->nChannels;
				CoTaskMemFree(format);
			}
			SafeRelease(client);
		}
		SafeRelease(device);
		if (!d.id.empty())
			list.push_back(d);
	}
	SafeRelease(collection);
	SafeRelease(enumerator);
	return list;
}

std::unique_ptr<Stream> Open(const std::string &deviceId, Pull pull)
{
	auto stream = std::make_unique<WasapiStream>(deviceId, std::move(pull));
	if (!stream->Ok())
		return nullptr;
	return stream;
}

} // namespace AudioOutput
