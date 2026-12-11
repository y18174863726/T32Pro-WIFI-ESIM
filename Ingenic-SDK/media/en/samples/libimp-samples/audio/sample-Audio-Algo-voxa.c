/*
 * Voxa customer sample.
 *
 * It demonstrates Duplex, Record and Playback, basic parameter setup,
 * fixed-duration and aging runs, and optional VAD/VI/Metrics.
 */

#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <imp/imp_dmic.h>
#include <imp/imp_voxa.h>

#include "sample-common.h"

#define TAG "sample-Audio-Algo-voxa"
#define SAMPLE_DEFAULT_RATE 16000
#define SAMPLE_FRAME_MS 40
#define SAMPLE_MAX_FRAME_SAMPLES 640
#define SAMPLE_MAX_FRAME_BYTES (SAMPLE_MAX_FRAME_SAMPLES * sizeof(int16_t))
#define SAMPLE_RUN_DURATION_MS 20000
#define SAMPLE_RUN_FRAMES (SAMPLE_RUN_DURATION_MS / SAMPLE_FRAME_MS)
#define SAMPLE_DEFAULT_PLAY_FILE "./voxa_play.pcm"
#define SAMPLE_DEFAULT_OUTPUT_FILE "./voxa_output.pcm"
#define SAMPLE_DEFAULT_VI_FILE "./voxa_vi.pcm"
#define SAMPLE_DEFAULT_AI_GAIN 18
#define SAMPLE_DEFAULT_AO_GAIN 18
#define SAMPLE_DEFAULT_AI_VOL 60
#define SAMPLE_DEFAULT_AO_VOL 60
#define SAMPLE_METRICS_INTERVAL 100

typedef enum {
	SAMPLE_MODE_DUPLEX = 0,
	SAMPLE_MODE_RECORD,
	SAMPLE_MODE_PLAYBACK,
} SampleMode;

typedef enum {
	SAMPLE_INPUT_AMIC = 0,
	SAMPLE_INPUT_DMIC,
} SampleInput;

typedef struct {
	SampleInput input;
	int input_dev;
	int input_chn;
	int ao_dev;
	int ao_chn;
	int aging;
	int save_output;
	SampleMode mode;
	int result;
} CaptureArgs;

typedef struct {
	int ao_dev;
	int ao_chn;
	const char *play_path;
	int continuous;
	SampleMode mode;
	int result;
} PlaybackArgs;

static int g_rate = SAMPLE_DEFAULT_RATE;
static int g_frame_samples = SAMPLE_DEFAULT_RATE * SAMPLE_FRAME_MS / 1000;
static int g_aging;
static int g_save_output;
static int g_ai_gain = SAMPLE_DEFAULT_AI_GAIN;
static int g_ao_gain = SAMPLE_DEFAULT_AO_GAIN;
static int g_ai_vol = SAMPLE_DEFAULT_AI_VOL;
static int g_ao_vol = SAMPLE_DEFAULT_AO_VOL;
static int g_hdr;
static int g_vad;
static int g_vad_set;
static int g_vi;
static int g_metrics;
static SampleInput g_input = SAMPLE_INPUT_AMIC;
static const char *g_play_path = SAMPLE_DEFAULT_PLAY_FILE;
static const char *g_output_path = SAMPLE_DEFAULT_OUTPUT_FILE;
static const char *g_vi_path = SAMPLE_DEFAULT_VI_FILE;
static SampleMode g_mode = SAMPLE_MODE_DUPLEX;
static volatile sig_atomic_t g_stop;

static void stop_handler(int signo)
{
	(void)signo;
	g_stop = 1;
}

static int parse_rate(const char *text)
{
	char *end = NULL;
	long value;

	if (!text)
		return -1;
	value = strtol(text, &end, 10);
	if (*text == '\0' || !end || *end != '\0' ||
	    (value != 8000 && value != 16000))
		return -1;
	g_rate = (int)value;
	g_frame_samples = g_rate * SAMPLE_FRAME_MS / 1000;
	return 0;
}

static int parse_nonnegative(const char *text, int *value)
{
	char *end = NULL;
	long parsed;

	if (!text || !value)
		return -1;
	parsed = strtol(text, &end, 10);
	if (*text == '\0' || !end || *end != '\0' || parsed < 0 ||
	    parsed > 100000000)
		return -1;
	*value = (int)parsed;
	return 0;
}

static const char *mode_name(SampleMode mode)
{
	if (mode == SAMPLE_MODE_RECORD)
		return "record";
	if (mode == SAMPLE_MODE_PLAYBACK)
		return "playback";
	return "duplex";
}

