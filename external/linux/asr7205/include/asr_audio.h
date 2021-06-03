/*
 * Copyright (C) 2020 ASR Micro Limited
 * All Rights Reserved.
 */

#ifndef __ASR_AUDIO_H__
#define __ASR_AUDIO_H__

#include <finch/asr_common.h>

__BEGIN_DECLS

enum asrAResult {
	AOK = 0,
	/**
	 * General, non-informative error
	 */
	AERROR = -1,
	ANO_MEM = -2,
	ATIMEOUT = -3,
	AWRONG_DIRECTION = -4,
	ANULL_PTR = -5,
	AINVALID_ARGUMENT = -6,
	AINVALID_DEVICE_STATE = -7,
	ASAMPLE_RATE_NOT_SUPPORTED = -8
};

typedef enum asrAResult AResult;

/**
 * List available devices
 *
 * @param numDev - Pointer to variable to hold number of available devices
 * @return Result of the operation
 */
AResult ASR_ASys_ListDevices(uint32_t *numDev);

/**
 * List number of input and output streams of the specified device
 *
 * @param devId - Device Id, between [0, numDev)
 * @param numInStrms - Pointer to variable to hold number of input streams
 * @param numOutStrms - Pointer to variable to hold number of output streams
 * @return Result of the operation
 */
AResult ASR_ASys_ListStreams(int32_t devId, uint32_t *numInStrms, uint32_t *numOutStrms);

enum {
	AUDIO_DEVICE_NONE = 0x0,
	AUDIO_DEVICE_BIT_IN = 0x80000000,
	AUDIO_DEVICE_OUT_SPEAKER = 0x1,
	AUDIO_DEVICE_OUT_HDMI = 0x2,
	AUDIO_DEVICE_IN_BUILTIN_MIC = (AUDIO_DEVICE_BIT_IN) | 0x1,
};

typedef struct {
	uint32_t attachedDevices;
} ASysStreamProperties;

#define STREAM_DIR_SHIFT 28
#define STREAM_DIR_MASK (1 << STREAM_DIR_SHIFT)

typedef enum asrStreamDir {
	STREAM_DIR_INPUT = 0 << STREAM_DIR_SHIFT,
	STREAM_DIR_OUTPUT = 1 << STREAM_DIR_SHIFT,
} StreamDir;

#define AI_STREAM(i) ((i) | STREAM_DIR_INPUT)
#define AO_STREAM(i) ((i) | STREAM_DIR_OUTPUT)

/**
 * Get hardware-specific static stream properties
 *
 * These properties help you determine which stream is of your interest.
 *
 * @param devId - Device Id, between [0, numDev)
 * @param strmId - Stream id after applying AI_STREAM to input stream id [0, numInStrms)
 *                  or AO_STREAM to output stream id [0, numOutStrms)
 * @param strmProp - Pointer to ASysStreamProperty instance that will be filled inside the function
 * @return Result of the operation
 */
AResult ASR_ASys_GetStreamProperties(int32_t devId, int strmId, ASysStreamProperties *strmProps);

typedef enum asrSampleRate {
	SAMPLE_RATE_8000  = 8000,
	SAMPLE_RATE_11025 = 11025,
	SAMPLE_RATE_12000 = 12000,
	SAMPLE_RATE_16000 = 16000,
	SAMPLE_RATE_22050 = 22050,
	SAMPLE_RATE_24000 = 24000,
	SAMPLE_RATE_32000 = 32000,
	SAMPLE_RATE_44100 = 44100,
	SAMPLE_RATE_48000 = 48000,
	SAMPLE_RATE_64000 = 64000,
	SAMPLE_RATE_96000 = 96000,
} SampleRate;

typedef enum asrSampleBitWidth {
	SAMPLE_BIT_WIDTH_8 = 8,
	SAMPLE_BIT_WIDTH_16 = 16,
	SAMPLE_BIT_WIDTH_24 = 24,
	SAMPLE_BIT_WIDTH_32 = 32,
} SampleBitWidth;

