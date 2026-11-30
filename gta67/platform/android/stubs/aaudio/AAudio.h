// Stub AAudio — SOLO para chequeo de sintaxis en host (GTA67_HOST_AAUDIO_CHECK).
// En dispositivo se usa <aaudio/AAudio.h> real del NDK (API 26+).
// Firmas y valores copiados del API estable; cubre únicamente lo que usa
// aaudio_device.cpp. Verificar contra el NDK al compilar el APK.
#pragma once

#include <stdint.h>

typedef int32_t aaudio_result_t;
typedef int32_t aaudio_data_callback_result_t;
typedef int32_t aaudio_sharing_mode_t;
typedef int32_t aaudio_format_t;
typedef int32_t aaudio_direction_t;
typedef int32_t aaudio_performance_mode_t;

typedef struct AAudioStreamStruct AAudioStream;
typedef struct AAudioStreamBuilderStruct AAudioStreamBuilder;

typedef aaudio_data_callback_result_t (*AAudioStream_dataCallback)(
    AAudioStream* stream, void* userData, void* audioData, int32_t numFrames);
typedef void (*AAudioStream_errorCallback)(AAudioStream* stream, void* userData,
                                           aaudio_result_t error);

enum {
  AAUDIO_OK = 0,
  AAUDIO_CALLBACK_RESULT_CONTINUE = 0,
  AAUDIO_CALLBACK_RESULT_STOP = 1,
  AAUDIO_DIRECTION_OUTPUT = 1,
  AAUDIO_FORMAT_PCM_I16 = 1,
  AAUDIO_SHARING_MODE_SHARED = 0,
  AAUDIO_PERFORMANCE_MODE_LOW_LATENCY = 12,
};

#ifdef __cplusplus
extern "C" {
#endif

aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder** builder);
void AAudioStreamBuilder_setDirection(AAudioStreamBuilder* builder,
                                     aaudio_direction_t direction);
void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder* builder, int32_t sampleRate);
void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder* builder, int32_t channelCount);
void AAudioStreamBuilder_setFormat(AAudioStreamBuilder* builder, aaudio_format_t format);
void AAudioStreamBuilder_setSharingMode(AAudioStreamBuilder* builder,
                                        aaudio_sharing_mode_t sharingMode);
void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder* builder,
                                            aaudio_performance_mode_t performanceMode);
void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder* builder,
                                         AAudioStream_dataCallback callback, void* userData);
void AAudioStreamBuilder_setErrorCallback(AAudioStreamBuilder* builder,
                                          AAudioStream_errorCallback callback, void* userData);
aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder* builder,
                                               AAudioStream** stream);
aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder* builder);
aaudio_result_t AAudioStream_requestStart(AAudioStream* stream);
aaudio_result_t AAudioStream_requestStop(AAudioStream* stream);
aaudio_result_t AAudioStream_close(AAudioStream* stream);
int32_t AAudioStream_getSampleRate(AAudioStream* stream);
int32_t AAudioStream_getChannelCount(AAudioStream* stream);

#ifdef __cplusplus
}
#endif