static const char *input_name(SampleInput input)
{
	return input == SAMPLE_INPUT_DMIC ? "dmic" : "amic";
}

static IMPVoxaInputType voxa_input_type(SampleInput input)
{
	return input == SAMPLE_INPUT_DMIC ?
		IMP_VOXA_INPUT_DMIC : IMP_VOXA_INPUT_AMIC;
}

static int parse_mode(const char *text, SampleMode *mode)
{
	if (!text || !mode)
		return -1;
	if (strcmp(text, "duplex") == 0 || strcmp(text, "aec") == 0)
		*mode = SAMPLE_MODE_DUPLEX;
	else if (strcmp(text, "record") == 0)
		*mode = SAMPLE_MODE_RECORD;
	else if (strcmp(text, "playback") == 0)
		*mode = SAMPLE_MODE_PLAYBACK;
	else
		return -1;
	return 0;
}

static int parse_input(const char *text, SampleInput *input)
{
	if (!text || !input)
		return -1;
	if (strcmp(text, "amic") == 0)
		*input = SAMPLE_INPUT_AMIC;
	else if (strcmp(text, "dmic") == 0)
		*input = SAMPLE_INPUT_DMIC;
	else
		return -1;
	return 0;
}

static void install_signal_handlers(void)
{
	signal(SIGINT, stop_handler);
	signal(SIGTERM, stop_handler);
}

static int configure_ai(int dev_id, int chn_id);
static void teardown_ai(int dev_id, int chn_id);

static int configure_dmic(int dev_id, int chn_id, SampleMode mode)
{
	IMPDmicAttr attr;
	IMPDmicChnParam chn_param;
	int ret;

	memset(&attr, 0, sizeof(attr));
	attr.samplerate = (IMPDmicSampleRate)g_rate;
	attr.bitwidth = DMIC_BIT_WIDTH_16;
	attr.soundmode = DMIC_SOUND_MODE_MONO;
	attr.frmNum = 40;
	attr.numPerFrm = g_frame_samples;
	attr.chnCnt = 1;
	ret = IMP_DMIC_SetUserInfo(dev_id, 0,
			mode == SAMPLE_MODE_DUPLEX ? 1 : 0);
	if (ret != 0)
		return ret;
	ret = IMP_DMIC_SetPubAttr(dev_id, &attr);
	if (ret != 0)
		return ret;
	ret = IMP_DMIC_Enable(dev_id);
	if (ret != 0)
		return ret;

	memset(&chn_param, 0, sizeof(chn_param));
	chn_param.usrFrmDepth = 40;
	ret = IMP_DMIC_SetChnParam(dev_id, chn_id, &chn_param);
	if (ret != 0)
		goto fail_dev;
	ret = IMP_DMIC_EnableChn(dev_id, chn_id);
	if (ret != 0)
		goto fail_dev;
	ret = IMP_DMIC_SetVol(dev_id, chn_id, g_ai_vol);
	if (ret != 0)
		goto fail_chn;
	ret = IMP_DMIC_SetGain(dev_id, chn_id, g_ai_gain);
	if (ret != 0)
		goto fail_chn;
	return 0;

fail_chn:
	IMP_DMIC_DisableChn(dev_id, chn_id);
fail_dev:
	IMP_DMIC_Disable(dev_id);
	return ret;
}

static void teardown_dmic(int dev_id, int chn_id)
{
	IMP_DMIC_DisableChn(dev_id, chn_id);
	IMP_DMIC_Disable(dev_id);
}

static int configure_input(const CaptureArgs *args)
{
	if (args->input == SAMPLE_INPUT_DMIC)
		return configure_dmic(args->input_dev, args->input_chn, args->mode);
	return configure_ai(args->input_dev, args->input_chn);
}

static void teardown_input(const CaptureArgs *args)
{
	if (args->input == SAMPLE_INPUT_DMIC)
		teardown_dmic(args->input_dev, args->input_chn);
	else
		teardown_ai(args->input_dev, args->input_chn);
}