typedef enum asrSampleFormat {
	SAMPLE_FORMAT_MONO = 1,
	SAMPLE_FORMAT_STEREO = 2,
} SampleFormat;

typedef enum asrSampleLayout {
	SAMPLE_LAYOUT_INTERLEAVED = 0,
	SAMPLE_LAYOUT_NON_INTERLEAVED = 1,
} SampleLayout;

typedef struct asrAECAttr {
	uint32_t mode;
	uint32_t tailLength;
} AECAttr;

typedef struct asrAGCAttr {
	uint32_t mode;
} AGCAttr;

typedef struct asrANSAttr {
	uint32_t mode;
} ANSAttr;

typedef struct asrVQEAttr {
	SampleRate sampleRate;
	AECAttr aec;
	ANSAttr ans;
	AGCAttr agc;
} VQEAttr;

enum {
	AIOSTREAM_ATTR_BW_MASK = 0x00000001,
	AIOSTREAM_ATTR_SR_MASK = 0x00000002,
	AIOSTREAM_ATTR_FMT_MASK = 0x00000004,
	AIOSTREAM_ATTR_LYT_MASK = 0x00000008,
	AIOSTREAM_ATTR_PERIOD_FRAMES_MASK = 0x00000010
};

typedef struct asrAIOStreamAttr {
	/**
	 * Indicates which of the following ones are declined
	 */
	uint32_t declined;

	SampleBitWidth bw;
	/**
	 * Desired sample rate
	 * Resampler may be created as needed
	 */
	SampleRate sr;
	SampleFormat fmt;
	SampleLayout lyt;
	/* How many frames in one period */
	uint32_t periodFrames;
} AIOStreamAttr;

typedef struct asrTimeDuration {
	int32_t ms;
} TimeDuration;

typedef void* AIOStreamHandle;
/**
 * Open one directional stream of the specified device
 *
 * @param devId - Device Id, between [0, numDev)
 * @param strmId - Stream id after applying AI_STREAM if input stream is going to be opened,
 *                  or AO_STREAM if output stream to be opened
 * @param handle - Stream handle that has been opened if this call succeeds, NULL if fails
 * @return Result of the operation
 */
AResult ASR_AIO_OpenStream(int32_t devId, uint32_t strmId, AIOStreamHandle* handle);

/**
 * Get stream's current attributes
 *
 * If stream's attributes had not been set before, default ones will be returned
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @param strmAttr - Pointer to StreamAttr whose members will be filled inside the function
 * @return Result of the operation
 */
AResult ASR_AIO_GetStreamAttr(AIOStreamHandle handle, AIOStreamAttr *strmAttr);
/**
 * Set stream's working attributes
 *
 * This setting must be called before ASR_AIO_ReadStream or ASR_AIO_WriteStream.
 *
 * If error occurs, check strmAttr->declined to see which members of strmAttr
 * are invalid.
 *
 * When error occurs, valid members of strmAttr would not be accepted either.
 * Default or previous successfully-set AIOStreamAttr will be used instead.
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @param strmAttr - Pointer to StreamAttr whose members have been set by user
 * @return Result of the operation
 */
AResult ASR_AIO_SetStreamAttr(AIOStreamHandle handle, AIOStreamAttr *strmAttr);

/**
 * Close opened stream
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @return Result of the operation
 */
AResult ASR_AIO_CloseStream(AIOStreamHandle handle);

typedef struct asrAudioBuffer {
	union {
		void *raw;
		int32_t *s32;
		int16_t *s16;
	};
	int32_t frameCount;
	int32_t byteCount;
} AudioBuffer;
/**
 * Read one buffer from input stream
 *
 * @param handle - Input stream handle that is opened by ASR_AIO_OpenStream
 * @param rdBuffer -  Pointer to user-provided AudioBuffer that descripts audio data destination
 * @param waitMs - Duration to wait before reporting failure
 * @return Result of the operation
 */
