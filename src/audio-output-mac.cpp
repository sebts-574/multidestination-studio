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

#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>

#include <algorithm>

namespace AudioOutput {

namespace {

std::string ToString(CFStringRef s)
{
	if (!s)
		return std::string();
	char buffer[512] = {};
	if (CFStringGetCString(s, buffer, sizeof(buffer), kCFStringEncodingUTF8))
		return buffer;
	return std::string();
}

std::vector<AudioObjectID> AllDevices()
{
	AudioObjectPropertyAddress addr = {kAudioHardwarePropertyDevices, kAudioObjectPropertyScopeGlobal,
					   kAudioObjectPropertyElementMain};
	UInt32 size = 0;
	if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &addr, 0, nullptr, &size) != noErr)
		return {};
	std::vector<AudioObjectID> ids(size / sizeof(AudioObjectID));
	if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &addr, 0, nullptr, &size, ids.data()) != noErr)
		return {};
	return ids;
}

uint32_t OutputChannels(AudioObjectID id)
{
	AudioObjectPropertyAddress addr = {kAudioDevicePropertyStreamConfiguration, kAudioDevicePropertyScopeOutput,
					   kAudioObjectPropertyElementMain};
	UInt32 size = 0;
	if (AudioObjectGetPropertyDataSize(id, &addr, 0, nullptr, &size) != noErr || size == 0)
		return 0;
	std::vector<uint8_t> data(size);
	auto *list = reinterpret_cast<AudioBufferList *>(data.data());
	if (AudioObjectGetPropertyData(id, &addr, 0, nullptr, &size, list) != noErr)
		return 0;
	uint32_t channels = 0;
	for (UInt32 i = 0; i < list->mNumberBuffers; i++)
		channels += list->mBuffers[i].mNumberChannels;
	return channels;
}

std::string StringProperty(AudioObjectID id, AudioObjectPropertySelector selector)
{
	AudioObjectPropertyAddress addr = {selector, kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
	CFStringRef value = nullptr;
	UInt32 size = sizeof(value);
	if (AudioObjectGetPropertyData(id, &addr, 0, nullptr, &size, &value) != noErr || !value)
		return std::string();
	std::string s = ToString(value);
	CFRelease(value);
	return s;
}

AudioObjectID FindByUid(const std::string &uid)
{
	for (AudioObjectID id : AllDevices()) {
		if (OutputChannels(id) > 0 && StringProperty(id, kAudioDevicePropertyDeviceUID) == uid)
			return id;
	}
	return kAudioObjectUnknown;
}

class CoreAudioStream : public Stream {
public:
	CoreAudioStream(Pull pull_) : pull(std::move(pull_)) {}

	~CoreAudioStream() override
	{
		if (unit) {
			AudioOutputUnitStop(unit);
			AudioUnitUninitialize(unit);
			AudioComponentInstanceDispose(unit);
		}
	}

	bool Open(AudioObjectID device)
	{
		AudioComponentDescription desc = {};
		desc.componentType = kAudioUnitType_Output;
		desc.componentSubType = kAudioUnitSubType_HALOutput;
		desc.componentManufacturer = kAudioUnitManufacturer_Apple;
		AudioComponent comp = AudioComponentFindNext(nullptr, &desc);
		if (!comp || AudioComponentInstanceNew(comp, &unit) != noErr)
			return false;
		if (AudioUnitSetProperty(unit, kAudioOutputUnitProperty_CurrentDevice, kAudioUnitScope_Global, 0,
					 &device, sizeof(device)) != noErr)
			return false;

		Float64 nominal = 48000.0;
		AudioObjectPropertyAddress addr = {kAudioDevicePropertyNominalSampleRate,
						   kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
		UInt32 size = sizeof(nominal);
		AudioObjectGetPropertyData(device, &addr, 0, nullptr, &size, &nominal);
		rate = uint32_t(nominal > 0 ? nominal : 48000.0);
		channels = OutputChannels(device);
		if (channels == 0)
			return false;

		/* Flottant entrelacé sur tous les canaux de la sortie : chaque canal
		 * de l'unité va au canal du même numéro du périphérique. */
		AudioStreamBasicDescription fmt = {};
		fmt.mSampleRate = nominal;
		fmt.mFormatID = kAudioFormatLinearPCM;
		fmt.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
		fmt.mChannelsPerFrame = channels;
		fmt.mBitsPerChannel = 32;
		fmt.mFramesPerPacket = 1;
		fmt.mBytesPerFrame = 4 * channels;
		fmt.mBytesPerPacket = fmt.mBytesPerFrame;
		if (AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &fmt,
					 sizeof(fmt)) != noErr)
			return false;

		AURenderCallbackStruct cb = {Render, this};
		if (AudioUnitSetProperty(unit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb,
					 sizeof(cb)) != noErr)
			return false;
		return AudioUnitInitialize(unit) == noErr && AudioOutputUnitStart(unit) == noErr;
	}

	uint32_t SampleRate() const override { return rate; }
	uint32_t Channels() const override { return channels; }

private:
	static OSStatus Render(void *param, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 frames,
			       AudioBufferList *io)
	{
		auto *self = static_cast<CoreAudioStream *>(param);
		if (!io || io->mNumberBuffers == 0)
			return noErr;
		auto *out = static_cast<float *>(io->mBuffers[0].mData);
		const size_t count = size_t(frames) * self->channels;
		if (io->mBuffers[0].mDataByteSize < count * sizeof(float))
			return noErr;
		std::fill(out, out + count, 0.0f);
		self->pull(out, frames, self->channels);
		return noErr;
	}

	Pull pull;
	AudioUnit unit = nullptr;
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
	for (AudioObjectID id : AllDevices()) {
		const uint32_t channels = OutputChannels(id);
		if (channels == 0)
			continue;
		Device d;
		d.id = StringProperty(id, kAudioDevicePropertyDeviceUID);
		d.name = StringProperty(id, kAudioObjectPropertyName);
		d.channels = channels;
		if (!d.id.empty())
			list.push_back(d);
	}
	return list;
}

std::unique_ptr<Stream> Open(const std::string &deviceId, Pull pull)
{
	const AudioObjectID device = FindByUid(deviceId);
	if (device == kAudioObjectUnknown)
		return nullptr;
	auto stream = std::make_unique<CoreAudioStream>(std::move(pull));
	if (!stream->Open(device))
		return nullptr;
	return stream;
}

} // namespace AudioOutput