static int configure_ai(int dev_id, int chn_id)
{
	IMPAudioIOAttr attr;
	IMPAudioIChnParam chn_param;
	int ret;

	memset(&attr, 0, sizeof(attr));
	attr.samplerate = (IMPAudioSampleRate)g_rate;
	attr.bitwidth = AUDIO_BIT_WIDTH_16;
	attr.soundmode = AUDIO_SOUND_MODE_MONO;
	attr.frmNum = 40;
	attr.numPerFrm = g_frame_samples;
	attr.chnCnt = 1;
	ret = IMP_AI_SetPubAttr(dev_id, &attr);
	if (ret != 0)
		return ret;
	ret = IMP_AI_Enable(dev_id);
	if (ret != 0)
		return ret;

	memset(&chn_param, 0, sizeof(chn_param));
	chn_param.usrFrmDepth = 40;
	chn_param.aecChn = AUDIO_AEC_CHANNEL_FIRST_LEFT;
	ret = IMP_AI_SetChnParam(dev_id, chn_id, &chn_param);
	if (ret != 0)
		goto fail_dev;
	ret = IMP_AI_EnableChn(dev_id, chn_id);
	if (ret != 0)
		goto fail_dev;
	ret = IMP_AI_SetVol(dev_id, chn_id, g_ai_vol);
	if (ret != 0)
		goto fail_chn;
	ret = IMP_AI_SetGain(dev_id, chn_id, g_ai_gain);
	if (ret != 0)
		goto fail_chn;
	return 0;

fail_chn:
	IMP_AI_DisableChn(dev_id, chn_id);
fail_dev:
	IMP_AI_Disable(dev_id);
	return ret;
}

static void teardown_ai(int dev_id, int chn_id)
{
	IMP_AI_DisableChn(dev_id, chn_id);
	IMP_AI_Disable(dev_id);
}

static int configure_ao(int dev_id, int chn_id)
{
	IMPAudioIOAttr attr;
	int ret;

	memset(&attr, 0, sizeof(attr));
	attr.samplerate = (IMPAudioSampleRate)g_rate;
	attr.bitwidth = AUDIO_BIT_WIDTH_16;
	attr.soundmode = AUDIO_SOUND_MODE_MONO;
	attr.frmNum = 20;
	attr.numPerFrm = g_frame_samples;
	attr.chnCnt = 1;
	ret = IMP_AO_SetPubAttr(dev_id, &attr);
	if (ret != 0)
		return ret;
	ret = IMP_AO_Enable(dev_id);
	if (ret != 0)
		return ret;
	ret = IMP_AO_EnableChn(dev_id, chn_id);
	if (ret != 0) {
		IMP_AO_Disable(dev_id);
		return ret;
	}
	ret = IMP_AO_SetVol(dev_id, chn_id, g_ao_vol);
	if (ret != 0)
		goto fail;
	ret = IMP_AO_SetGain(dev_id, chn_id, g_ao_gain);
	if (ret != 0)
		goto fail;
	return 0;

fail:
	IMP_AO_DisableChn(dev_id, chn_id);
	IMP_AO_Disable(dev_id);
	return ret;
}

static void teardown_ao(int dev_id, int chn_id)
{
	IMP_AO_DisableChn(dev_id, chn_id);
	IMP_AO_Disable(dev_id);
}

static int configure_pipeline(SampleMode mode, int dev_id, int chn_id)
{
	IMPVoxaPipelineAttr pipeline;
	int ret;

	memset(&pipeline, 0, sizeof(pipeline));
	if (mode == SAMPLE_MODE_DUPLEX)
		ret = IMP_AI_VOXA_GetDuplexPipeline(voxa_input_type(g_input),
							dev_id, chn_id, &pipeline);
	else if (mode == SAMPLE_MODE_RECORD)
		ret = IMP_AI_VOXA_GetRecordPipeline(voxa_input_type(g_input),
							dev_id, chn_id, &pipeline);
	else
		ret = IMP_AO_VOXA_GetPlaybackPipeline(dev_id, chn_id, &pipeline);
	if (ret != 0)
		return ret;
	if (g_vad_set && mode != SAMPLE_MODE_PLAYBACK)
		pipeline.with_vad = g_vad;
	if (mode == SAMPLE_MODE_PLAYBACK)
		pipeline.with_vad = 0;

	if (mode == SAMPLE_MODE_DUPLEX)
		return IMP_AI_VOXA_SetDuplexPipeline(voxa_input_type(g_input),
							dev_id, chn_id, &pipeline);
	if (mode == SAMPLE_MODE_RECORD)
		return IMP_AI_VOXA_SetRecordPipeline(voxa_input_type(g_input),
							dev_id, chn_id, &pipeline);
	return IMP_AO_VOXA_SetPlaybackPipeline(dev_id, chn_id, &pipeline);
}