AResult ASR_AIO_ReadStream(AIOStreamHandle handle, AudioBuffer *rdBuffer, TimeDuration waitMs);
/**
 * Write one buffer to output stream
 *
 * @param handle - Output stream handle that is opened by ASR_AIO_OpenStream
 * @param wrBuffer - Pointer to user-provided AudioBuffer that descripts audio data source
 * @param waitMs - Duration to wait before reporting failure
 * @return Result of the operation
 */
AResult ASR_AIO_WriteStream(AIOStreamHandle handle, AudioBuffer *wrBuffer, TimeDuration waitMs);


typedef enum asrACodecType {
	ACODEC_TYPE_ENCODE = 0x1,
	ACODEC_TYPE_DECODE = 0x2,
} ACodecType;

typedef enum asrACodecFormat {
	ACODEC_G711_A,
	ACODEC_G711_U,
	ACODEC_G726,
	ACODEC_ADPCM,
	ACODEC_ADPCM_DVI4,
	ACODEC_MAX_NUM = 32,
} ACodecFormat;

typedef enum {
	QUERY_STREAM_WRITABLE = 0x1,
	QUERY_STREAM_READABLE = 0x2,
} ACodecStreamQuery;

typedef enum asrACodecStatus {
	STREAM_ACCESS_UNVALIABLE = 0,
	STREAM_WRITABLE = 0x1,
	STREAM_READABLE = 0x2,
	STREAM_EOS     	= 0x4,
} ACodecStreamStatus;

typedef struct asrACodecOps ACodecOps;

typedef struct asrACodecStream {
	ACodecFormat fmt;
	ACodecType type;
	ACodecOps *ops;
	int32_t bitrate;
	int32_t inBytesPerBlock;
	int32_t outBytesPerBlock;
} ACodecStream;

typedef void *ACodecStreamHandle;

typedef struct asrACodecConfig {
	SampleRate sampleRate;
	SampleFormat channel;
	int32_t samplesPerBlock;
	int32_t bitsPerSample;
	SampleLayout sLayout;
} ACodecConfig;

/**
 * Convert basePtr to its enclosing subclass instance pointer
 */
#define ContainerOf(basePtr, SubClassType, member) ({ \
    const typeof(((SubClassType *)0)->member) * const _tmpPtr = (basePtr); \
        _tmpPtr ? (SubClassType *)((char *)_tmpPtr - offsetof(SubClassType, member)) : ((void *)(NULL));  })

struct asrACodecOps {
	int32_t (*open)(ACodecStream *stream);
	int32_t (*decode)(ACodecStream *stream, AudioBuffer *inbuf, AudioBuffer *outbuf);
	int32_t (*encode)(ACodecStream *stream, AudioBuffer *inbuf, AudioBuffer *outbuf);
	int32_t (*close)(ACodecStream *stream);
};

/**
 * Base class for different codec implementations
 */
typedef struct asrACodec {
	ACodecFormat fmt;
	/**
	 * ACODEC_TYPE_ENCODE or
	 * ACODEC_TYPE_DECODE or
	 * ACODEC_TYPE_ENCODE | ACODEC_TYPE_DECODE
	 */
	uint32_t capabilities;
	int32_t (*getMaxNumStreams)(ACodecFormat fmt, ACodecType type);
	ACodecStream* (*createStream)(ACodecFormat fmt, ACodecType type, ACodecConfig *config);
} ACodec;

/**
 * Register user-defined codec and replace existing default one
 *
 * @param codec - Pointer to user-implemented ACodec
 *                which provides codec's capabilities and creation of its stream instance
 * @return Result of the operation
 */
AResult ASR_ACodec_Register(ACodec *codec);
/**
 * Unregister user-implemented codec and fallback to the default one
 *
 * @param codec - Pointer to user-implemented ACodec
 * @return Result of the operation
 */
AResult ASR_ACodec_Unregister(ACodec *codec);
/**
 * Get maximum number of streams supported as per codec format and codec type
 *
 * @param fmt - ACodcFormat variable
 * @param type - ACODEC_TYPE_ENCODE or ACODEC_TYPE_DECODE
 * @param maxNum - Variable pointer to hold the number
 * @return Result of the operation
 */
