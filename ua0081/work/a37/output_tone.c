#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { sample_rate = 48000, buffer_frames = 480, channels = 2 };

typedef struct {
    unsigned sample;
    _Atomic OSStatus enqueue_error;
} Tone;

static void fill(void *context, AudioQueueRef queue, AudioQueueBufferRef buffer) {
    Tone *tone = context;
    int16_t *pcm = buffer->mAudioData;
    for (unsigned i = 0; i < buffer_frames; ++i) {
        double angle = 2.0 * M_PI * tone->sample / sample_rate;
        pcm[2*i] = (int16_t)(180 * sin(440 * angle));
        pcm[2*i+1] = (int16_t)(180 * sin(660 * angle));
        tone->sample = (tone->sample + 1) % sample_rate;
    }
    buffer->mAudioDataByteSize = buffer_frames * channels * sizeof(*pcm);
    OSStatus status = AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
    if (status) atomic_store(&tone->enqueue_error, status);
}

static CFStringRef device_string(AudioDeviceID device, AudioObjectPropertySelector selector) {
    AudioObjectPropertyAddress address = {selector, kAudioObjectPropertyScopeGlobal,
                                          kAudioObjectPropertyElementMain};
    CFStringRef value = NULL;
    UInt32 size = sizeof(value);
    if (AudioObjectGetPropertyData(device, &address, 0, NULL, &size, &value)) return NULL;
    return value;
}

static CFStringRef circuit_output_uid(void) {
    AudioObjectPropertyAddress devices = {kAudioHardwarePropertyDevices,
        kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
    AudioObjectPropertyAddress streams = {kAudioDevicePropertyStreams,
        kAudioDevicePropertyScopeOutput, kAudioObjectPropertyElementMain};
    UInt32 size = 0;
    if (AudioObjectGetPropertyDataSize(kAudioObjectSystemObject, &devices, 0, NULL, &size)) return NULL;
    AudioDeviceID *ids = malloc(size);
    if (!ids) return NULL;
    CFStringRef uid = NULL;
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &devices, 0, NULL, &size, ids)) {
        free(ids);
        return NULL;
    }
    unsigned matches = 0;
    for (unsigned i = 0; i < size/sizeof(*ids); i++) {
        UInt32 stream_size = 0;
        if (AudioObjectGetPropertyDataSize(ids[i], &streams, 0, NULL, &stream_size)||!stream_size) continue;
        CFStringRef name = device_string(ids[i], kAudioObjectPropertyName);
        if (!name) continue;
        if (CFEqual(name, CFSTR("Circuit Trk"))) {
            if (++matches == 1) uid = device_string(ids[i], kAudioDevicePropertyDeviceUID);
        }
        CFRelease(name);
    }
    free(ids);
    if (matches == 1) return uid;
    if (uid) CFRelease(uid);
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 2 || (strcmp(argv[1], "--check") && strcmp(argv[1], "--play"))) {
        fprintf(stderr,"Usage: %s --check | --play\n", argv[0]);
        return 2;
    }
    CFStringRef uid = circuit_output_uid();
    if (!uid) {
        fputs("Expected one Core Audio output named Circuit Trk.\n", stderr);
        return 1;
    }
    if (!strcmp(argv[1], "--check")) {
        CFRelease(uid);
        puts("Found one Circuit Trk output.");
        return 0;
    }

    const AudioStreamBasicDescription format = {
        .mSampleRate = sample_rate,
        .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked,
        .mBytesPerPacket = channels*sizeof(int16_t),
        .mFramesPerPacket = 1,
        .mBytesPerFrame = channels*sizeof(int16_t),
        .mChannelsPerFrame = channels,
        .mBitsPerChannel = 16,
    };
    Tone tone = {0};
    AudioQueueRef queue = NULL;
    OSStatus status = AudioQueueNewOutput(&format, fill, &tone, NULL, NULL, 0, &queue);
    if (!status) status = AudioQueueSetProperty(queue, kAudioQueueProperty_CurrentDevice, &uid, sizeof(uid));
    CFRelease(uid);
    for (unsigned i = 0; i < 4 && !status; i++) {
        AudioQueueBufferRef buffer = NULL;
        status = AudioQueueAllocateBuffer(queue, buffer_frames*format.mBytesPerFrame, &buffer);
        if (!status) {
            fill(&tone, queue, buffer);
            status = atomic_load(&tone.enqueue_error);
        }
    }
    if (!status) status = AudioQueueStart(queue, NULL);
    if (!status) {
        puts("Playing a quiet stereo test signal to Circuit Trk for 60 seconds.");
        fflush(stdout);
        const struct timespec interval = {.tv_sec=0,.tv_nsec=100000000};
        for (unsigned i=0; i<600 && !status; i++) {
            nanosleep(&interval,NULL);
            status = atomic_load(&tone.enqueue_error);
        }
    }
    if (queue) {
        AudioQueueStop(queue, true);
        AudioQueueDispose(queue, true);
    }
    if (status) fprintf(stderr,"Circuit Trk output failed (Core Audio status %d).\n",(int)status);
    return status ? 1 : 0;
}