static int configure_hdr(SampleMode mode, int dev_id, int chn_id)
{
	int ret;

	if (!g_hdr)
		return 0;
	if (g_hdr && mode == SAMPLE_MODE_PLAYBACK) {
		IMP_LOG_ERR(TAG, "HDR requires duplex or record mode\n");
		return -1;
	}
	if (g_hdr) {
		if (g_ai_gain < 0 || g_ai_gain > 31) {
			IMP_LOG_ERR(TAG, "HDR ai-gain must be in range 0..31\n");
			return -1;
		}
		if (mode == SAMPLE_MODE_DUPLEX) {
			IMPVoxaDuplexModuleAttr attr;
			memset(&attr, 0, sizeof(attr));
			attr.size = sizeof(attr);
			attr.type = IMP_VOXA_MODULE_HDR;
			ret = IMP_AI_VOXA_GetDuplexModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
			if (ret != 0)
				return ret;
			attr.value.hdr.enable = 1;
			attr.value.hdr.min_level = 0;
			attr.value.hdr.max_level = 31;
			attr.value.hdr.start_level = g_ai_gain;
			ret = IMP_AI_VOXA_SetDuplexModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
		} else {
			IMPVoxaRecordModuleAttr attr;
			memset(&attr, 0, sizeof(attr));
			attr.size = sizeof(attr);
			attr.type = IMP_VOXA_MODULE_HDR;
			ret = IMP_AI_VOXA_GetRecordModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
			if (ret != 0)
				return ret;
			attr.value.hdr.enable = 1;
			attr.value.hdr.min_level = 0;
			attr.value.hdr.max_level = 31;
			attr.value.hdr.start_level = g_ai_gain;
			ret = IMP_AI_VOXA_SetRecordModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
		}
		if (ret != 0)
			return ret;
	}
	return 0;
}

static int configure_vad(SampleMode mode, int dev_id, int chn_id)
{
	int ret;

	if (!g_vad || mode == SAMPLE_MODE_PLAYBACK)
		return 0;
	if (mode == SAMPLE_MODE_DUPLEX) {
		IMPVoxaDuplexModuleAttr attr;
		memset(&attr, 0, sizeof(attr));
		attr.size = sizeof(attr);
		attr.type = IMP_VOXA_MODULE_VAD;
		ret = IMP_AI_VOXA_GetDuplexModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
		if (ret != 0)
			return ret;
		attr.value.vad.enable = 1;
		return IMP_AI_VOXA_SetDuplexModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
	}
	{
		IMPVoxaRecordModuleAttr attr;
		memset(&attr, 0, sizeof(attr));
		attr.size = sizeof(attr);
		attr.type = IMP_VOXA_MODULE_VAD;
		ret = IMP_AI_VOXA_GetRecordModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
		if (ret != 0)
			return ret;
		attr.value.vad.enable = 1;
		return IMP_AI_VOXA_SetRecordModuleAttr(voxa_input_type(g_input),
							dev_id, chn_id, &attr);
	}
}

static int send_play_frame(int dev_id, int chn_id, const int16_t *samples)
{
	IMPAudioFrame frame;

	memset(&frame, 0, sizeof(frame));
	frame.bitwidth = AUDIO_BIT_WIDTH_16;
	frame.soundmode = AUDIO_SOUND_MODE_MONO;
	frame.virAddr = (uint32_t *)samples;
	frame.len = g_frame_samples * (int)sizeof(int16_t);
	return IMP_AO_SendFrame(dev_id, chn_id, &frame, BLOCK);
}

static void print_metrics(int dev_id, int chn_id, SampleMode mode, int frame);

static int playback_loop(const PlaybackArgs *args)
{
	int16_t buffer[SAMPLE_MAX_FRAME_SAMPLES];
	FILE *file;
	int played_any = 0;
	int frame_index = 0;
	int ret = 0;

	file = fopen(args->play_path, "rb");
	if (!file) {
		IMP_LOG_ERR(TAG, "open playback file %s failed: %s\n",
				args->play_path, strerror(errno));
		return -1;
	}
	{
		while (!g_stop) {
		size_t want = (size_t)g_frame_samples * sizeof(int16_t);
		size_t got = fread(buffer, 1, want, file);
		if (got == 0) {
			if (ferror(file)) {
				ret = -1;
				break;
			}
			if (!played_any) {
				IMP_LOG_ERR(TAG, "playback file %s is empty\n",
					args->play_path);
				ret = -1;
				break;
			}
			if (!args->continuous)
				break;
			if (fseek(file, 0, SEEK_SET) != 0) {
				ret = -1;
				break;
			}
			continue;
		}
		if (got < want)
			memset((char *)buffer + got, 0, want - got);
		if (send_play_frame(args->ao_dev, args->ao_chn, buffer) != 0) {
			ret = -1;
			break;
		}
		played_any = 1;
		frame_index++;
		if (args->mode == SAMPLE_MODE_PLAYBACK)
			print_metrics(args->ao_dev, args->ao_chn,
					SAMPLE_MODE_PLAYBACK, frame_index);
		}
	}
	fclose(file);
	return ret;
}