AResult ASR_ACodec_GetMaxNumStreams(ACodecFormat fmt, ACodecType type, int32_t *maxNum);
/**
 * Create one stream for decode or encode purpose
 *
 * @param fmt - ACodcFormat variable
 * @param type - ACODEC_TYPE_ENCODE or ACODEC_TYPE_DECODE
 * @param config - Config for the codec stream (samplerate, channel, bitrate)
 * @param async - Indicates stream working in async mode
 * @return ACodecStreamHandle if succeeded, NULL if failed
 */
ACodecStreamHandle ASR_ACodec_CreateStream(ACodecFormat fmt, ACodecType type, ACodecConfig *config, int async);
/**
 * Destroy the stream
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 * @return Result of the operation
 */
AResult ASR_ACodec_DestroyStream(ACodecStreamHandle handle);
/**
 * Poll the status of stream before user writes or reads
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 * @param queryFlags - Flags that indicate what user wants to query about stream
 *                     QUERY_STREAM_WRITE_AVAILABLE or
 *                     QUERY_STREAM_READ_AVAILABLE or
 *                     QUERY_STREAM_WRITE_AVAILABLE | QUERY_STREAM_READ_AVAILABLE
 * @param streamStatus - Variable pointer to hold the returned stream status
 * @param waitMs - Maximum ms to wait before reporting failure.
 *                 When waitMs equals 0, the function returns the stream status immediately
 *                 When waitMS equals -1, the function waits and sleeps forever
 * @return Result of the operation
 */
AResult ASR_ACodec_PollStream(ACodecStreamHandle handle, ACodecStreamQuery queryFlags, ACodecStreamStatus *streamStatus, int waitMs);
/**
 * Feed one buffer to the decode/encode stream
 *
 * This function is only applicable for stream that works in async mode
 * and should be called after ASR_ACodec_PollStream returns STREAM_WRITABLE.
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 * @param buf - Buffer that contains pcm data that is about to be encoded, or compressed
 *              data to be decoded.
 * @return Result of the operation
 */
AResult ASR_ACodec_FeedStream(ACodecStreamHandle handle, AudioBuffer *buf);
/**
 * Ask the result of the decode or encode stream
 *
 * This function is only applicable for stream that works in async mode
 * and should be called after ASR_ACodec_PollStream returns STREAM_READABLE.
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 * @param buf - Buffer that would contain the data that has been encoded or decoded
 * @return Result of the operation
 */
AResult ASR_ACodec_AskStream(ACodecStreamHandle handle, AudioBuffer *buf);
/**
 * Cancel the encode/decode stream
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 *
 * @return void
 */
void ASR_ACodec_CancelStream(ACodecStreamHandle handle);

/**
 * Submit one buffer to the decode/encode stream and get the result at the same time
 *
 * The function is only applicable for stream that works in sync mode.
 *
 * @param handle - ACodecStreamHandle that is returned from ASR_ACodec_CreateStream
 * @param inBuf - Buffer that would contain the input data
 * @param outBuf - Buffer that would contain the output data
 * @return Result of the operation
 */
AResult ASR_ACodec_DirectExecStream(ACodecStreamHandle handle, AudioBuffer *inBuf, AudioBuffer *outBuf);

/**
 * Set VQE(voice quality enhancement) attribute of a stream
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @param attr - Pointer to VQE attributes
 * @return Result of the operation
 */
AResult ASR_AVqe_SetAttr(AIOStreamHandle strmHandle, VQEAttr *attr);

/**
 * Get VQE(voice quality enhancement) attribute of a stream
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @param attr - Pointer to VQE attributes
 * @return Result of the operation
 */
AResult ASR_AVqe_GetAttr(AIOStreamHandle strmHandle, VQEAttr *attr);

/**
 * Enable one stream's VQE(voice quality enhancement)
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @return Result of the operation
 */