static void print_metrics(int dev_id, int chn_id, SampleMode mode, int frame)
{
	IMPVoxaMetrics metrics;
	int ret;

	if (!g_metrics || (frame % SAMPLE_METRICS_INTERVAL) != 0)
		return;
	memset(&metrics, 0, sizeof(metrics));
	if (mode == SAMPLE_MODE_PLAYBACK)
		ret = IMP_AO_VOXA_GetPlaybackMetrics(dev_id, chn_id, &metrics);
	else if (mode == SAMPLE_MODE_RECORD)
		ret = IMP_AI_VOXA_GetRecordMetrics(voxa_input_type(g_input),
							dev_id, chn_id, &metrics);
	else
		ret = IMP_AI_VOXA_GetDuplexMetrics(voxa_input_type(g_input),
							dev_id, chn_id, &metrics);
	if (ret != 0) {
		IMP_LOG_WARN(TAG, "Metrics get failed mode=%s ret=%d\n",
				mode_name(mode), ret);
		return;
	}
	IMP_LOG_INFO(TAG,
			"Metrics mode=%s frame_count=%u input=%.2f dBFS output=%.2f dBFS "
			"input_clip=%d output_clip=%d agc_valid=%d agc=%.2f dB\n",
			mode_name(mode), metrics.frame_count, metrics.input_level_dbfs,
			metrics.output_level_dbfs, metrics.input_clipped,
			metrics.output_clipped, metrics.agc_gain_valid, metrics.agc_gain_db);
	if (mode == SAMPLE_MODE_DUPLEX)
		IMP_LOG_INFO(TAG, "Metrics AEC valid=%d erl=%.2f dB erle=%.2f dB "
				"delay=%d ms stable=%d\n", metrics.valid, metrics.erl_db,
				metrics.erle_db, metrics.delay_ms, metrics.delay_stable);
}

static void check_vad(int dev_id, int chn_id, SampleMode mode, int *last_speech)
{
	IMPVoxaVadResult result;
	int ret;
	int speech;

	if (!g_vad || !last_speech)
		return;
	memset(&result, 0, sizeof(result));
	if (mode == SAMPLE_MODE_RECORD)
		ret = IMP_AI_VOXA_GetRecordVADResult(voxa_input_type(g_input),
							dev_id, chn_id, &result);
	else
		ret = IMP_AI_VOXA_GetDuplexVADResult(voxa_input_type(g_input),
							dev_id, chn_id, &result);
	if (ret != 0) {
		if (*last_speech != -2)
			IMP_LOG_WARN(TAG, "VAD Get failed ret=%d; check with_vad and VAD enable\n", ret);
		*last_speech = -2;
		return;
	}
	if (!result.valid)
		return;
	speech = result.probability >= 0.5f;
	if (speech != *last_speech)
		IMP_LOG_INFO(TAG, "VAD speech=%d probability=%.3f\n",
				speech, result.probability);
	*last_speech = speech;
}

static int get_vi_frame(SampleInput input, int dev_id, int chn_id, FILE *file)
{
	int16_t buffer[SAMPLE_MAX_FRAME_SAMPLES];
	IMPVoxaViFrame frame;
	int ret;

	memset(&frame, 0, sizeof(frame));
	frame.size = sizeof(frame);
	frame.data = buffer;
	frame.capacity_bytes = sizeof(buffer);
	ret = IMP_AI_VOXA_GetDuplexVIFrame(voxa_input_type(input),
						dev_id, chn_id, &frame);
	if (ret != 0)
		return ret;
	if (file && fwrite(frame.data, 1, frame.data_bytes, file) != frame.data_bytes)
		return -1;
	return 0;
}

static int process_input_frames(const CaptureArgs *args, FILE *output, FILE *vi_file)
{
	int last_speech = -1;
	int frame_index;

	for (frame_index = 0;
	     (args->aging || frame_index < SAMPLE_RUN_FRAMES) && !g_stop;
	     frame_index++) {
		IMPAudioFrame ai_frame;
		IMPDmicChnFrame dmic_frame;
		IMPAudioFrame *frame = NULL;
		IMPDmicFrame *dmic_output = NULL;
		int ret;

		memset(&ai_frame, 0, sizeof(ai_frame));
		memset(&dmic_frame, 0, sizeof(dmic_frame));
		if (args->input == SAMPLE_INPUT_DMIC) {
			ret = IMP_DMIC_PollingFrame(args->input_dev, args->input_chn, 1000);
			if (ret != 0)
				continue;
			ret = IMP_DMIC_GetFrame(args->input_dev, args->input_chn,
					&dmic_frame, BLOCK);
			if (ret != 0)
				return ret;
			if (args->mode == SAMPLE_MODE_DUPLEX)
				dmic_output = &dmic_frame.aecFrame;
			else
				dmic_output = &dmic_frame.rawFrame;
			if (!dmic_output->virAddr || dmic_output->len <= 0) {
				ret = -1;
				goto release_dmic_frame;
			}
		} else {
			ret = IMP_AI_PollingFrame(args->input_dev, args->input_chn, 1000);
			if (ret != 0)
				continue;
			ret = IMP_AI_GetFrame(args->input_dev, args->input_chn,
					&ai_frame, BLOCK);
			if (ret != 0)
				return ret;
			frame = &ai_frame;
		}
		if (args->input == SAMPLE_INPUT_DMIC) {
			if (output && fwrite(dmic_output->virAddr, 1, dmic_output->len,
					output) != (size_t)dmic_output->len)
				ret = -1;
		} else if (output && fwrite(frame->virAddr, 1, frame->len, output) !=
				(size_t)frame->len)
			ret = -1;
		if (ret == 0 && g_vi && args->mode == SAMPLE_MODE_DUPLEX)
			ret = get_vi_frame(args->input, args->input_dev,
					args->input_chn, vi_file);
		check_vad(args->input_dev, args->input_chn, args->mode, &last_speech);
		print_metrics(args->input_dev, args->input_chn, args->mode,
				frame_index + 1);
		if (args->input == SAMPLE_INPUT_DMIC) {
			if (IMP_DMIC_ReleaseFrame(args->input_dev, args->input_chn,
					&dmic_frame) != 0)
				ret = -1;
		} else if (IMP_AI_ReleaseFrame(args->input_dev, args->input_chn,
				&ai_frame) != 0)
			ret = -1;
		if (ret != 0)
			return ret;
		continue;

release_dmic_frame:
		IMP_DMIC_ReleaseFrame(args->input_dev, args->input_chn, &dmic_frame);
		return ret;
	}
	return 0;
}

static void *capture_thread(void *arg)
{
	CaptureArgs *args = (CaptureArgs *)arg;
	FILE *output = NULL;
	FILE *vi_file = NULL;
	int input_enabled = 0;
	int pipeline_enabled = 0;
	int ret = 0;

	args->result = 0;

	if (args->save_output) {
		output = fopen(g_output_path, "wb");
		if (!output) {
			IMP_LOG_ERR(TAG, "open output file %s failed: %s\n",
					g_output_path, strerror(errno));
			args->result = -1;
			g_stop = 1;
			return NULL;
		}
	}
	if (g_vi) {
		vi_file = fopen(g_vi_path, "wb");
		if (!vi_file) {
			IMP_LOG_ERR(TAG, "open VI file %s failed: %s\n",
					g_vi_path, strerror(errno));
			if (output)
				fclose(output);
			args->result = -1;
			g_stop = 1;
			return NULL;
		}
	}
	ret = configure_input(args);
	if (ret != 0)
		goto out;
	input_enabled = 1;
	ret = configure_pipeline(args->mode, args->input_dev, args->input_chn);
	if (ret != 0)
		goto out_input;
	ret = configure_hdr(args->mode, args->input_dev, args->input_chn);
	if (ret != 0)
		goto out_input;
	ret = configure_vad(args->mode, args->input_dev, args->input_chn);
	if (ret != 0)
		goto out_input;
	if (args->mode == SAMPLE_MODE_DUPLEX) {
		ret = IMP_AI_VOXA_EnableDuplex(voxa_input_type(args->input),
					args->input_dev, args->input_chn,
					args->ao_dev, args->ao_chn);
	} else {
		ret = IMP_AI_VOXA_EnableRecord(voxa_input_type(args->input),
					args->input_dev, args->input_chn);
	}
	if (ret != 0)
		goto out_input;
	pipeline_enabled = 1;
	ret = process_input_frames(args, output, vi_file);
	if (ret != 0)
		IMP_LOG_ERR(TAG, "capture processing failed mode=%s ret=%d\n",
				mode_name(args->mode), ret);

	if (pipeline_enabled) {
		int disable_ret;

		if (args->mode == SAMPLE_MODE_DUPLEX)
			disable_ret = IMP_AI_VOXA_DisableDuplex(voxa_input_type(args->input),
							args->input_dev, args->input_chn);
		else
			disable_ret = IMP_AI_VOXA_DisableRecord(voxa_input_type(args->input),
							args->input_dev, args->input_chn);
		if (disable_ret != 0 && args->result == 0)
			args->result = disable_ret;
	}
out_input:
	if (input_enabled) {
		teardown_input(args);
	}
out:
	if (vi_file)
		fclose(vi_file);
	if (output)
		fclose(output);
	if (ret != 0 && args->result == 0)
		args->result = ret;
	g_stop = 1;
	return NULL;
}