AResult ASR_AVqe_Enable(AIOStreamHandle strmHandle);

/**
 * Disable one stream's VQE(voice quality enhancement)
 *
 * @param handle - Stream handle that is opened by ASR_AIO_OpenStream
 * @return Result of the operation
 */
AResult ASR_AVqe_Disable(AIOStreamHandle strmHandle);

typedef struct asrAResamplerConfig {
	SampleRate inSampleRate;
	SampleRate outSampleRate;
	int32_t samplesPerFrame;
	SampleFormat channel;
	SampleLayout sLayout;
} AResamplerConfig;

typedef void* AResamplerHandle;

/**
 * Create a resampler instance
 *
 * @param resamplerHandle - AResamplerHandle that has been created if this call succeeds, NULL if fails
 * @param config - Resampler configuration
 * @return Result of the operation
 */
AResult ASR_AResampler_Create(AResamplerHandle *resamplerHandle, AResamplerConfig *config);

/**
 * Process audio data by resampler
 *
 * @param resamplerHandle - Resampler handle
 * @param inBuf - Audio data and count which will be processed
 * @param outBuf - Out data and count after processing
 * @return Result of the operation
 */
AResult ASR_AResampler_Process(AResamplerHandle resamplerHandle, AudioBuffer *inBuf, AudioBuffer *outBuf);

/**
 * Destroy a resampler instance
 *
 * @param resamplerHandle - Resampler handle
 * @return Result of the operation
 */
AResult ASR_AResampler_Destroy(AResamplerHandle resamplerHandle);

enum {
	DFECODEC_SOFT_RESET_CTRL = 0x0,//must set 0 for table init
	DFECODEC_SET_DACL_VOL,
	DFECODEC_SET_DACR_VOL,
	DFECODEC_SET_ADCL_VOL,
	DFECODEC_SET_ADCR_VOL,
	DFECODEC_SET_ADCL_IN,
	DFECODEC_SET_ADCR_IN,
	DFECODEC_SET_EXT_PA,

	DFECODEC_GET_DACL_VOL,
	DFECODEC_GET_DACR_VOL,
	DFECODEC_GET_ADCL_VOL,
	DFECODEC_GET_ADCR_VOL,
	DFECODEC_GET_ADCL_IN,
	DFECODEC_GET_ADCR_IN,
	DFECODEC_GET_EXT_PA,

	DFECODEC_SET_DACL_MUTE,
	DFECODEC_SET_DACR_MUTE,
	DFECODEC_GET_DACL_MUTE,
	DFECODEC_GET_DACR_MUTE,

	DFECODEC_SET_ADCL_PGA_GAIN,
	DFECODEC_SET_ADCR_PGA_GAIN,
	DFECODEC_GET_ADCL_PGA_GAIN,
	DFECODEC_GET_ADCR_PGA_GAIN,

	DFECODEC_CMD_MAX,
};

#define CODEC_BYPASS   0
#define CODEC_MIC   1
#define CODEC_LINEIN  2
#define CODEC_LINEIN_MIX  3

/*
ADC PGA ANA GAIN
*/
#define PGA_GAIN_N6DB    0X0B// -6DB
#define PGA_GAIN_N3DB    0X0A // -3DB
#define PGA_GAIN_0DB     0X0F // 0DB
#define PGA_GAIN_3DB     0X0E
#define PGA_GAIN_6DB     0X13
#define PGA_GAIN_9DB     0X12
#define PGA_GAIN_12DB    0X17
#define PGA_GAIN_15DB    0X16
#define PGA_GAIN_18DB    0X1B
#define PGA_GAIN_21DB    0X1A
#define PGA_GAIN_24DB    0X1F
#define PGA_GAIN_27DB    0X1E
#define PGA_GAIN_30DB    0X1D

#define DAC_MUTE 1
#define DAC_UNMUTE 0

AResult ASR_DfeCodec_Ctrl(uint32_t cmd, int *arg);

__END_DECLS

#endif