static void *playback_thread(void *arg)
{
	PlaybackArgs *args = (PlaybackArgs *)arg;
	int enabled = 0;
	int ret = 0;

	args->result = 0;

	ret = configure_ao(args->ao_dev, args->ao_chn);
	if (ret != 0) {
		args->result = ret;
		g_stop = 1;
		return NULL;
	}
	if (args->mode == SAMPLE_MODE_DUPLEX ||
		args->mode == SAMPLE_MODE_PLAYBACK) {
		ret = configure_pipeline(SAMPLE_MODE_PLAYBACK, args->ao_dev,
				args->ao_chn);
		if (ret != 0)
			goto out;
		ret = IMP_AO_VOXA_EnablePlayback(args->ao_dev, args->ao_chn);
		if (ret != 0)
			goto out;
		enabled = 1;
	}
	ret = playback_loop(args);
	if (ret != 0)
		IMP_LOG_ERR(TAG, "playback failed ret=%d\n", ret);
	if (enabled) {
		int disable_ret = IMP_AO_VOXA_DisablePlayback(args->ao_dev, args->ao_chn);
		if (disable_ret != 0 && ret == 0)
			ret = disable_ret;
	}
out:
	args->result = ret;
	IMP_AO_FlushChnBuf(args->ao_dev, args->ao_chn);
	teardown_ao(args->ao_dev, args->ao_chn);
	g_stop = 1;
	return NULL;
}

static int run_sample(void)
{
	pthread_t capture_tid;
	pthread_t playback_tid;
	CaptureArgs capture = {
		.input = g_input,
		.input_dev = g_input == SAMPLE_INPUT_DMIC ? 0 : 1,
		.input_chn = 0,
		.ao_dev = 0,
		.ao_chn = 0,
		.aging = g_aging,
		.save_output = g_save_output,
		.mode = g_mode,
	};
	PlaybackArgs playback = {0, 0, g_play_path,
		g_mode == SAMPLE_MODE_DUPLEX || g_aging, g_mode, 0};
	int ret;

	g_stop = 0;
	install_signal_handlers();
	if (g_mode == SAMPLE_MODE_PLAYBACK) {
		ret = pthread_create(&playback_tid, NULL, playback_thread, &playback);
		if (ret != 0)
			return -1;
		pthread_join(playback_tid, NULL);
		return playback.result;
	}
	if (g_mode == SAMPLE_MODE_DUPLEX) {
		ret = pthread_create(&playback_tid, NULL, playback_thread, &playback);
		if (ret != 0)
			return -1;
	}
	ret = pthread_create(&capture_tid, NULL, capture_thread, &capture);
	if (ret != 0) {
		g_stop = 1;
		if (g_mode == SAMPLE_MODE_DUPLEX)
			pthread_join(playback_tid, NULL);
		return -1;
	}
	pthread_join(capture_tid, NULL);
	g_stop = 1;
	if (g_mode == SAMPLE_MODE_DUPLEX)
		pthread_join(playback_tid, NULL);
	if (capture.result != 0)
		return capture.result;
	return g_mode == SAMPLE_MODE_DUPLEX ? playback.result : capture.result;
}

static void usage(const char *program)
{
	printf("Usage: %s [options]\n", program);
	printf("  --mode duplex|record|playback   pipeline mode (default duplex)\n");
	printf("  --input amic|dmic               input source (default amic)\n");
	printf("  --sample-rate 8000|16000        sample rate (default 16000)\n");
	printf("  --play file                     mono 16-bit PCM for AO\n");
	printf("  --out file                      save processed input output\n");
	printf("  normal input modes run for 20 seconds; aging runs until Ctrl+C\n");
	printf("  --aec-aging                     run until Ctrl+C\n");
	printf("  --save-out                      save output during aging\n");
	printf("  --ai-vol n --ai-gain n          input volume and gain\n");
	printf("  --ao-vol n --ao-gain n          output volume and gain\n");
	printf("  --hdr                           enable Duplex HDR\n");
	printf("  --vad                           enable VAD sidechain and query result\n");
	printf("  --vi                            query and save Duplex VI to %s\n",
		SAMPLE_DEFAULT_VI_FILE);
	printf("  --vi-out file                   select VI output file\n");
	printf("  --metrics                       print runtime Metrics every %d frames\n",
		SAMPLE_METRICS_INTERVAL);
	printf("  -h, --help                      show this help\n");
}

int main(int argc, char *argv[])
{
	int i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) {
			if (parse_mode(argv[++i], &g_mode) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
			if (parse_input(argv[++i], &g_input) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--sample-rate") == 0 && i + 1 < argc) {
			if (parse_rate(argv[++i]) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--play") == 0 && i + 1 < argc) {
			g_play_path = argv[++i];
		} else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
			g_output_path = argv[++i];
			g_save_output = 1;
		} else if (strcmp(argv[i], "--aec-aging") == 0 ||
				strcmp(argv[i], "--aging") == 0) {
			g_aging = 1;
		} else if (strcmp(argv[i], "--save-out") == 0) {
			g_save_output = 1;
		} else if (strcmp(argv[i], "--ai-vol") == 0 && i + 1 < argc) {
			if (parse_nonnegative(argv[++i], &g_ai_vol) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--ai-gain") == 0 && i + 1 < argc) {
			if (parse_nonnegative(argv[++i], &g_ai_gain) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--ao-vol") == 0 && i + 1 < argc) {
			if (parse_nonnegative(argv[++i], &g_ao_vol) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--ao-gain") == 0 && i + 1 < argc) {
			if (parse_nonnegative(argv[++i], &g_ao_gain) != 0)
				goto bad_arg;
		} else if (strcmp(argv[i], "--hdr") == 0) {
			g_hdr = 1;
		} else if (strcmp(argv[i], "--vad") == 0) {
			g_vad = 1;
			g_vad_set = 1;
		} else if (strcmp(argv[i], "--vi") == 0) {
			g_vi = 1;
		} else if (strcmp(argv[i], "--vi-out") == 0 && i + 1 < argc) {
			g_vi_path = argv[++i];
			g_vi = 1;
		} else if (strcmp(argv[i], "--metrics") == 0) {
			g_metrics = 1;
		} else if (strcmp(argv[i], "--help") == 0 ||
				strcmp(argv[i], "-h") == 0) {
			usage(argv[0]);
			return 0;
		} else {
			goto bad_arg;
		}
	}

	if (g_mode == SAMPLE_MODE_DUPLEX || g_mode == SAMPLE_MODE_PLAYBACK) {
		if (!g_play_path || g_play_path[0] == '\0') {
			IMP_LOG_ERR(TAG, "--play is required for %s mode\n",
					mode_name(g_mode));
			return -1;
		}
	}
	if (g_mode == SAMPLE_MODE_PLAYBACK && (g_hdr || g_vad || g_vi)) {
		IMP_LOG_ERR(TAG, "HDR/VAD/VI require input mode\n");
		return -1;
	}
	if (g_mode == SAMPLE_MODE_PLAYBACK && g_save_output) {
		IMP_LOG_WARN(TAG, "--out is ignored in playback; use impdbg playback dump for target PCM\n");
		g_save_output = 0;
	}
	if (g_vi && g_mode != SAMPLE_MODE_DUPLEX) {
		IMP_LOG_ERR(TAG, "--vi is supported only in duplex mode\n");
		return -1;
	}
	IMP_LOG_INFO(TAG,
			"mode=%s input=%s rate=%d frame_samples=%d play=%s out=%s "
			"duration_ms=%d aging=%d ai_vol=%d ai_gain=%d ao_vol=%d ao_gain=%d "
			"hdr=%d vad=%d vi=%d metrics=%d\n",
			mode_name(g_mode),
			input_name(g_input),
			g_rate, g_frame_samples, g_play_path, g_output_path,
			SAMPLE_RUN_DURATION_MS,
			g_aging, g_ai_vol, g_ai_gain, g_ao_vol, g_ao_gain, g_hdr,
			g_vad, g_vi, g_metrics);
	return run_sample();

bad_arg:
	usage(argv[0]);
	return -1;
}
