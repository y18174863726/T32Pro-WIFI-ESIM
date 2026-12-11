// Copyright (c) 2020 Cesanta Software Limited
// All rights reserved
//
// See https://mongoose.ws/tutorials/json-rpc-over-websocket/

#include <pthread.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include "mongoose.h"
#include <imp/imp_common.h>
#include <imp/imp_system.h>
#include <imp/imp_utils.h>
#include <imp/imp_framesource.h>
#include <imp/imp_encoder.h>
#include <imp/imp_isp.h>
#include <imp/imp_log.h>
#include <imp/imp_osd.h>
#include <imp/isp_osd.h>
#include <imp/imp_audio.h>
#include <imp/imp_dmic.h>
#include "bgramapinfo.h"
#include "option.h"
#include "rtspserver.h"
#include "videoinput.h"
#ifndef CARRIER_WEB_ROOT
#define CARRIER_WEB_ROOT "/system/bin/web_root"
#endif
#ifndef CARRIER_IMPDBG_PATH
#define CARRIER_IMPDBG_PATH "/usr/bin/impdbg"
#endif
#ifndef CARRIER_LOGCAT_PATH
#define CARRIER_LOGCAT_PATH "/usr/bin/logcat"
#endif

static const char *s_listen_on = "ws://0.0.0.0:8000";
static const char *s_web_root = CARRIER_WEB_ROOT;
static struct mg_rpc *s_rpc_head = NULL;
static pthread_t server_thread_id;
static volatile int webserver_stop_requested = 0;
static int webserver_thread_started = 0;

#define TAG "mongoose_server"

extern int g_autoir_enable;

#define GET_ATTR_LONG(struct_prefix, param) \
    struct_prefix.param = mg_json_get_long(r->frame, "$.params.attrs." #param, -1); \
    if (struct_prefix.param < 0) { \
        goto error; \
    }

#define GET_ATTR_INT(prefix, param) \
    prefix = mg_json_get_long(r->frame, "$.params.attrs." #param, -1); \
    if (prefix < 0) { \
        goto error; \
    }

#define WEB_GET_LONG(name, def) mg_json_get_long(r->frame, "$.params.attrs." name, def)

/* mg_json_get_long's default value must not be confused with a valid value. */
static int web_attr_long(struct mg_rpc_req *r, const char *name, long *out)
{
  char path[96];
  long value;
  if (r == NULL || name == NULL || out == NULL) return -1;
  snprintf(path, sizeof(path), "$.params.attrs.%s", name);
  value = mg_json_get_long(r->frame, path, LONG_MIN);
  if (value == LONG_MIN) return -1;
  *out = value;
  return 0;
}

static int web_attr_int64(struct mg_rpc_req *r, const char *name, int64_t *out)
{
  char path[96], *text, *end;
  int64_t value;
  struct mg_str token;
  if (r == NULL || name == NULL || out == NULL) return -1;
  snprintf(path, sizeof(path), "$.params.attrs.%s", name);
  token = mg_json_get_tok(r->frame, path);
  if (token.buf == NULL || token.len == 0 || token.len >= 64) return -1;
  text = (char *) malloc(token.len + 1);
  if (text == NULL) return -1;
  memcpy(text, token.buf, token.len); text[token.len] = '\0';
  errno = 0; value = (int64_t) strtoll(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0') { free(text); return -1; }
  free(text); *out = value; return 0;
}

static int web_attr_hex32(struct mg_rpc_req *r, const char *name, uint32_t *out)
{
  char path[96], *text, *end;
  unsigned long value;
  if (r == NULL || name == NULL || out == NULL) return -1;
  snprintf(path, sizeof(path), "$.params.attrs.%s", name);
  text = mg_json_get_str(r->frame, path);
  if (text == NULL || *text == '\0') { free(text); return -1; }
  if (text[0] != '0' || (text[1] != 'x' && text[1] != 'X') || text[2] == '\0') {
    free(text); return -1;
  }
  errno = 0;
  value = strtoul(text, &end, 16);
  if (errno != 0 || end == text || *end != '\0' || value > UINT32_MAX) {
    free(text); return -1;
  }
  *out = (uint32_t)value;
  free(text);
  return 0;
}

static int web_attr_range(struct mg_rpc_req *r, const char *name, long min,
                          long max, long *out)
{
  if (web_attr_long(r, name, out) < 0 || *out < min || *out > max) return -1;
  return 0;
}

static int web_valid_channel(int channel, int max)
{
  return channel >= 0 && channel < max;
}

/* IMP encoder APIs require an existing channel, not just an in-range ID. */
static int web_encoder_channel_exists(int channel)
{
  IMPEncoderCHNAttr attr = {0};
  return web_valid_channel(channel, 32) &&
         IMP_Encoder_GetChnAttr(channel, &attr) == 0 &&
         attr.encAttr.picWidth > 0 && attr.encAttr.picHeight > 0;
}

static int web_require_encoder_channel(int channel)
{
  return web_encoder_channel_exists(channel);
}

/* carrier-server's active audio graph uses AI(1,0) and AO(0,0) only. */
static int web_valid_audio_endpoint(int kind, int dev, int channel)
{
  if (channel != 0) return 0;
  if (kind == 0 || kind == 2 || kind == 4) return dev == 1;
  if (kind == 1 || kind == 3 || kind == 5) return dev == 0;
  return 0;
}

static int web_validate_vui(struct mg_rpc_req *r, int h265)
{
  static const char *flags[] = { "aspectRatioPresent", "videoSignalPresent", "fullRange", "colourPresent", "timingPresent" };
  static const char *bytes[] = { "aspectRatioIdc", "colourPrimaries", "transferCharacteristics", "matrixCoefficients" };
  size_t i;
  long value;
  for (i = 0; i < sizeof(flags) / sizeof(flags[0]); i++) if (web_attr_range(r, flags[i], 0, 1, &value) < 0) return -1;
  for (i = 0; i < sizeof(bytes) / sizeof(bytes[0]); i++) if (web_attr_range(r, bytes[i], 0, 255, &value) < 0) return -1;
  if (web_attr_range(r, "videoFormat", 0, 7, &value) < 0 ||
      web_attr_range(r, "sarWidth", 0, UINT_MAX, &value) < 0 ||
      web_attr_range(r, "sarHeight", 0, UINT_MAX, &value) < 0 ||
      web_attr_range(r, "numUnitsInTick", 0, UINT_MAX, &value) < 0 ||
      web_attr_range(r, "timeScale", 0, UINT_MAX, &value) < 0) return -1;
  if (!h265 && web_attr_range(r, "fixedFrameRate", 0, 1, &value) < 0) return -1;
  if (h265 && web_attr_range(r, "pocTicksMinus1", 0, UINT_MAX, &value) < 0) return -1;
  return 0;
}

/* Keep the exact values submitted by the web page visible in carrier logs.
 * Logging the JSON tokens preserves strings, booleans, arrays and numbers. */
static void web_log_rpc_fields(struct mg_rpc_req *r, const char *api)
{
  char *op = mg_json_get_str(r->frame, "$.params.op");
  struct mg_str attrs = mg_json_get_tok(r->frame, "$.params.attrs");
  struct mg_str key, value;
  size_t ofs = 0;

  printf("WEB_RPC api=%s op=%s\n", api, op != NULL ? op : "(none)");
  while (attrs.buf != NULL && (ofs = mg_json_next(attrs, ofs, &key, &value)) != 0) {
    printf("WEB_RPC api=%s op=%s field=%.*s value=%.*s\n", api,
           op != NULL ? op : "(none)", (int) key.len, key.buf,
           (int) value.len, value.buf);
  }
  fflush(stdout);
  free(op);
}

static int web_get_op(struct mg_rpc_req *r, int *channel)
{
  char *op = mg_json_get_str(r->frame, "$.params.op");
  if (channel != NULL)
    *channel = (int) WEB_GET_LONG("channel", -1);
  if (op == NULL) return 0;
  if (strcmp(op, "GET") == 0) { free(op); return 1; }
  if (strcmp(op, "SET") == 0) { free(op); return 2; }
  free(op);
  return 0;
}

static void web_rpc_rc(struct mg_rpc_req *r, int rc)
{
  if (rc == 0) mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  else mg_rpc_err(r, rc, "{%m:%d,%m:%m}", MG_ESC("rc"), rc,
                  MG_ESC("msg"), MG_ESC("SDK call failed"));
}

static int web_parse_byte_list(const char *text, uint8_t *out, size_t cap,
                               size_t *count)
{
  char *copy, *token, *end;
  size_t n = 0;
  unsigned long value;
  if (text == NULL || out == NULL || count == NULL) return -1;
  copy = strdup(text);
  if (copy == NULL) return -1;
  token = strtok(copy, "[], \t\r\n");
  while (token != NULL) {
    if (n >= cap) { free(copy); return -1; }
    value = strtoul(token, &end, 0);
    if (*token == '\0' || *end != '\0' || value > 255) {
      free(copy); return -1;
    }
    out[n++] = (uint8_t) value;
    token = strtok(NULL, "[], \t\r\n");
  }
  free(copy);
  *count = n;
  return n > 0 ? 0 : -1;
}

void RPC_IMP_ISP_Tuning_SetMaskBlock(struct mg_rpc_req *r)
{
  IMPISPMaskBlockAttr v = {0};
  int num = (int) WEB_GET_LONG("channel", -1), op;
  int ret;
  long value;
  web_log_rpc_fields(r, "IMP_ISP_Tuning_SetMaskBlock");
  op = web_get_op(r, NULL);
  if (num < 0 || num >= IMPVI_BUTT || op == 0) { web_rpc_rc(r, -1); return; }
  if (web_attr_range(r, "chx", 0, 2, &value) < 0) {
    web_rpc_rc(r, -1); return;
  }
  v.chx = (uint8_t)value;
  if (web_attr_range(r, "pinum", 0, 3, &value) < 0) { web_rpc_rc(r, -1); return; }
  v.pinum = (uint8_t)value;
  ret = IMP_ISP_Tuning_GetMaskBlock((IMPVI_NUM) num, &v);
  if (ret < 0) { web_rpc_rc(r, ret); return; }
  if (op == 2) {
    long x;
    if (web_attr_range(r, "mask_en", 0, 1, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_en = (uint8_t)x;
    if (web_attr_range(r, "mask_pos_top", 0, 65535, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_pos_top = (uint16_t)x;
    if (web_attr_range(r, "mask_pos_left", 0, 65535, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_pos_left = (uint16_t)x;
    if (web_attr_range(r, "mask_width", 1, 65535, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_width = (uint16_t)x;
    if (web_attr_range(r, "mask_height", 1, 65535, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_height = (uint16_t)x;
    if (web_attr_range(r, "mask_type", 0, 1, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_type = (IMPISP_MASK_TYPE)x;
    if (web_attr_range(r, "r_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.argb.r_value = (uint8_t)x;
    if (web_attr_range(r, "g_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.argb.g_value = (uint8_t)x;
    if (web_attr_range(r, "b_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.argb.b_value = (uint8_t)x;
    if (web_attr_range(r, "y_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.ayuv.y_value = (uint8_t)x;
    if (web_attr_range(r, "u_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.ayuv.u_value = (uint8_t)x;
    if (web_attr_range(r, "v_value", 0, 255, &x) < 0) { web_rpc_rc(r, -1); return; } v.mask_value.ayuv.v_value = (uint8_t)x;
    ret = IMP_ISP_Tuning_SetMaskBlock((IMPVI_NUM) num, &v);
  }
  if (op == 1) {
    mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"), MG_ESC("channel"), num,
      MG_ESC("chx"), v.chx, MG_ESC("pinum"), v.pinum, MG_ESC("mask_en"), v.mask_en,
      MG_ESC("mask_pos_top"), v.mask_pos_top, MG_ESC("mask_pos_left"), v.mask_pos_left,
      MG_ESC("mask_width"), v.mask_width, MG_ESC("mask_height"), v.mask_height,
      MG_ESC("mask_type"), v.mask_type, MG_ESC("r_value"), v.mask_value.argb.r_value,
      MG_ESC("g_value"), v.mask_value.argb.g_value, MG_ESC("b_value"), v.mask_value.argb.b_value,
      MG_ESC("y_value"), v.mask_value.ayuv.y_value, MG_ESC("u_value"), v.mask_value.ayuv.u_value,
      MG_ESC("v_value"), v.mask_value.ayuv.v_value);
    return;
  }
  web_rpc_rc(r, ret);
}

void RPC_IMP_ISP_SetFrameDropOnce(struct mg_rpc_req *r)
{
  IMPISPFrameDropAttr v = {0};
  int num = (int) WEB_GET_LONG("channel", -1), op, i, ret;
  web_log_rpc_fields(r, "IMP_ISP_SetFrameDropOnce");
  op = web_get_op(r, NULL);
  if (num < 0 || num >= IMPVI_BUTT || op == 0) { web_rpc_rc(r, -1); return; }
  ret = IMP_ISP_GetFrameDropOnce((IMPVI_NUM) num, &v);
  if (ret < 0) { web_rpc_rc(r, ret); return; }
  if (op == 2) {
    long x;
    for (i = 0; i < 3; i++) {
      char name[32];
      snprintf(name, sizeof(name), "ch%d_enable", i); if (web_attr_range(r, name, 0, 1, &x) < 0) { web_rpc_rc(r, -1); return; } v.fdrop[i].enable = x;
      snprintf(name, sizeof(name), "ch%d_lsize", i); if (web_attr_range(r, name, 0, 31, &x) < 0) { web_rpc_rc(r, -1); return; } v.fdrop[i].lsize = x;
      snprintf(name, sizeof(name), "ch%d_fmark", i); if (web_attr_range(r, name, 0, UINT_MAX, &x) < 0) { web_rpc_rc(r, -1); return; } v.fdrop[i].fmark = x;
    }
    ret = IMP_ISP_SetFrameDropOnce((IMPVI_NUM) num, &v);
  }
  if (op == 1) {
    mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%u,%m:%d,%m:%d,%m:%u,%m:%d,%m:%d,%m:%u}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"), MG_ESC("channel"), num,
      MG_ESC("ch0_enable"), v.fdrop[0].enable, MG_ESC("ch0_lsize"), v.fdrop[0].lsize, MG_ESC("ch0_fmark"), v.fdrop[0].fmark,
      MG_ESC("ch1_enable"), v.fdrop[1].enable, MG_ESC("ch1_lsize"), v.fdrop[1].lsize, MG_ESC("ch1_fmark"), v.fdrop[1].fmark,
      MG_ESC("ch2_enable"), v.fdrop[2].enable, MG_ESC("ch2_lsize"), v.fdrop[2].lsize, MG_ESC("ch2_fmark"), v.fdrop[2].fmark);
    return;
  }
  web_rpc_rc(r, ret);
}

// This RESTful server implements the following endpoints:
//   /websocket - upgrade to Websocket, and implement websocket echo server
//   any other URI serves static files from s_web_root
static void fn(struct mg_connection *c, int ev, void *ev_data) {
  if (ev == MG_EV_OPEN) {
    // c->is_hexdumping = 1;
  } else if (ev == MG_EV_WS_OPEN) {
    c->data[0] = 'W';  // Mark this connection as an established WS client
  } else if (ev == MG_EV_HTTP_MSG) {
    struct mg_http_message *hm = (struct mg_http_message *) ev_data;
    if (mg_match(hm->uri, mg_str("/websocket"), NULL)) {
      // Upgrade to websocket. From now on, a connection is a full-duplex
      // Websocket connection, which will receive MG_EV_WS_MSG events.
      mg_ws_upgrade(c, hm, NULL);
    } else {
      // Serve static files
      struct mg_http_serve_opts opts = {.root_dir = s_web_root};
      mg_http_serve_dir(c, ev_data, &opts);
    }
  } else if (ev == MG_EV_WS_MSG) {
    // Got websocket frame. Received data is wm->data
    struct mg_ws_message *wm = (struct mg_ws_message *) ev_data;
    struct mg_iobuf io = {0, 0, 0, 512};
    struct mg_rpc_req r = {&s_rpc_head, 0, mg_pfn_iobuf, &io, 0, wm->data};
    mg_rpc_process(&r);
    if (io.buf) mg_ws_send(c, (char *) io.buf, io.len, WEBSOCKET_OP_TEXT);
    mg_iobuf_free(&io);
  }
}

#if 0
static void timer_fn(void *arg) {
  struct mg_mgr *mgr = (struct mg_mgr *) arg;
  // Broadcast message to all connected websocket clients.
  for (struct mg_connection *c = mgr->conns; c != NULL; c = c->next) {
    if (c->data[0] != 'W') continue;
    mg_ws_printf(c, WEBSOCKET_OP_TEXT, "{%m:%m,%m:[%d,%d,%d]}",
                 MG_ESC("method"), MG_ESC("notification1"), MG_ESC("params"), 1,
                 2, 3);
  }
}
#endif

void RPC_IMP_Encoder_SetChnAttrRcMode(struct mg_rpc_req *r)
{
  int channel = 0;
  int ret = 0;
  char *enctype_rcmode;
  IMPEncoderAttrRcMode rcmode={0};
  IMPPayloadType type={0};
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  enctype_rcmode = mg_json_get_str(r->frame, "$.params.attrs.enctype_rcmode");
  if (enctype_rcmode == NULL) {
    goto error;
  }
  if (channel < 0) {
    goto error;
  }
  printf("channel: %d, enctype_rcmode: %s\n", channel, enctype_rcmode);
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }

  ret = IMP_Encoder_GetChnAttrRcMode(channel, &rcmode);
  if (ret < 0) {
    goto error;
  }

  if (type == PT_H264) {
    if (strcmp(enctype_rcmode, "H264_FIXQP") == 0) {
      rcmode.rcMode = ENC_RC_MODE_FIXQP;
      GET_ATTR_LONG(rcmode.attrH264FixQp, IQp)
      GET_ATTR_LONG(rcmode.attrH264FixQp, PQp)
      GET_ATTR_LONG(rcmode.attrH264FixQp, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264FixQp, BQp)
    } else if (strcmp(enctype_rcmode, "H264_CBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_CBR;
      GET_ATTR_LONG(rcmode.attrH264Cbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH264Cbr, minQp)
      GET_ATTR_LONG(rcmode.attrH264Cbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264Cbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH264Cbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH264Cbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH264Cbr, outBitRate)
      GET_ATTR_LONG(rcmode.attrH264Cbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH264Cbr, IPfrmQPDelta)
      GET_ATTR_LONG(rcmode.attrH264Cbr, PPfrmQPDelta)
      GET_ATTR_LONG(rcmode.attrH264Cbr, staticTime)
      GET_ATTR_LONG(rcmode.attrH264Cbr, flucLvl)
      GET_ATTR_LONG(rcmode.attrH264Cbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH264Cbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH264Cbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH264Cbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH264Cbr, maxPPictureSize)

      printf("rcmode.attrH264Cbr.maxQp = %d\n", rcmode.attrH264Cbr.maxQp);
      printf("rcmode.attrH264Cbr.minQp = %d\n", rcmode.attrH264Cbr.minQp);
      printf("rcmode.attrH264Cbr.blkQpEn = %d\n", rcmode.attrH264Cbr.blkQpEn);
      printf("rcmode.attrH264Cbr.initialQp = %d\n", rcmode.attrH264Cbr.initialQp);
      printf("rcmode.attrH264Cbr.maxIQp = %d\n", rcmode.attrH264Cbr.maxIQp);
      printf("rcmode.attrH264Cbr.minIQp = %d\n", rcmode.attrH264Cbr.minIQp);
      printf("rcmode.attrH264Cbr.outBitRate = %d\n", rcmode.attrH264Cbr.outBitRate);
      printf("rcmode.attrH264Cbr.iBiasLvl = %d\n", rcmode.attrH264Cbr.iBiasLvl);
      printf("rcmode.attrH264Cbr.IPfrmQPDelta = %d\n", rcmode.attrH264Cbr.IPfrmQPDelta);
      printf("rcmode.attrH264Cbr.PPfrmQPDelta = %d\n", rcmode.attrH264Cbr.PPfrmQPDelta);
      printf("rcmode.attrH264Cbr.staticTime = %d\n", rcmode.attrH264Cbr.staticTime);
      printf("rcmode.attrH264Cbr.flucLvl = %d\n", rcmode.attrH264Cbr.flucLvl);
      printf("rcmode.attrH264Cbr.qualityLvl = %d\n", rcmode.attrH264Cbr.qualityLvl);
      printf("rcmode.attrH264Cbr.maxIprop = %d\n", rcmode.attrH264Cbr.maxIprop);
      printf("rcmode.attrH264Cbr.minIprop = %d\n", rcmode.attrH264Cbr.minIprop);
      printf("rcmode.attrH264Cbr.maxIPictureSize = %d\n", rcmode.attrH264Cbr.maxIPictureSize);
      printf("rcmode.attrH264Cbr.maxPPictureSize = %d\n", rcmode.attrH264Cbr.maxPPictureSize);
    } else if (strcmp(enctype_rcmode, "H264_VBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_VBR;
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH264Vbr, minQp)
      GET_ATTR_LONG(rcmode.attrH264Vbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264Vbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH264Vbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH264Vbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH264Vbr, changePos)
      GET_ATTR_LONG(rcmode.attrH264Vbr, staticTime)
      GET_ATTR_LONG(rcmode.attrH264Vbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH264Vbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH264Vbr, maxPPictureSize)
    } else if (strcmp(enctype_rcmode, "H264_SMART") == 0) {
      rcmode.rcMode = ENC_RC_MODE_SMART;
      GET_ATTR_LONG(rcmode.attrH264Smart, maxQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, minQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264Smart, initialQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxIQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, minIQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH264Smart, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH264Smart, changePos)
      GET_ATTR_LONG(rcmode.attrH264Smart, staticTime)
     // GET_ATTR_LONG(rcmode.attrH264Smart, flucLvl)
      GET_ATTR_LONG(rcmode.attrH264Smart, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxIprop)
      GET_ATTR_LONG(rcmode.attrH264Smart, minIprop)

      GET_ATTR_LONG(rcmode.attrH264Smart, minStillRate)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxStillQp)
      GET_ATTR_LONG(rcmode.attrH264Smart, superSmartEn)
      GET_ATTR_LONG(rcmode.attrH264Smart, supSmtStillLvl)
      GET_ATTR_LONG(rcmode.attrH264Smart, supSmtStillRateLvl)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxSupSmtStillRate)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH264Smart, maxPPictureSize)
    } else if (strcmp(enctype_rcmode, "H264_CVBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_CVBR;
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH264CVbr, minQp)
      GET_ATTR_LONG(rcmode.attrH264CVbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264CVbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH264CVbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH264CVbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH264CVbr, changePos)
      //GET_ATTR_LONG(rcmode.attrH264CVbr, staticTime)

      GET_ATTR_LONG(rcmode.attrH264CVbr, longMaxBitRate)
      GET_ATTR_LONG(rcmode.attrH264CVbr, longMinBitRate)
      GET_ATTR_LONG(rcmode.attrH264CVbr, shortStatTime)
      GET_ATTR_LONG(rcmode.attrH264CVbr, longStatTime)
      GET_ATTR_LONG(rcmode.attrH264CVbr, extraBitRate)

      GET_ATTR_LONG(rcmode.attrH264CVbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH264CVbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH264CVbr, maxPPictureSize)
    } else if (strcmp(enctype_rcmode, "H264_AVBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_AVBR;
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH264AVbr, minQp)
      GET_ATTR_LONG(rcmode.attrH264AVbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH264AVbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH264AVbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH264AVbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH264AVbr, changePos)
      GET_ATTR_LONG(rcmode.attrH264AVbr, staticTime)

      GET_ATTR_LONG(rcmode.attrH264AVbr, minStillRate)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxStillQp)

      GET_ATTR_LONG(rcmode.attrH264AVbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH264AVbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH264AVbr, maxPPictureSize)
    } 
    else 
    {
      mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"Now is H264,but you want to set %s,please change stream type first\"}",enctype_rcmode);
      free(enctype_rcmode);
      return;
    }
  } else if (type == PT_H265) {
    if (strcmp(enctype_rcmode, "H265_FIXQP") == 0) {
      rcmode.rcMode = ENC_RC_MODE_FIXQP;
    } else if (strcmp(enctype_rcmode, "H265_CBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_CBR;
    } else if (strcmp(enctype_rcmode, "H265_VBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_VBR;
    } else if (strcmp(enctype_rcmode, "H265_SMART") == 0) {
      rcmode.rcMode = ENC_RC_MODE_SMART;
    } else if (strcmp(enctype_rcmode, "H265_CVBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_CVBR;
    } else if (strcmp(enctype_rcmode, "H265_AVBR") == 0) {
      rcmode.rcMode = ENC_RC_MODE_AVBR;
    } else {
      mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"Now is H265,but you want to set %s,please change stream type first\"}",enctype_rcmode);
      free(enctype_rcmode);
      return;
    }
  } else {
    goto error;
  }

  if (type == PT_H265)
  {
    if (rcmode.rcMode == ENC_RC_MODE_FIXQP)
    {
      GET_ATTR_LONG(rcmode.attrH265FixQp, IQp)
      GET_ATTR_LONG(rcmode.attrH265FixQp, PQp)
      GET_ATTR_LONG(rcmode.attrH265FixQp, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265FixQp, BQp)
    }
    else if (rcmode.rcMode == ENC_RC_MODE_CBR)
    {
      GET_ATTR_LONG(rcmode.attrH265Cbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH265Cbr, minQp)
      GET_ATTR_LONG(rcmode.attrH265Cbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265Cbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH265Cbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH265Cbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH265Cbr, outBitRate)
      GET_ATTR_LONG(rcmode.attrH265Cbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH265Cbr, IPfrmQPDelta)
      GET_ATTR_LONG(rcmode.attrH265Cbr, PPfrmQPDelta)
      GET_ATTR_LONG(rcmode.attrH265Cbr, staticTime)
      GET_ATTR_LONG(rcmode.attrH265Cbr, flucLvl)
      GET_ATTR_LONG(rcmode.attrH265Cbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH265Cbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH265Cbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH265Cbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH265Cbr, maxPPictureSize)

      printf("rcmode.attrH265Cbr.maxQp = %d\n", rcmode.attrH265Cbr.maxQp);
      printf("rcmode.attrH265Cbr.minQp = %d\n", rcmode.attrH265Cbr.minQp);
      printf("rcmode.attrH265Cbr.blkQpEn = %d\n", rcmode.attrH265Cbr.blkQpEn);
      printf("rcmode.attrH265Cbr.initialQp = %d\n", rcmode.attrH265Cbr.initialQp);
      printf("rcmode.attrH265Cbr.maxIQp = %d\n", rcmode.attrH265Cbr.maxIQp);
      printf("rcmode.attrH265Cbr.minIQp = %d\n", rcmode.attrH265Cbr.minIQp);
      printf("rcmode.attrH265Cbr.outBitRate = %d\n", rcmode.attrH265Cbr.outBitRate);
      printf("rcmode.attrH265Cbr.iBiasLvl = %d\n", rcmode.attrH265Cbr.iBiasLvl);
      printf("rcmode.attrH265Cbr.IPfrmQPDelta = %d\n", rcmode.attrH265Cbr.IPfrmQPDelta);
      printf("rcmode.attrH265Cbr.PPfrmQPDelta = %d\n", rcmode.attrH265Cbr.PPfrmQPDelta);
      printf("rcmode.attrH265Cbr.staticTime = %d\n", rcmode.attrH265Cbr.staticTime);
      printf("rcmode.attrH265Cbr.flucLvl = %d\n", rcmode.attrH265Cbr.flucLvl);
      printf("rcmode.attrH265Cbr.qualityLvl = %d\n", rcmode.attrH265Cbr.qualityLvl);
      printf("rcmode.attrH265Cbr.maxIprop = %d\n", rcmode.attrH265Cbr.maxIprop);
      printf("rcmode.attrH265Cbr.minIprop = %d\n", rcmode.attrH265Cbr.minIprop);
      printf("rcmode.attrH265Cbr.maxIPictureSize = %d\n", rcmode.attrH265Cbr.maxIPictureSize);
      printf("rcmode.attrH265Cbr.maxPPictureSize = %d\n", rcmode.attrH265Cbr.maxPPictureSize);
    }
    else if (rcmode.rcMode == ENC_RC_MODE_VBR)
    {

      GET_ATTR_LONG(rcmode.attrH265Vbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH265Vbr, minQp)
      GET_ATTR_LONG(rcmode.attrH265Vbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265Vbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH265Vbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH265Vbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH265Vbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH265Vbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH265Vbr, changePos)
      GET_ATTR_LONG(rcmode.attrH265Vbr, staticTime)
      GET_ATTR_LONG(rcmode.attrH265Vbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH265Vbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH265Vbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH265Vbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH265Vbr, maxPPictureSize)

    }
    else if(rcmode.rcMode == ENC_RC_MODE_SMART)
    {
      GET_ATTR_LONG(rcmode.attrH265Smart, maxQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, minQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265Smart, initialQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxIQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, minIQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH265Smart, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH265Smart, changePos)
      GET_ATTR_LONG(rcmode.attrH265Smart, staticTime)
     // GET_ATTR_LONG(rcmode.attrH265Smart, flucLvl)
      GET_ATTR_LONG(rcmode.attrH265Smart, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxIprop)
      GET_ATTR_LONG(rcmode.attrH265Smart, minIprop)

      GET_ATTR_LONG(rcmode.attrH265Smart, minStillRate)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxStillQp)
      GET_ATTR_LONG(rcmode.attrH265Smart, superSmartEn)
      GET_ATTR_LONG(rcmode.attrH265Smart, supSmtStillLvl)
      GET_ATTR_LONG(rcmode.attrH265Smart, supSmtStillRateLvl)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxSupSmtStillRate)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH265Smart, maxPPictureSize)
    }
    else if(rcmode.rcMode == ENC_RC_MODE_CVBR)
    {
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH265CVbr, minQp)
      GET_ATTR_LONG(rcmode.attrH265CVbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265CVbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH265CVbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH265CVbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH265CVbr, changePos)
      //GET_ATTR_LONG(rcmode.attrH265CVbr, staticTime)

      GET_ATTR_LONG(rcmode.attrH265CVbr, longMaxBitRate)
      GET_ATTR_LONG(rcmode.attrH265CVbr, longMinBitRate)
      GET_ATTR_LONG(rcmode.attrH265CVbr, shortStatTime)
      GET_ATTR_LONG(rcmode.attrH265CVbr, longStatTime)
      GET_ATTR_LONG(rcmode.attrH265CVbr, extraBitRate)

      GET_ATTR_LONG(rcmode.attrH265CVbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH265CVbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH265CVbr, maxPPictureSize)
    }
    else if(rcmode.rcMode == ENC_RC_MODE_AVBR)
    {
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxQp)
      GET_ATTR_LONG(rcmode.attrH265AVbr, minQp)
      GET_ATTR_LONG(rcmode.attrH265AVbr, blkQpEn)
      GET_ATTR_LONG(rcmode.attrH265AVbr, initialQp)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxIQp)
      GET_ATTR_LONG(rcmode.attrH265AVbr, minIQp)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxBitRate)
      GET_ATTR_LONG(rcmode.attrH265AVbr, iBiasLvl)
      GET_ATTR_LONG(rcmode.attrH265AVbr, changePos)
      GET_ATTR_LONG(rcmode.attrH265AVbr, staticTime)

      GET_ATTR_LONG(rcmode.attrH265AVbr, minStillRate)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxStillQp)

      GET_ATTR_LONG(rcmode.attrH265AVbr, qualityLvl)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxIprop)
      GET_ATTR_LONG(rcmode.attrH265AVbr, minIprop)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxIPictureSize)
      GET_ATTR_LONG(rcmode.attrH265AVbr, maxPPictureSize)
    }
    else
    {
      goto error;
    }
  }
  ret = IMP_Encoder_SetChnAttrRcMode(channel, &rcmode);
  if (ret < 0) {
      goto error;
  }

  free(enctype_rcmode);
  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  free(enctype_rcmode);
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_Encoder_GetChnAttrRcMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  char enctype_rcmode[32] = {0};
  int ret = 0;
  IMPEncoderAttrRcMode rcmode;
  IMPPayloadType type;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnAttrRcMode(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }
  ret = IMP_Encoder_GetChnAttrRcMode(channel, &rcmode);
  if (ret < 0) {
    goto error;
  }
  printf("type =%d\n",type);
  printf("rcmode.rcMode =%d\n",rcmode.rcMode);

  if (type == PT_H264) {
    switch (rcmode.rcMode) {
    case ENC_RC_MODE_FIXQP:
      strcpy(enctype_rcmode, "H264_FIXQP");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d}}",
        MG_ESC("rc"), 0, MG_ESC("attrs"),
        MG_ESC("channel"), channel,
        MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
        MG_ESC("IQp"), rcmode.attrH264FixQp.IQp,
        MG_ESC("PQp"), rcmode.attrH264FixQp.PQp,
        MG_ESC("BQp"), rcmode.attrH264FixQp.BQp,
        MG_ESC("blkQpEn"), rcmode.attrH264FixQp.blkQpEn);
      break;
    case ENC_RC_MODE_CBR:
      strcpy(enctype_rcmode, "H264_CBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
        MG_ESC("rc"), 0, MG_ESC("attrs"),
        MG_ESC("channel"), channel,
        MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
        MG_ESC("maxQp"), rcmode.attrH264Cbr.maxQp,
        MG_ESC("minQp"), rcmode.attrH264Cbr.minQp,
        MG_ESC("blkQpEn"), rcmode.attrH264Cbr.blkQpEn,
        MG_ESC("initialQp"), rcmode.attrH264Cbr.initialQp,
        MG_ESC("maxIQp"), rcmode.attrH264Cbr.maxIQp,
        MG_ESC("minIQp"), rcmode.attrH264Cbr.minIQp,
        MG_ESC("outBitRate"), rcmode.attrH264Cbr.outBitRate,
        MG_ESC("iBiasLvl"), rcmode.attrH264Cbr.iBiasLvl,
        MG_ESC("IPfrmQPDelta"), rcmode.attrH264Cbr.IPfrmQPDelta,
        MG_ESC("PPfrmQPDelta"), rcmode.attrH264Cbr.PPfrmQPDelta,
        MG_ESC("staticTime"), rcmode.attrH264Cbr.staticTime,
        MG_ESC("flucLvl"), rcmode.attrH264Cbr.flucLvl,
        MG_ESC("qualityLvl"), rcmode.attrH264Cbr.qualityLvl,
        MG_ESC("maxIprop"), rcmode.attrH264Cbr.maxIprop,
        MG_ESC("minIprop"), rcmode.attrH264Cbr.minIprop,
        MG_ESC("maxIPictureSize"), rcmode.attrH264Cbr.maxIPictureSize,
        MG_ESC("maxPPictureSize"), rcmode.attrH264Cbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_VBR:
      strcpy(enctype_rcmode, "H264_VBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH264Vbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH264Vbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH264Vbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH264Vbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH264Vbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH264Vbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH264Vbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH264Vbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH264Vbr.changePos,
      MG_ESC("staticTime"), rcmode.attrH264Vbr.staticTime,
      MG_ESC("qualityLvl"), rcmode.attrH264Vbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH264Vbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH264Vbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH264Vbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH264Vbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_SMART:
      strcpy(enctype_rcmode, "H264_SMART");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH264Smart.maxQp,
      MG_ESC("minQp"), rcmode.attrH264Smart.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH264Smart.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH264Smart.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH264Smart.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH264Smart.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH264Smart.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH264Smart.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH264Smart.changePos,
      MG_ESC("staticTime"), rcmode.attrH264Smart.staticTime,
      MG_ESC("qualityLvl"), rcmode.attrH264Smart.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH264Smart.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH264Smart.minIprop,

      MG_ESC("minStillRate"), rcmode.attrH264Smart.minStillRate,
      MG_ESC("maxStillQp"), rcmode.attrH264Smart.maxStillQp,
      MG_ESC("superSmartEn"), rcmode.attrH264Smart.superSmartEn,
      MG_ESC("supSmtStillLvl"), rcmode.attrH264Smart.supSmtStillLvl,
      MG_ESC("supSmtStillRateLvl"), rcmode.attrH264Smart.supSmtStillRateLvl,
      MG_ESC("maxSupSmtStillRate"), rcmode.attrH264Smart.maxSupSmtStillRate,

      MG_ESC("maxIPictureSize"), rcmode.attrH264Smart.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH264Smart.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_CVBR:
      strcpy(enctype_rcmode, "H264_CVBR");

      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH264CVbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH264CVbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH264CVbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH264CVbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH264CVbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH264CVbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH264CVbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH264CVbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH264CVbr.changePos,

      MG_ESC("longMaxBitRate"), rcmode.attrH264CVbr.longMaxBitRate,
      MG_ESC("longMinBitRate"), rcmode.attrH264CVbr.longMinBitRate,
      MG_ESC("shortStatTime"), rcmode.attrH264CVbr.shortStatTime,
      MG_ESC("longStatTime"), rcmode.attrH264CVbr.longStatTime,
      MG_ESC("extraBitRate"), rcmode.attrH264CVbr.extraBitRate,

      MG_ESC("qualityLvl"), rcmode.attrH264CVbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH264CVbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH264CVbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH264CVbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH264CVbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_AVBR:
      strcpy(enctype_rcmode, "H264_AVBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH264AVbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH264AVbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH264AVbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH264AVbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH264AVbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH264AVbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH264AVbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH264AVbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH264AVbr.changePos,

      MG_ESC("staticTime"), rcmode.attrH264AVbr.staticTime,
      MG_ESC("minStillRate"), rcmode.attrH264AVbr.minStillRate,
      MG_ESC("maxStillQp"), rcmode.attrH264AVbr.maxStillQp,

      MG_ESC("qualityLvl"), rcmode.attrH264AVbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH264AVbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH264AVbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH264AVbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH264AVbr.maxPPictureSize
      );
      break;
    default:
      strcpy(enctype_rcmode, "H264_UNKNOWN");
      break;
    }
     //mg_rpc_ok(r, "{\"rc\":0, \"msg\":\"call success\", \"data\":{\"rcMode\":\"%s\"}}", enctype_rcmode);
     return;
  }

  if (type == PT_H265) {
    switch (rcmode.rcMode) {
      printf("rcmode.rcMode =%d\n",rcmode.rcMode);
    case ENC_RC_MODE_FIXQP:
      strcpy(enctype_rcmode, "H265_FIXQP");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d}}",
        MG_ESC("rc"), 0, MG_ESC("attrs"),
        MG_ESC("channel"), channel,
        MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
        MG_ESC("IQp"), rcmode.attrH265FixQp.IQp,
        MG_ESC("PQp"), rcmode.attrH265FixQp.PQp,
        MG_ESC("BQp"), rcmode.attrH265FixQp.BQp,
        MG_ESC("blkQpEn"), rcmode.attrH265FixQp.blkQpEn
      );
      break;
    case ENC_RC_MODE_CBR:
      strcpy(enctype_rcmode, "H265_CBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
        MG_ESC("rc"), 0, MG_ESC("attrs"),
        MG_ESC("channel"), channel,
        MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
        MG_ESC("maxQp"), rcmode.attrH265Cbr.maxQp,
        MG_ESC("minQp"), rcmode.attrH265Cbr.minQp,
        MG_ESC("blkQpEn"), rcmode.attrH265Cbr.blkQpEn,
        MG_ESC("initialQp"), rcmode.attrH265Cbr.initialQp,
        MG_ESC("maxIQp"), rcmode.attrH265Cbr.maxIQp,
        MG_ESC("minIQp"), rcmode.attrH265Cbr.minIQp,
        MG_ESC("outBitRate"), rcmode.attrH265Cbr.outBitRate,
        MG_ESC("iBiasLvl"), rcmode.attrH265Cbr.iBiasLvl,
        MG_ESC("IPfrmQPDelta"), rcmode.attrH265Cbr.IPfrmQPDelta,
        MG_ESC("PPfrmQPDelta"), rcmode.attrH265Cbr.PPfrmQPDelta,
        MG_ESC("staticTime"), rcmode.attrH265Cbr.staticTime,
        MG_ESC("flucLvl"), rcmode.attrH265Cbr.flucLvl,
        MG_ESC("qualityLvl"), rcmode.attrH265Cbr.qualityLvl,
        MG_ESC("maxIprop"), rcmode.attrH265Cbr.maxIprop,
        MG_ESC("minIprop"), rcmode.attrH265Cbr.minIprop,
        MG_ESC("maxIPictureSize"), rcmode.attrH265Cbr.maxIPictureSize,
        MG_ESC("maxPPictureSize"), rcmode.attrH265Cbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_VBR:
      strcpy(enctype_rcmode, "H265_VBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH265Vbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH265Vbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH265Vbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH265Vbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH265Vbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH265Vbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH265Vbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH265Vbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH265Vbr.changePos,
      MG_ESC("staticTime"), rcmode.attrH265Vbr.staticTime,
      MG_ESC("qualityLvl"), rcmode.attrH265Vbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH265Vbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH265Vbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH265Vbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH265Vbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_SMART:
      strcpy(enctype_rcmode, "H265_SMART");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH265Smart.maxQp,
      MG_ESC("minQp"), rcmode.attrH265Smart.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH265Smart.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH265Smart.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH265Smart.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH265Smart.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH265Smart.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH265Smart.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH265Smart.changePos,
      MG_ESC("staticTime"), rcmode.attrH265Smart.staticTime,
      MG_ESC("qualityLvl"), rcmode.attrH265Smart.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH265Smart.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH265Smart.minIprop,

      MG_ESC("minStillRate"), rcmode.attrH265Smart.minStillRate,
      MG_ESC("maxStillQp"), rcmode.attrH265Smart.maxStillQp,
      MG_ESC("superSmartEn"), rcmode.attrH265Smart.superSmartEn,
      MG_ESC("supSmtStillLvl"), rcmode.attrH265Smart.supSmtStillLvl,
      MG_ESC("supSmtStillRateLvl"), rcmode.attrH265Smart.supSmtStillRateLvl,
      MG_ESC("maxSupSmtStillRate"), rcmode.attrH265Smart.maxSupSmtStillRate,

      MG_ESC("maxIPictureSize"), rcmode.attrH265Smart.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH265Smart.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_CVBR:
      strcpy(enctype_rcmode, "H265_CVBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH265CVbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH265CVbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH265CVbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH265CVbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH265CVbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH265CVbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH265CVbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH265CVbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH265CVbr.changePos,

      MG_ESC("longMaxBitRate"), rcmode.attrH265CVbr.longMaxBitRate,
      MG_ESC("longMinBitRate"), rcmode.attrH265CVbr.longMinBitRate,
      MG_ESC("shortStatTime"), rcmode.attrH265CVbr.shortStatTime,
      MG_ESC("longStatTime"), rcmode.attrH265CVbr.longStatTime,
      MG_ESC("extraBitRate"), rcmode.attrH265CVbr.extraBitRate,

      MG_ESC("qualityLvl"), rcmode.attrH265CVbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH265CVbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH265CVbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH265CVbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH265CVbr.maxPPictureSize
      );
      break;
    case ENC_RC_MODE_AVBR:
      strcpy(enctype_rcmode, "H265_AVBR");
      mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"),
      MG_ESC("channel"), channel,
      MG_ESC("enctype_rcmode"),MG_ESC(enctype_rcmode),
      MG_ESC("maxQp"), rcmode.attrH265AVbr.maxQp,
      MG_ESC("minQp"), rcmode.attrH265AVbr.minQp,
      MG_ESC("blkQpEn"), rcmode.attrH265AVbr.blkQpEn,
      MG_ESC("initialQp"), rcmode.attrH265AVbr.initialQp,
      MG_ESC("maxIQp"), rcmode.attrH265AVbr.maxIQp,
      MG_ESC("minIQp"), rcmode.attrH265AVbr.minIQp,
      MG_ESC("maxBitRate"), rcmode.attrH265AVbr.maxBitRate,
      MG_ESC("iBiasLvl"), rcmode.attrH265AVbr.iBiasLvl,
      MG_ESC("changePos"), rcmode.attrH265AVbr.changePos,

      MG_ESC("staticTime"), rcmode.attrH265AVbr.staticTime,
      MG_ESC("minStillRate"), rcmode.attrH265AVbr.minStillRate,
      MG_ESC("maxStillQp"), rcmode.attrH265AVbr.maxStillQp,

      MG_ESC("qualityLvl"), rcmode.attrH265AVbr.qualityLvl,
      MG_ESC("maxIprop"), rcmode.attrH265AVbr.maxIprop,
      MG_ESC("minIprop"), rcmode.attrH265AVbr.minIprop,
      MG_ESC("maxIPictureSize"), rcmode.attrH265AVbr.maxIPictureSize,
      MG_ESC("maxPPictureSize"), rcmode.attrH265AVbr.maxPPictureSize
      );
      break;
    default:
      strcpy(enctype_rcmode, "H265_UNKNOWN");
      break;
    }
  }
  //mg_rpc_ok(r, "{\"rc\":0, \"msg\":\"call success\", \"data\":{\"rcMode\":\"%s\"}}", enctype_rcmode);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}
void RPC_IMP_ISP_Tuning_SetBrightness(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  unsigned char brightness = 0;
  unsigned char bcshhue=0;
  unsigned char saturation = 0;
  unsigned char sharpness = 0;
  unsigned char contrast = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  GET_ATTR_INT(brightness, brightness)
  GET_ATTR_INT(bcshhue, bcshhue)
  GET_ATTR_INT(saturation, saturation)
  GET_ATTR_INT(sharpness, sharpness)
  GET_ATTR_INT(contrast, contrast)

  printf("=======================================\n");
  printf("channel = %d\n", channel);
  printf("brightness = %d\n", brightness);
  printf("bcshhue = %d\n", bcshhue);
  printf("saturation = %d\n", saturation);
  printf("sharpness = %d\n", sharpness);
  printf("contrast = %d\n", contrast);

  ret = IMP_ISP_Tuning_SetBrightness(channel, &brightness);
  if (ret < 0) {
    printf("IMP_ISP_Tuning_SetBrightness failed\n");
    goto error;
  }
  ret = IMP_ISP_Tuning_SetBcshHue(channel, &bcshhue);
  if (ret < 0) {
    printf("IMP_ISP_Tuning_SetBcshHue failed\n");
    goto error;
  }
  ret = IMP_ISP_Tuning_SetSaturation(channel, &saturation);
  if (ret < 0) {
    printf("IMP_ISP_Tuning_SetSaturation failed\n");
    goto error;
  }
  ret = IMP_ISP_Tuning_SetSharpness(channel, &sharpness);
  if (ret < 0) {
    printf("IMP_ISP_Tuning_SetSharpness failed\n");
    goto error;
  }
  ret = IMP_ISP_Tuning_SetContrast(channel, &contrast);
  if (ret < 0) {
    printf("IMP_ISP_Tuning_SetContrast failed\n");
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_Tuning_GetBrightness(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  unsigned char brightness = 0;
  unsigned char bcshhue=0;
  unsigned char saturation = 0;
  unsigned char sharpness = 0;
  unsigned char contrast = 0;
 printf("=======================================\n");
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetBrightness(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetBrightness(channel, &brightness);
  if (ret < 0) {
    goto error;
  }
  ret = IMP_ISP_Tuning_GetBcshHue(channel, &bcshhue);
  if (ret < 0) {
    goto error;
  }
  ret = IMP_ISP_Tuning_GetSaturation(channel, &saturation);
  if (ret < 0) {
    goto error;
  }
  ret = IMP_ISP_Tuning_GetSharpness(channel, &sharpness);
  if (ret < 0) {
    goto error;
  }
  ret = IMP_ISP_Tuning_GetContrast(channel, &contrast);
  if (ret < 0) {
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("brightness = %d\n", brightness);
  printf("bcshhue = %d\n", bcshhue);
  printf("saturation = %d\n", saturation);
  printf("sharpness = %d\n", sharpness);
  printf("contrast = %d\n", contrast);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("brightness"), brightness,
  MG_ESC("bcshhue"), bcshhue,
  MG_ESC("saturation"), saturation,
  MG_ESC("sharpness"), sharpness,
  MG_ESC("contrast"), contrast);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetISPRunningMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  int autoir = -1;
  IMPISPRunningMode mode=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  GET_ATTR_INT(mode, daynightmode)

  autoir = mg_json_get_long(r->frame, "$.params.attrs.autoir", -1);
  if (autoir >= 0) {
    g_autoir_enable = autoir;
  }


  printf("=======================================\n");
  printf("channel = %d\n", channel);
  printf("daynightmode = %d\n", mode);


  ret = IMP_ISP_Tuning_SetISPRunningMode(channel,&mode);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetISPRunningMode error !\n");
    goto error;
  }

  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_Tuning_GetISPRunningMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPRunningMode mode=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetISPRunningMode(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetISPRunningMode(channel,&mode);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMPISP_RUNNING_MODE_DAY error !\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("mode = %d\n", mode);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("daynightmode"), mode,
  MG_ESC("autoir"), g_autoir_enable);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetSensorFPS(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPSensorFps Fps={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  Fps.num = mg_json_get_long(r->frame, "$.params.attrs.sensorfps", -1);

  printf("=======================================\n");
  printf("channel = %d\n", channel);
  printf("fps = %d\n", Fps.num);

  Fps.den=1;
  ret = IMP_ISP_Tuning_SetSensorFPS(channel, &Fps);
  if (ret < 0){
    IMP_LOG_ERR(TAG, "failed to set sensor fps,%d\n",Fps.num);
    goto error;
  }
  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_Tuning_GetSensorFPS(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPSensorFps Fps={0};

  //MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetSensorFPS(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetSensorFPS(channel, &Fps);
  if (ret < 0){
      IMP_LOG_ERR(TAG, "failed to get sensor fps\n");
      goto error;
  }

  //printf(" channel= %d\n", channel);
  //printf("fps = %d\n", Fps.num);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("sensorfps"), Fps.num/Fps.den);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetHVFLIP(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPHVFLIPAttr attrH={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attrH.sensor_mode = mg_json_get_long(r->frame, "$.params.attrs.sensor_mode", -1);
  attrH.isp_mode[0] = mg_json_get_long(r->frame, "$.params.attrs.isp_mode", -1);
  if((attrH.sensor_mode & attrH.isp_mode[0]) && attrH.sensor_mode!=0 && attrH.isp_mode[0]!=0) // 不能同时镜像 同时翻转
  {
    printf("IMP_ISP_Tuning_SetHVFLIP set failed attrH.sensor_mode=%d attrH.isp_mode[0]=%d\n",attrH.sensor_mode,attrH.isp_mode[0]);
    goto error;
  }

  printf("=======================================\n");
  printf(" channel= %d\n", channel);
  printf("sensor_mode = %d\n", attrH.sensor_mode);
  printf("isp_mode = %d\n", attrH.isp_mode[0]);

  ret=IMP_ISP_Tuning_SetHVFLIP(channel,&attrH);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetHVFLIP set failed attrH.sensor_mode=%d attrH.isp_mode[0]=%d\n",attrH.sensor_mode,attrH.isp_mode[0]);
      goto error;
  }
  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_Tuning_GetHVFLIP(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPHVFLIPAttr attrH={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetHVFLIP(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }


  ret=IMP_ISP_Tuning_GetHVFLIP(channel,&attrH);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetHVFLIP set failed attrH.sensor_mode=%d attrH.isp_mode[0]=%d\n",attrH.sensor_mode,attrH.isp_mode[0]);
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("sensor_mode = %d\n", attrH.sensor_mode);
  printf("isp_mode = %d\n", attrH.isp_mode[0]);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("sensor_mode"), attrH.sensor_mode,
  MG_ESC("isp_mode"), attrH.isp_mode[0]);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SwitchBin(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPBinAttr attr={0};
  char *bin_name = NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "GET") == 0 )
  {
    mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
    MG_ESC("rc"), 0, MG_ESC("attrs"),
    MG_ESC("channel"), channel);
    free(op);
    return;
  }
  if (strcmp(op, "SET") != 0 || channel < 0)
  {
    goto error;
  }
  bin_name=mg_json_get_str(r->frame, "$.params.attrs.bin_name");
  if(bin_name == NULL)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SwitchBin bin_name is NULL !\n");
    goto error;
  }
  strcpy(attr.bname, bin_name);
  attr.mode = mg_json_get_long(r->frame, "$.params.attrs.bin_mode", -1);

  printf(" channel= %d\n", channel);
  printf("bin_mode = %d\n", attr.mode);
  printf("bin_name = %s\n", attr.bname);
  attr.enable = IMPISP_TUNING_OPS_MODE_ENABLE;
  ret = IMP_ISP_Tuning_SwitchBin(channel, &attr);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SwitchBin day error !\n");
    goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAEFlickerFlag(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFlickerFlag attrflag={0};
  IMPISPAntiflickerAttr attrFcheck={0};
  int freq =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attrflag.flag = mg_json_get_long(r->frame, "$.params.attrs.flicker_flag", -1);
  attrFcheck.mode = mg_json_get_long(r->frame, "$.params.attrs.flicker_mode", -1);
  attrFcheck.freq = mg_json_get_long(r->frame, "$.params.attrs.flicker_freq", -1);

  //if(freq == 0) attrFcheck.freq=50;
  //else if(freq == 1) attrFcheck.freq=60;

  printf(" channel= %d\n", channel);
  printf("flicker_flag = %d\n", attrflag.flag);
  printf("flicker_mode = %d\n", attrFcheck.mode);
  printf("flicker_freq = %d\n", attrFcheck.freq);

  ret = IMP_ISP_Tuning_GetAEFlickerFlag(channel,&attrflag);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAEFlickerFlag=%d\n",attrflag.flag);
      goto error;
  }

  //if(attrflag.flag)
  {
    ret=IMP_ISP_Tuning_SetAntiFlickerAttr(channel,&attrFcheck);
    if (ret < 0)
    {
        IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAntiFlickerAttr set failed value=%d\n",attrFcheck.mode);
        goto error;
    }
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAEFlickerFlag(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFlickerFlag attrflag={0};
  IMPISPAntiflickerAttr attrFcheck={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAEFlickerFlag(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAEFlickerFlag(channel,&attrflag);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAEFlickerFlag=%d\n",attrflag.flag);
      goto error;
  }

  //if(attrflag.flag)
  {
    ret=IMP_ISP_Tuning_GetAntiFlickerAttr(channel,&attrFcheck);
    if (ret < 0)
    {
        IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAntiFlickerAttr set failed value=%d\n",attrFcheck.mode);
        goto error;
    }
  }


  printf(" channel= %d\n", channel);
  printf("attrflag.flag = %d\n", attrflag.flag);
  printf("attrFcheck.mode = %d\n", attrFcheck.mode);
  printf("attrFcheck.freq = %d\n", attrFcheck.freq);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("flicker_flag"), attrflag.flag,
  MG_ESC("flicker_mode"), attrFcheck.mode,
  MG_ESC("flicker_freq"), attrFcheck.freq);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAutoZoom(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAutoZoom autozoom={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  autozoom.zoom_left[0] = mg_json_get_long(r->frame, "$.params.attrs.left", -1);
  autozoom.zoom_top[0]  = mg_json_get_long(r->frame, "$.params.attrs.top", -1);
  autozoom.zoom_width[0] = mg_json_get_long(r->frame, "$.params.attrs.width", -1);
  autozoom.zoom_height[0] = mg_json_get_long(r->frame, "$.params.attrs.height", -1);


  printf(" channel= %d\n", channel);
  printf("left = %d\n", autozoom.zoom_left[0]);
  printf("top = %d\n", autozoom.zoom_top[0]);
  printf("width = %d\n", autozoom.zoom_width[0]);
  printf("height = %d\n", autozoom.zoom_height[0]);

  autozoom.zoom_chx_en[0] = 1;
  autozoom.zoom_width[0] = autozoom.zoom_width[0] & (~1); //2对齐
  autozoom.zoom_height[0] = autozoom.zoom_height[0] & (~1);

  ret = IMP_ISP_Tuning_SetAutoZoom(channel, &autozoom);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAutoZoom");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAutoZoom(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAutoZoom autozoom={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAutoZoom(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAutoZoom(channel,&autozoom);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAutoZoom failed\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("left = %d\n", autozoom.zoom_left[0]);
  printf("top = %d\n", autozoom.zoom_top[0]);
  printf("width = %d\n", autozoom.zoom_width[0]);
  printf("height = %d\n", autozoom.zoom_height[0]);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("left"), autozoom.zoom_left[0],
  MG_ESC("top"), autozoom.zoom_top[0],
  MG_ESC("width"),autozoom.zoom_width[0],
  MG_ESC("height"), autozoom.zoom_height[0]);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetModuleControl(struct mg_rpc_req *ri)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPModuleCtl ctl={0};

  MG_INFO(("RPC request: %.*s", (int) ri->frame.len, ri->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(ri->frame, "$.params.op");
  channel = mg_json_get_long(ri->frame, "$.params.attrs.channel", -1);

  unsigned  value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.dpc", -1);
  if (value != -1) ctl.bitBypassDPC = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.gib", -1);
  if (value != -1) ctl.bitBypassGIB = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.lsc", -1);
  if (value != -1) ctl.bitBypassLSC = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.awbg", -1);
  if (value != -1) ctl.bitBypassAWBG = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.tmo", -1);
  if (value != -1) ctl.bitBypassTMO = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.dmsc", -1);
  if (value != -1) ctl.bitBypassDMSC = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.ccm", -1);
  if (value != -1) ctl.bitBypassCCM = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.gamma", -1);
  if (value != -1) ctl.bitBypassGAMMA = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.defog", -1);
  if (value != -1) ctl.bitBypassDEFOG = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.csc", -1);
  if (value != -1) ctl.bitBypassCSC = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.lce", -1);
  if (value != -1) ctl.bitBypassLCE = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.mdns", -1);
  if (value != -1) ctl.bitBypassMDNS = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.ydns", -1);
  if (value != -1) ctl.bitBypassYDNS = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.bcsh", -1);
  if (value != -1) ctl.bitBypassBCSH = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.clm", -1);
  if (value != -1) ctl.bitBypassCLM = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.ysp", -1);
  if (value != -1) ctl.bitBypassYSP = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.sdns", -1);
  if (value != -1) ctl.bitBypassSDNS = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.cdns", -1);
  if (value != -1) ctl.bitBypassCDNS = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.csccr", -1);
  if (value != -1) ctl.bitBypassCSCCR = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.rdns", -1);
  if (value != -1) ctl.bitBypassRDNS = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.decmp", -1);
  if (value != -1) ctl.bitBypassDECMP = value;

  value = mg_json_get_long(ri->frame, "$.params.attrs.wdr", -1);
  if (value != -1) ctl.bitBypassWDR = value;

  printf("module conctrol:0x%x\n", ctl.key);
    // 打印所有控制位状态
  printf("ISP模块控制位状态:\n");
  printf("DPC       = %d\n", ctl.bitBypassDPC);
  printf("GIB       = %d\n", ctl.bitBypassGIB);
  printf("LSC       = %d\n", ctl.bitBypassLSC);
  printf("AWBG      = %d\n", ctl.bitBypassAWBG);
  printf("TMO       = %d\n", ctl.bitBypassTMO);
  printf("DMSC      = %d\n", ctl.bitBypassDMSC);
  printf("CCM       = %d\n", ctl.bitBypassCCM);
  printf("GAMMA     = %d\n", ctl.bitBypassGAMMA);
  printf("DEFOG     = %d\n", ctl.bitBypassDEFOG);
  printf("CSC       = %d\n", ctl.bitBypassCSC);
  printf("LCE       = %d\n", ctl.bitBypassLCE);
  printf("MDNS      = %d\n", ctl.bitBypassMDNS);
  printf("YDNS      = %d\n", ctl.bitBypassYDNS);
  printf("BCSH      = %d\n", ctl.bitBypassBCSH);
  printf("CLM       = %d\n", ctl.bitBypassCLM);
  printf("YSP       = %d\n", ctl.bitBypassYSP);
  printf("SDNS      = %d\n", ctl.bitBypassSDNS);
  printf("CDNS      = %d\n", ctl.bitBypassCDNS);
  printf("CSCCR     = %d\n", ctl.bitBypassCSCCR);
  printf("RDNS      = %d\n", ctl.bitBypassRDNS);
  printf("DECMP     = %d\n", ctl.bitBypassDECMP);
  printf("WDR       = %d\n", ctl.bitBypassWDR);


  ret = IMP_ISP_Tuning_SetModuleControl(channel, &ctl);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeOnlyReadAttr error !\n");
      goto error;
  }


mg_rpc_ok(ri, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(ri, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_GetModuleControl(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPModuleCtl ctl={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetModuleControl(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetModuleControl(channel, &ctl);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeOnlyReadAttr error !\n");
      goto error;
  }

  printf("module conctrol:0x%x\n", ctl.key);
    // 打印所有控制位状态
  printf("ISP模块控制位状态:\n");
  printf("DPC       = %d\n", ctl.bitBypassDPC);
  printf("GIB       = %d\n", ctl.bitBypassGIB);
  printf("LSC       = %d\n", ctl.bitBypassLSC);
  printf("AWBG      = %d\n", ctl.bitBypassAWBG);
  printf("TMO       = %d\n", ctl.bitBypassTMO);
  printf("DMSC      = %d\n", ctl.bitBypassDMSC);
  printf("CCM       = %d\n", ctl.bitBypassCCM);
  printf("GAMMA     = %d\n", ctl.bitBypassGAMMA);
  printf("DEFOG     = %d\n", ctl.bitBypassDEFOG);
  printf("CSC       = %d\n", ctl.bitBypassCSC);
  printf("LCE       = %d\n", ctl.bitBypassLCE);
  printf("MDNS      = %d\n", ctl.bitBypassMDNS);
  printf("YDNS      = %d\n", ctl.bitBypassYDNS);
  printf("BCSH      = %d\n", ctl.bitBypassBCSH);
  printf("CLM       = %d\n", ctl.bitBypassCLM);
  printf("YSP       = %d\n", ctl.bitBypassYSP);
  printf("SDNS      = %d\n", ctl.bitBypassSDNS);
  printf("CDNS      = %d\n", ctl.bitBypassCDNS);
  printf("CSCCR     = %d\n", ctl.bitBypassCSCCR);
  printf("RDNS      = %d\n", ctl.bitBypassRDNS);
  printf("DECMP     = %d\n", ctl.bitBypassDECMP);
  printf("RSV0      = %d\n", ctl.bitRsv0);
  printf("WDR       = %d\n", ctl.bitBypassWDR);

    // 打印控制字的十六进制值
  printf("\n控制字整体值: 0x%08X\n", ctl.key);

 mg_rpc_ok(r,
        "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,"
        "%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
        MG_ESC("rc"), 0,
        MG_ESC("attrs"),
        MG_ESC("channel"), channel,
        MG_ESC("dpc"), ctl.bitBypassDPC,
        MG_ESC("gib"), ctl.bitBypassGIB,
        MG_ESC("lsc"), ctl.bitBypassLSC,
        MG_ESC("awbg"), ctl.bitBypassAWBG,
        MG_ESC("tmo"), ctl.bitBypassTMO,
        MG_ESC("dmsc"), ctl.bitBypassDMSC,
        MG_ESC("ccm"), ctl.bitBypassCCM,
        MG_ESC("gamma"), ctl.bitBypassGAMMA,
        MG_ESC("defog"), ctl.bitBypassDEFOG,
        MG_ESC("csc"), ctl.bitBypassCSC,
        MG_ESC("lce"), ctl.bitBypassLCE,
        MG_ESC("mdns"), ctl.bitBypassMDNS,
        MG_ESC("ydns"), ctl.bitBypassYDNS,
        MG_ESC("bcsh"), ctl.bitBypassBCSH,
        MG_ESC("clm"), ctl.bitBypassCLM,
        MG_ESC("ysp"), ctl.bitBypassYSP,
        MG_ESC("sdns"), ctl.bitBypassSDNS,
        MG_ESC("cdns"), ctl.bitBypassCDNS,
        MG_ESC("csccr"), ctl.bitBypassCSCCR,
        MG_ESC("rdns"), ctl.bitBypassRDNS,
        MG_ESC("decmp"), ctl.bitBypassDECMP,
        MG_ESC("wdr"), ctl.bitBypassWDR
    );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetModule_Ratio(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPModuleRatioAttr ratio={0};

  //先get原来的值
  ret = IMP_ISP_Tuning_GetModule_Ratio(channel, &ratio);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModule_Ratio error !\n");
      goto error;
  }


  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  int seq = mg_json_get_long(r->frame, "$.params.attrs.seq", -1);
  ratio.ratio_attr[seq].ratio  = mg_json_get_long(r->frame, "$.params.attrs.ratio", -1);


  printf(" channel= %d\n", channel);
  printf("seq = %d\n", seq);
  printf("ratio = %d\n",ratio.ratio_attr[seq].ratio);



  ratio.ratio_attr[seq].en = IMPISP_TUNING_OPS_MODE_ENABLE;
  ret = IMP_ISP_Tuning_SetModule_Ratio(channel, &ratio);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetModule_Ratio");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetModule_Ratio(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPModuleRatioAttr ratio={0};
  int seq=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  seq = mg_json_get_long(r->frame, "$.params.attrs.seq", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetModule_Ratio(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetModule_Ratio(channel, &ratio);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetModule_Ratio error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("seq = %d\n", seq);
  printf("ratio = %d\n", ratio.ratio_attr[seq].ratio);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("seq"), seq,
  MG_ESC("ratio"), ratio.ratio_attr[seq].ratio);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetWdrOutputMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWdrOutputMode wdrmode={0};
  IMPISPTuningOpsMode enable={0};


  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  wdrmode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);

  ret = IMP_ISP_WDR_ENABLE_GET(channel, &enable);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetWdrOutputMode error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("wdr enable = %d\n", enable);
  printf("wdr mode = %d\n", wdrmode);

  if (enable == 1)
  {
    ret = IMP_ISP_Tuning_SetWdrOutputMode(channel, &wdrmode);
    if(ret < 0)
    {
        IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetWdrOutputMode error !\n");
        goto error;
    }
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetWdrOutputMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWdrOutputMode wdrmode={0};
  IMPISPTuningOpsMode enable={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetWdrOutputMode(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_WDR_ENABLE_GET(channel, &enable);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetWdrOutputMode error !\n");
      goto error;
  }

  ret = IMP_ISP_Tuning_GetWdrOutputMode(channel, &wdrmode);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetWdrOutputMode error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("wdr enable = %d\n", enable);
  printf("wdr mode = %d\n", wdrmode);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("wdr_enable"), enable,
  MG_ESC("mode"), wdrmode);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_SetFrameDrop(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFrameDropAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  attr.fdrop[0].enable = mg_json_get_long(r->frame, "$.params.attrs.channel1_enable", -1);
  attr.fdrop[0].lsize = mg_json_get_long(r->frame, "$.params.attrs.channel1_size", -1);
  attr.fdrop[0].fmark = mg_json_get_long(r->frame, "$.params.attrs.channel1_mark", -1);
  attr.fdrop[1].enable = mg_json_get_long(r->frame, "$.params.attrs.channel2_enable", -1);
  attr.fdrop[1].lsize = mg_json_get_long(r->frame, "$.params.attrs.channel2_size", -1);
  attr.fdrop[1].fmark = mg_json_get_long(r->frame, "$.params.attrs.channel2_mark", -1);
  attr.fdrop[2].enable = mg_json_get_long(r->frame, "$.params.attrs.channel3_enable", -1);
  attr.fdrop[2].lsize = mg_json_get_long(r->frame, "$.params.attrs.channel3_size", -1);
  attr.fdrop[2].fmark = mg_json_get_long(r->frame, "$.params.attrs.channel3_mark", -1);

  printf(" channel= %d\n", channel);
  printf("attr.fdrop[0].enable = %d\n", attr.fdrop[0].enable);
  printf("attr.fdrop[0].lsize = %d\n", attr.fdrop[0].lsize);
  printf("attr.fdrop[0].fmark = %d\n", attr.fdrop[0].fmark);
  printf("attr.fdrop[1].enable = %d\n", attr.fdrop[1].enable);
  printf("attr.fdrop[1].lsize = %d\n", attr.fdrop[1].lsize);
  printf("attr.fdrop[1].fmark = %d\n", attr.fdrop[1].fmark);
  printf("attr.fdrop[2].enable = %d\n", attr.fdrop[2].enable);
  printf("attr.fdrop[2].lsize = %d\n", attr.fdrop[2].lsize);
  printf("attr.fdrop[2].fmark = %d\n", attr.fdrop[2].fmark);

  ret = IMP_ISP_SetFrameDrop(channel,&attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_GetFrameDrop failed\n");
    goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}
void RPC_IMP_ISP_GetFrameDrop(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFrameDropAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_SetFrameDrop(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_GetFrameDrop(channel,&attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_GetFrameDrop failed\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("attr.fdrop[0].enable = %u\n", attr.fdrop[0].enable);
  printf("attr.fdrop[0].lsize = %u\n", attr.fdrop[0].lsize);
  printf("attr.fdrop[0].fmark = %u\n", attr.fdrop[0].fmark);
  printf("attr.fdrop[1].enable = %u\n", attr.fdrop[1].enable);
  printf("attr.fdrop[1].lsize = %u\n", attr.fdrop[1].lsize);
  printf("attr.fdrop[1].fmark = %u\n", attr.fdrop[1].fmark);
  printf("attr.fdrop[2].enable = %u\n", attr.fdrop[2].enable);
  printf("attr.fdrop[2].lsize = %u\n", attr.fdrop[2].lsize);
  printf("attr.fdrop[2].fmark = %u\n", attr.fdrop[2].fmark);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("channel1_enable"), attr.fdrop[0].enable,
  MG_ESC("channel1_size"), attr.fdrop[0].lsize,
  MG_ESC("channel1_mark"), attr.fdrop[0].fmark,
  MG_ESC("channel2_enable"), attr.fdrop[1].enable,
  MG_ESC("channel2_size"), attr.fdrop[1].lsize,
  MG_ESC("channel2_mark"), attr.fdrop[1].fmark,
  MG_ESC("channel3_enable"), attr.fdrop[2].enable,
  MG_ESC("channel3_size"), attr.fdrop[2].lsize,
  MG_ESC("channel3_mark"), attr.fdrop[2].fmark);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAeExprInfo(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAEExprInfo info={0};
  int ismanual =0;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  // 从JSON请求中解析并设置AE配置参数
  info.AeIntegrationTime = mg_json_get_long(r->frame, "$.params.attrs.AeIntegrationTime", -1);
  info.AeAGain = mg_json_get_long(r->frame, "$.params.attrs.AeAGain", -1);
  info.AeDGain = mg_json_get_long(r->frame, "$.params.attrs.AeDGain", -1);
  info.AeIspDGain = mg_json_get_long(r->frame, "$.params.attrs.AeIspDGain", -1);
  info.AeMinIntegrationTime = mg_json_get_long(r->frame, "$.params.attrs.AeMinIntegrationTime", -1);
  info.AeMinAGain = mg_json_get_long(r->frame, "$.params.attrs.AeMinAGain", -1);
  info.AeMinDgain = mg_json_get_long(r->frame, "$.params.attrs.AeMinDgain", -1);
  info.AeMinIspDGain = mg_json_get_long(r->frame, "$.params.attrs.AeMinIspDGain", -1);
  info.AeMaxIntegrationTime = mg_json_get_long(r->frame, "$.params.attrs.AeMaxIntegrationTime", -1);
  info.AeMaxAGain = mg_json_get_long(r->frame, "$.params.attrs.AeMaxAGain", -1);
  info.AeMaxDgain = mg_json_get_long(r->frame, "$.params.attrs.AeMaxDgain", -1);
  info.AeMaxIspDGain = mg_json_get_long(r->frame, "$.params.attrs.AeMaxIspDGain", -1);
  info.AeIntegrationTimeUnit = mg_json_get_long(r->frame, "$.params.attrs.AeIntegrationTimeUnit", -1);
  ismanual = mg_json_get_long(r->frame, "$.params.attrs.ismanual", -1);


  printf(" channel= %d\n", channel);
  printf(" ismanual: %d\n", ismanual);
  printf("AeIntegrationTimeUnit: %u\n", info.AeIntegrationTimeUnit);
  printf("AeIntegrationTime: %u\n", info.AeIntegrationTime);
  printf("AeAGain: %u\n", info.AeAGain);
  printf("AeDGain: %u\n", info.AeDGain);
  printf("AeIspDGain: %u\n", info.AeIspDGain);
  printf("AeMinIntegrationTime: %u\n", info.AeMinIntegrationTime);
  printf("AeMinAGain: %u\n", info.AeMinAGain);
  printf("AeMinDgain: %u\n", info.AeMinDgain);
  printf("AeMinIspDGain: %u\n", info.AeMinIspDGain);
  printf("AeMaxIntegrationTime: %u\n", info.AeMaxIntegrationTime);
  printf("AeMaxAGain: %u\n", info.AeMaxAGain);
  printf("AeMaxDgain: %u\n", info.AeMaxDgain);
  printf("AeMaxIspDGain: %u\n", info.AeMaxIspDGain);

  // 既然通过web设置参数，那么就只能手动设置
  if(ismanual)
  {
    info.AeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeAGainManualMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeDGainManualMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeIspDGainManualMode = IMPISP_TUNING_OPS_TYPE_MANUAL;

    info.AeMinIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMinAGainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMinDgainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMinIspDGainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;

    info.AeMaxIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMaxAGainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMaxDgainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
    info.AeMaxIspDGainMode = IMPISP_TUNING_OPS_TYPE_MANUAL;
  }
  else
  {
    info.AeMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeAGainManualMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeDGainManualMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeIspDGainManualMode = IMPISP_TUNING_OPS_TYPE_AUTO;

    info.AeMinIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMinAGainMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMinDgainMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMinIspDGainMode = IMPISP_TUNING_OPS_TYPE_AUTO;

    info.AeMaxIntegrationTimeMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMaxAGainMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMaxDgainMode = IMPISP_TUNING_OPS_TYPE_AUTO;
    info.AeMaxIspDGainMode = IMPISP_TUNING_OPS_TYPE_AUTO;

  }
  ret = IMP_ISP_Tuning_SetAeExprInfo(channel, &info);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeExprInfo error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}
void RPC_IMP_ISP_Tuning_GetAeExprInfo(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAEExprInfo info={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeExprInfo(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeExprInfo(channel,&info);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG,"IMP_ISP_Tuning_GetAeExprInfo !\n");
      goto error;
  }


  printf(" channel= %d\n", channel);
  printf("AeMode: %u\n", info.AeMode);
  printf("AeIntegrationTimeUnit: %u\n", info.AeIntegrationTimeUnit);
  printf("AeIntegrationTime: %u\n", info.AeIntegrationTime);
  printf("AeAGain: %u\n", info.AeAGain);
  printf("AeDGain: %u\n", info.AeDGain);
  printf("AeIspDGain: %u\n", info.AeIspDGain);
  printf("AeMinIntegrationTime: %u\n", info.AeMinIntegrationTime);
  printf("AeMinAGain: %u\n", info.AeMinAGain);
  printf("AeMinDgain: %u\n", info.AeMinDgain);
  printf("AeMinIspDGain: %u\n", info.AeMinIspDGain);
  printf("AeMaxIntegrationTime: %u\n", info.AeMaxIntegrationTime);
  printf("AeMaxAGain: %u\n", info.AeMaxAGain);
  printf("AeMaxDgain: %u\n", info.AeMaxDgain);
  printf("AeMaxIspDGain: %u\n", info.AeMaxIspDGain);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0,
  MG_ESC("attrs"),
  MG_ESC("ismanual"), info.AeMode,
  MG_ESC("AeIntegrationTimeUnit"), info.AeIntegrationTimeUnit,
  MG_ESC("AeIntegrationTime"), info.AeIntegrationTime,
  MG_ESC("AeAGain"), info.AeAGain,
  MG_ESC("AeDGain"), info.AeDGain,
  MG_ESC("AeIspDGain"), info.AeIspDGain,
  MG_ESC("AeMinIntegrationTime"), info.AeMinIntegrationTime,
  MG_ESC("AeMinAGain"), info.AeMinAGain,
  MG_ESC("AeMinDgain"), info.AeMinDgain,
  MG_ESC("AeMinIspDGain"), info.AeMinIspDGain,
  MG_ESC("AeMaxIntegrationTime"), info.AeMaxIntegrationTime,
  MG_ESC("AeMaxAGain"), info.AeMaxAGain,
  MG_ESC("AeMaxDgain"), info.AeMaxDgain,
  MG_ESC("AeMaxIspDGain"), info.AeMaxIspDGain);


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


/**
 * 从逗号分隔的数字字符串解析gamma数组
 * 例如: "11,22,33,44,..."
 * @param str 输入的字符串
 * @param gamma 用于存储解析结果的uint16_t数组
 * @return 成功解析的元素数量，负数表示错误
 */
int parseshortTable(const char *str, uint16_t *gamma,int len) {
    if (str == NULL || gamma == NULL) return -1;

    char *dup = strdup(str);  // 复制字符串以便修改
    if (dup == NULL) return -1;

    char *token = strtok(dup, ",");
    int count = 0;

    while (token != NULL && count < len) {
        // 跳过空白字符
        char *start = token;
        while (*start == ' ' || *start == '\t') start++;

        // 转换为整数并检查范围
        char *endptr;
        long num = strtol(start, &endptr, 10);

        // 验证转换是否成功且无溢出
        if (start == endptr || *endptr != '\0' || num < 0 || num > UINT16_MAX) {
            free(dup);
            return -2;  // 解析错误或数值超出范围
        }

        gamma[count++] = (uint16_t)num;
        token = strtok(NULL, ",");
    }

    free(dup);
    return (count == len) ? 0 : -3;  // 0表示成功，-3表示元素数量不足
}

void RPC_IMP_ISP_Tuning_SetGammaAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPGammaAttr gamma_attr={0};
  char *gamma_table = NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  gamma_attr.Curve_type = mg_json_get_long(r->frame, "$.params.attrs.Curve_type", -1);
  gamma_table = mg_json_get_str(r->frame, "$.params.attrs.gamma_table");


  printf(" channel= %d\n", channel);
  printf("gamma_attr.Curve_type = %d\n", gamma_attr.Curve_type);
  printf("gamma_table = %s\n", gamma_table);

  if(gamma_attr.Curve_type ==IMP_ISP_GAMMA_CURVE_USER)
  {
     ret=parseshortTable(gamma_table, gamma_attr.gamma,129);
     if (ret != 0) {
          printf("parseshortTable error!\n");
          mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
          return;
     }
  }
  ret = IMP_ISP_Tuning_SetGammaAttr(channel,&gamma_attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetGammaAttr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


char* formatGammaArray(uint16_t* gamma, char* buffer, size_t bufferSize,int len) {
    if (gamma == NULL || buffer == NULL || bufferSize == 0) return NULL;

    char temp[16];  // 临时存储每个元素的字符串
    size_t offset = 0;
    int i;

    // 初始化缓冲区
    buffer[0] = '\0';

    // 添加数组开始标记
    if (offset + 2 < bufferSize) {
        strcpy(buffer, "[");
        offset = 1;
    } else {
        return NULL;
    }

    // 逐个添加数组元素
    for (i = 0; i < len; i++) {
        // 格式化当前元素
        snprintf(temp, sizeof(temp), "%d", gamma[i]);

        // 检查缓冲区是否有足够空间
        if (offset + strlen(temp) + (i < len - 1 ? 1 : 0) >= bufferSize) {
            // 空间不足时截断并添加省略标记
            if (offset + 4 < bufferSize) {
                strcpy(buffer + offset, "...]");
            }
            return buffer;
        }

        // 添加当前元素
        strcpy(buffer + offset, temp);
        offset += strlen(temp);

        // 添加分隔符，最后一个元素除外
        if (i < len - 1) {
            buffer[offset++] = ',';
        }
    }

    // 添加数组结束标记
    if (offset < bufferSize) {
        buffer[offset] = ']';
        buffer[offset + 1] = '\0';
    }

    return buffer;
}

void RPC_IMP_ISP_Tuning_GetGammaAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPGammaAttr gamma_attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetGammaAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetGammaAttr(channel,&gamma_attr);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetGammaAttr error !\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("gamma_attr.Curve_type = %d\n", gamma_attr.Curve_type);
  // 打印表头
  printf("===== Gamma数组值 (共%d个元素) =====\n", 129);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 129; i++) {
      printf("gamma[%3d] = %3d   ", i, gamma_attr.gamma[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 128) {
          printf("\n");
      }
  }


  // 创建足够大的缓冲区存储格式化后的数组
  char gammaStr[129 * 5]={0};  // 每个元素最多5个字符（如"255,"）

  // 格式化gamma数组为字符串
  if (formatGammaArray(gamma_attr.gamma, gammaStr, sizeof(gammaStr),129) == NULL) {
     goto error;
  }

  printf("gamma_table: %s\n",gammaStr);

  #if 1
  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%s}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("Curve_type"), gamma_attr.Curve_type,
  MG_ESC("gamma_table"), gammaStr);
 #endif
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

int parseu64Table(const char *str, uint64_t *gamma, int len) {
    if (str == NULL || gamma == NULL || len <= 0) return -1;

    char *dup = strdup(str);
    if (dup == NULL) return -1;

    char *token = strtok(dup, ",");
    int count = 0;

    while (token != NULL && count < len) {
        // 跳过前导空白
        char *start = token;
        while (*start == ' ' || *start == '\t') start++;

        // 解析无符号64位整数
        char *endptr;
        uint64_t num = strtoull(start, &endptr, 10);

        // 验证解析结果
        if (start == endptr || (*endptr != '\0' && *endptr != ',' && *endptr != '\r' && *endptr != '\n')) {
            free(dup);
            return -2; // 解析失败
        }

        gamma[count++] = num;
        token = strtok(NULL, ",");
    }

    free(dup);
    return (count == len) ? 0 : -3; // 元素数量不足
}
void RPC_IMP_ISP_Tuning_SetAeTargetAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeTargetAttr Aeattr={0};
  char *atlist=NULL;
  char *evlist=NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  Aeattr.atCompEn = mg_json_get_long(r->frame, "$.params.attrs.atCompEn", -1);
  Aeattr.atComp = mg_json_get_long(r->frame, "$.params.attrs.atComp", -1);

  Aeattr.at.enable = mg_json_get_long(r->frame, "$.params.attrs.atListEn", -1);
  atlist = mg_json_get_str(r->frame, "$.params.attrs.atList");
  Aeattr.ev.enable = mg_json_get_long(r->frame, "$.params.attrs.evListEn", -1);
  evlist = mg_json_get_str(r->frame, "$.params.attrs.evList");

  printf(" channel= %d\n", channel);
  printf("Aeattr.atCompEn = %d\n", Aeattr.atCompEn);
  printf("Aeattr.atComp = %d\n", Aeattr.atComp);
  printf("Aeattr.at.enable = %d\n", Aeattr.at.enable);
  printf("atlist = %s\n", atlist);
  printf("Aeattr.ev.enable = %d\n", Aeattr.ev.enable);
  printf("evlist = %s\n", evlist);
  if(Aeattr.at.enable)
  {
     ret=parseu64Table(atlist, Aeattr.at.at,15);
     if (ret != 0) {
          printf("parseAetargetTable error!\n");
          mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
          return;
     }
  }
  if(Aeattr.ev.enable)
  {
     ret=parseu64Table(evlist, Aeattr.ev.list,15);
     if (ret != 0) {
          printf("parseAetargetTable error!\n");
          mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
          return;
     }
  }

  ret = IMP_ISP_Tuning_SetAeTargetAttr(channel,&Aeattr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeTargetAttr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAeTargetAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeTargetAttr Aeattr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeTargetAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeTargetAttr(channel,&Aeattr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeTargetAttr error !\n");
      goto error;
  }


  printf(" channel= %d\n", channel);
  printf("Aeattr.atCompEn = %d\n", Aeattr.atCompEn);
  printf("Aeattr.atComp = %d\n", Aeattr.atComp);
  printf("Aeattr.at.enable = %d\n", Aeattr.at.enable);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 15);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 15; i++) {
      printf("Aeattr.at.list[%3d] = %3llu   ", i, Aeattr.at.at[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 15 - 1) {
          printf("\n");
      }
  }
  // 创建足够大的缓冲区存储格式化后的数组
  char atlist[15 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    int maxSize = 15*10+1; // 最大15 *5个字符
     char numStr[21]; // 足够存储最大的uint64_t值
    for ( i = 0; i < 15; i++) {
        // 处理第一个元素以外的元素前添加逗号
        //if(i == 0) strncat(atlist, "[", maxSize - strlen(atlist) - 1);
        if (i > 0) {
            strncat(atlist, ",", maxSize - strlen(atlist) - 1);
        }

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%llu", Aeattr.at.at[i]);
        strncat(atlist, numStr, maxSize - strlen(atlist) - 1);
        //if(i == 14) strncat(atlist, "]", maxSize - strlen(atlist) - 1);
    }

  printf("atlist: %s\n",atlist);

  printf("Aeattr.ev.enable = %d\n", Aeattr.ev.enable);
  printf("===== 数组值 (共%d个元素) =====\n", 15);

  // 每行打印5个元素，对齐排版
  for (i = 0; i < 15; i++) {
      printf("Aeattr.ev.list[%3d] = %3llu   ", i, Aeattr.ev.list[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 15 - 1) {
          printf("\n");
      }
  }
  // 创建足够大的缓冲区存储格式化后的数组
char evlist[15 * 10]={0};  // 每个元素最多5个字符（如"255,"）

// 构建逗号分隔的字符串
  for ( i = 0; i < 15; i++) {
      // 处理第一个元素以外的元素前添加逗号
      //if(i == 0) strncat(evlist, "[", maxSize - strlen(atlist) - 1);
      if (i > 0) {
          strncat(evlist, ",", maxSize - strlen(atlist) - 1);
      }

      snprintf(numStr, sizeof(numStr), "%llu", Aeattr.ev.list[i]);
      strncat(evlist, numStr, maxSize - strlen(evlist) - 1);
      //if(i == 14) strncat(evlist, "]", maxSize - strlen(evlist) - 1);
  }
  printf("evlist: %s\n",evlist);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%m,%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("atCompEn"), Aeattr.atCompEn,
  MG_ESC("atComp"), Aeattr.atComp,
  MG_ESC("atListEn"), Aeattr.at.enable,
  MG_ESC("atList"), MG_ESC(atlist),
  MG_ESC("evListEn"), Aeattr.ev.enable,
  MG_ESC("evList"), MG_ESC(evlist));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

int parsefloatTable(const char *str, float *gamma, int len) {
    if (str == NULL || gamma == NULL || len <= 0) return -1;

    char *dup = strdup(str);
    if (dup == NULL) return -1;

    char *token = strtok(dup, ",");
    int count = 0;

    while (token != NULL && count < len) {
        // 跳过前导空白
        char *start = token;
        while (*start == ' ' || *start == '\t') start++;

        // 解析浮点数
        char *endptr;
        float num = strtof(start, &endptr);

        // 验证解析结果
        if (start == endptr || (*endptr != '\0' && *endptr != ',' && *endptr != '\r' && *endptr != '\n')) {
            free(dup);
            return -2; // 解析失败
        }

        gamma[count++] = num;
        token = strtok(NULL, ",");
    }

    free(dup);
    return (count == len) ? 0 : -3; // 元素数量不足
}

void RPC_IMP_ISP_Tuning_SetCCMAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCCMAttr ccm={0};
  char *ColorMatrix=NULL;

 // MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  ccm.ManualEn = mg_json_get_long(r->frame, "$.params.attrs.ManualEn", -1);
  ccm.SatEn = mg_json_get_long(r->frame, "$.params.attrs.SatEn", -1);

  ColorMatrix = mg_json_get_str(r->frame, "$.params.attrs.ColorMatrix");

  printf(" channel= %d\n", channel);
  printf("ccm.ManualEn = %d\n", ccm.ManualEn);
  printf("ccm.SatEn = %d\n", ccm.SatEn);
  printf("ColorMatrix = %s\n", ColorMatrix);


  ret=parsefloatTable(ColorMatrix, ccm.ColorMatrix,9);
  if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }
  printf("===== 数组值 (共%d个元素) =====\n", 9);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 9; i++) {
      //printf("ccm.ColorMatrix[%3d] = %3f   ", i,ccm.ColorMatrix[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 8) {
         // printf("\n");
      }
  }
  ret = IMP_ISP_Tuning_SetCCMAttr(channel, &ccm);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetCCMAttr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetCCMAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCCMAttr ccm={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetCCMAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

    ret = IMP_ISP_Tuning_GetCCMAttr(channel, &ccm);
    if(ret < 0)
    {
        IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetCCMAttr error !\n");
        goto error;
    }


  printf(" channel= %d\n", channel);
  printf("ccm.ManualEn = %d\n", ccm.ManualEn);
  printf("ccm.SatEn = %d\n", ccm.SatEn);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 9);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 9; i++) {
      printf("ccm.ColorMatrix[%3d] = %3f   ", i,ccm.ColorMatrix[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 8) {
          printf("\n");
      }
  }

  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[9 * 12]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    int maxSize = 9*12+1; // 最大9 *10个字符
     char numStr[21]; // 足够存储最大的float值
    for ( i = 0; i < 9; i++) {

        if (i > 0) {
            strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
        }

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%f", ccm.ColorMatrix[i]);
        strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
    }

  printf("ColorMatrix: %s\n",ColorMatrix);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("ManualEn"), ccm.ManualEn,
  MG_ESC("SatEn"), ccm.SatEn,
  MG_ESC("ColorMatrix"), MG_ESC(ColorMatrix));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


int parsecharTable(char *str, unsigned char *gamma, int len) {
    if (str == NULL || gamma == NULL || len <= 0) return -1;

    char *dup = strdup(str);
    if (dup == NULL) return -1;

    char *token = strtok(dup, ",");
    int count = 0;

    while (token != NULL && count < len) {
        // 跳过前导空白
        char *start = token;
        while (*start == ' ' || *start == '\t') start++;

        // 处理单引号包裹的字符
        if (start[0] == '\'' && start[2] == '\'' && start[3] == '\0') {
            gamma[count++] = start[1];  // 直接提取单引号中的字符
        }
        // 处理数字形式的字符值
        else {
            char *endptr;
            long num = strtol(start, &endptr, 10);

            // 验证解析结果
            if (start == endptr || (*endptr != '\0' && *endptr != ',' && *endptr != '\r' && *endptr != '\n') ||
                num < CHAR_MIN || num > 255) {
                free(dup);
                return -2; // 解析失败或超出char范围
            }

            gamma[count++] = (char)num;
        }

        token = strtok(NULL, ",");
    }

    free(dup);
    return (count == len) ? 0 : -3; // 元素数量不足
}

void RPC_IMP_ISP_Tuning_SetISPCSCAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCSCAttr csc={0};
  char *CscCoef=NULL;
  char *CscOffset=NULL;
  char *CscClip =NULL;
  char *CscCoef1=NULL;
  char *CscOffset1=NULL;
  char *CscClip1 =NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  csc.ColorGamut = mg_json_get_long(r->frame, "$.params.attrs.ColorGamut", -1);
  CscCoef = mg_json_get_str(r->frame, "$.params.attrs.MatrixCscCoef");
  CscOffset = mg_json_get_str(r->frame, "$.params.attrs.MatrixCscOffset");
  CscClip = mg_json_get_str(r->frame, "$.params.attrs.MatrixCscClip");
  CscCoef1 = mg_json_get_str(r->frame, "$.params.attrs.MatrixInCscCoef");
  CscOffset1 = mg_json_get_str(r->frame, "$.params.attrs.MatrixInCscOffset");
  CscClip1 = mg_json_get_str(r->frame, "$.params.attrs.MatrixInCscClip");

  printf(" channel= %d\n", channel);
  printf("csc.ColorGamut = %d\n",csc.ColorGamut);
  printf("CscOffset = %s\n",CscOffset);
  printf("CscCoef = %s\n",CscCoef);
  printf("CscClip = %s\n",CscClip);
  printf("CscOffset1 = %s\n",CscOffset1);
  printf("CscCoef1 = %s\n",CscCoef1);
  printf("CscClip1 = %s\n",CscClip1);

  if(csc.ColorGamut == 6) //user mode
  {
    ret=parsefloatTable(CscCoef, csc.Matrix.CscCoef,9);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
    ret=parsecharTable(CscOffset, csc.Matrix.CscOffset,2);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
    ret=parsecharTable(CscClip, csc.Matrix.CscClip,4);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
    ret=parsefloatTable(CscCoef1, csc.MatrixIn.CscCoef,9);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
    ret=parsecharTable(CscOffset1, csc.MatrixIn.CscOffset,2);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
    ret=parsecharTable(CscClip1, csc.MatrixIn.CscClip,4);
    if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
    }
  }
  ret = IMP_ISP_Tuning_SetISPCSCAttr(channel, &csc);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetCCMAttr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetISPCSCAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCSCAttr csc={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetISPCSCAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetISPCSCAttr(channel, &csc);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetISPCSCAttr error !\n");
      goto error;
  }


  printf(" channel= %d\n", channel);
  printf("csc.ColorGamut = %d\n", csc.ColorGamut);
  // 打印表头
  printf("===== csc.CscCoef 数组值 (共%d个元素) =====\n", 9);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 9; i++) {
      printf("csc.Matrix.CscCoef[%3d] = %3f   ", i,csc.Matrix.CscCoef[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 8) {
          printf("\n");
      }
  }
  printf("csc.Matrix.CscOffset[0]=%d  CscOffset[1]=%d\n",csc.Matrix.CscOffset[0],csc.Matrix.CscOffset[1]);
  printf("csc.Matrix.CscClip[0]=%d  CscClip[1]=%d CscClip[2]=%d CscClip[3]=%d\n",csc.Matrix.CscClip[0],csc.Matrix.CscClip[1],csc.Matrix.CscClip[2],csc.Matrix.CscClip[3]);

   printf("===== csc.CscCoef 数组值 (共%d个元素) =====\n", 9);

  // 每行打印5个元素，对齐排版
  for (i = 0; i < 9; i++) {
      printf("csc.MatrixIn.CscCoef[%3d] = %3f   ", i,csc.MatrixIn.CscCoef[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 8) {
          printf("\n");
      }
  }
  printf("csc.MatrixIn.CscOffset[0]=%d  CscOffset[1]=%d\n",csc.MatrixIn.CscOffset[0],csc.MatrixIn.CscOffset[1]);
  printf("csc.MatrixIn.CscClip[0]=%d  CscClip[1]=%d CscClip[2]=%d CscClip[3]=%d\n",csc.MatrixIn.CscClip[0],csc.MatrixIn.CscClip[1],csc.MatrixIn.CscClip[2],csc.MatrixIn.CscClip[3]);

  char cscoffset[16]={0};
  char cscclip[32]={0};
  sprintf(cscoffset,"%d,%d",csc.Matrix.CscOffset[0],csc.Matrix.CscOffset[1]);
  sprintf(cscclip,"%d,%d,%d,%d",csc.Matrix.CscClip[0],csc.Matrix.CscClip[1],csc.Matrix.CscClip[2],csc.Matrix.CscClip[3]);

  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[9 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  int maxSize = 9*10+1; // 最大9 *10个字符
  char numStr[21]; // 足够存储最大的float值
  for ( i = 0; i < 9; i++) {

    if (i > 0) {
        strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
    }

    // 将uint64_t转换为字符串并追加

    snprintf(numStr, sizeof(numStr), "%f", csc.Matrix.CscCoef[i]);
    strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
  }
  printf("ColorMatrix: %s\n",ColorMatrix);

  char cscoffset1[16]={0};
  char cscclip1[32]={0};
  sprintf(cscoffset1,"%d,%d",csc.MatrixIn.CscOffset[0],csc.MatrixIn.CscOffset[1]);
  sprintf(cscclip1,"%d,%d,%d,%d",csc.MatrixIn.CscClip[0],csc.MatrixIn.CscClip[1],csc.MatrixIn.CscClip[2],csc.MatrixIn.CscClip[3]);

  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix1[9 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  for ( i = 0; i < 9; i++) {
    if (i > 0) {
        strncat(ColorMatrix1, ",", maxSize - strlen(ColorMatrix1) - 1);
    }

    // 将uint64_t转换为字符串并追加

    snprintf(numStr, sizeof(numStr), "%f", csc.MatrixIn.CscCoef[i]);
    strncat(ColorMatrix1, numStr, maxSize - strlen(ColorMatrix1) - 1);
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("ColorGamut"), csc.ColorGamut,
  MG_ESC("MatrixCscCoef"), MG_ESC(ColorMatrix),
  MG_ESC("MatrixCscOffset"), MG_ESC(cscoffset),
  MG_ESC("MatrixCscClip"), MG_ESC(cscclip),
  MG_ESC("MatrixInCscCoef"), MG_ESC(ColorMatrix1),
  MG_ESC("MatrixInCscOffset"), MG_ESC(cscoffset1),
  MG_ESC("MatrixInCscClip"), MG_ESC(cscclip1));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

/**
 * 解析逗号分隔的uint32_t数组
 * @param str 输入字符串（如"1,2,3,4"）
 * @param gamma 存储解析结果的数组
 * @param len 期望解析的元素数量
 * @return 0:成功, -1:参数错误, -2:解析错误, -3:元素数量不足, -4:数值超出范围
 */
int parseu32Table(const char *str, uint32_t *gamma, int len) {
    if (str == NULL || gamma == NULL || len <= 0) {
        return -1; // 输入参数无效
    }

    char *dup = strdup(str);
    if (dup == NULL) {
        return -1; // 内存分配失败
    }

    char *token = strtok(dup, ",");
    int count = 0;

    while (token != NULL && count < len) {
        // 跳过前导空白
        char *start = token;
        while (*start == ' ' || *start == '\t' || *start == '\n') {
            start++;
        }

        // 解析无符号64位整数（确保覆盖uint32_t范围）
        char *endptr = NULL;
        uint64_t num = strtoull(start, &endptr, 10);

        // 验证解析结果
        if (start == endptr ||                      // 无数字字符
            (*endptr != '\0' && *endptr != ',' &&   // 非结束符或逗号
             *endptr != '\r' && *endptr != '\n')) {  // 非换行符
            free(dup);
            return -2; // 解析失败
        }

        // 检查数值是否超出uint32_t范围
        if (num > UINT32_MAX) {
            free(dup);
            return -4; // 数值超出范围
        }

        gamma[count++] = (uint32_t)num;
        token = strtok(NULL, ",");
    }

    free(dup);

    // 检查是否解析了足够的元素
    return (count == len) ? 0 : -3;
}
void RPC_IMP_ISP_Tuning_SetAwbAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWBAttr awbattr={0};


  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  awbattr.mode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  awbattr.gain_val.rgain = mg_json_get_long(r->frame, "$.params.attrs.rgain", -1);
  awbattr.gain_val.bgain = mg_json_get_long(r->frame, "$.params.attrs.bgain", -1);
  awbattr.awb_frz = mg_json_get_long(r->frame, "$.params.attrs.awb_frz", -1);
  awbattr.custom.customEn = mg_json_get_long(r->frame, "$.params.attrs.customEn", -1);

  // 解析custom子对象参数
  awbattr.custom.gainH.rgain = mg_json_get_long(r->frame, "$.params.attrs.gainH_rgain", -1);
  awbattr.custom.gainH.bgain = mg_json_get_long(r->frame, "$.params.attrs.gainH_bgain", -1);
  awbattr.custom.gainM.rgain = mg_json_get_long(r->frame, "$.params.attrs.gainM_rgain", -1);
  awbattr.custom.gainM.bgain = mg_json_get_long(r->frame, "$.params.attrs.gainM_bgain", -1);
  awbattr.custom.gainL.rgain = mg_json_get_long(r->frame, "$.params.attrs.gainL_rgain", -1);
  awbattr.custom.gainL.bgain = mg_json_get_long(r->frame, "$.params.attrs.gainL_bgain", -1);

  // 解析ct_mode字符串
  char* ct_node = mg_json_get_str(r->frame, "$.params.attrs.ct_node");
  ret=parseu32Table(ct_node,awbattr.custom.ct_node,4);
  if (ret != 0) {
      printf("parseshortTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }

  // 打印解析结果
  printf("AWB Configuration:\n");
  printf("  Mode: %d\n", awbattr.mode);
  printf("  Gain Values:\n");
  printf("    R Gain: %d\n", awbattr.gain_val.rgain);
  printf("    B Gain: %d\n", awbattr.gain_val.bgain);
  printf("  AWB Freeze: %d\n", awbattr.awb_frz);
  printf("  Custom Enable: %d\n", awbattr.custom.customEn);

  printf("  Custom Gain H:\n");
  printf("    R Gain: %d\n", awbattr.custom.gainH.rgain);
  printf("    B Gain: %d\n", awbattr.custom.gainH.bgain);

  printf("  Custom Gain M:\n");
  printf("    R Gain: %d\n", awbattr.custom.gainM.rgain);
  printf("    B Gain: %d\n", awbattr.custom.gainM.bgain);

  printf("  Custom Gain L:\n");
  printf("    R Gain: %d\n", awbattr.custom.gainL.rgain);
  printf("    B Gain: %d\n", awbattr.custom.gainL.bgain);

  printf("  CT Mode: %d %d %d %d\n", awbattr.custom.ct_node[0],awbattr.custom.ct_node[1],awbattr.custom.ct_node[2],awbattr.custom.ct_node[3]);

  ret = IMP_ISP_Tuning_SetAwbAttr(channel, &awbattr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_Set_awbattr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAwbAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWBAttr awbattr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

 if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAwbAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

    ret = IMP_ISP_Tuning_GetAwbAttr(channel, &awbattr);
    if(ret < 0)
    {
        IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_Getawbattr  error !\n");
        goto error;
    }

  printf(" channel= %d\n", channel);
  printf("awbattr.mode = %d\n", awbattr.mode);
  printf("awbattr.gain_val.rgain = %d\n", awbattr.gain_val.rgain);
  printf("awbattr.gain_val.bgain = %d\n", awbattr.gain_val.bgain);
  printf("awbattr.awb_frz = %d\n", awbattr.awb_frz);

  printf("awbattr.custom.customEn = %d\n", awbattr.custom.customEn);
  printf("awbattr.custom.gainH.rgain = %d\n", awbattr.custom.gainH.rgain);
  printf("awbattr.custom.gainH.bgain = %d\n", awbattr.custom.gainH.bgain);
  printf("awbattr.custom.gainM.rgain = %d\n", awbattr.custom.gainM.rgain);
  printf("awbattr.custom.gainM.bgain = %d\n", awbattr.custom.gainM.bgain);
  printf("awbattr.custom.gainL.rgain = %d\n", awbattr.custom.gainL.rgain);
  printf("awbattr.custom.gainL.bgain = %d\n", awbattr.custom.gainL.bgain);
  printf("awbattr.custom.ct_node = %d %d %d %d\n", awbattr.custom.ct_node[0],awbattr.custom.ct_node[1],awbattr.custom.ct_node[2],awbattr.custom.ct_node[3]);

  char ct_node[32]={0};
  sprintf(ct_node,"%d,%d,%d,%d",awbattr.custom.ct_node[0],awbattr.custom.ct_node[1],awbattr.custom.ct_node[2],awbattr.custom.ct_node[3]);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("mode"),awbattr.mode,
  MG_ESC("rgain"), awbattr.gain_val.rgain,
  MG_ESC("bgain"), awbattr.gain_val.bgain,
  MG_ESC("awb_frz"), awbattr.awb_frz,
  MG_ESC("customEn"), awbattr.custom.customEn,
  MG_ESC("gainH_rgain"), awbattr.custom.gainH.rgain,
  MG_ESC("gainH_bgain"), awbattr.custom.gainH.bgain,
  MG_ESC("gainM_rgain"), awbattr.custom.gainM.rgain,
  MG_ESC("gainM_bgain"), awbattr.custom.gainM.bgain,
  MG_ESC("gainL_rgain"), awbattr.custom.gainL.rgain,
  MG_ESC("gainL_bgain"), awbattr.custom.gainL.bgain,
  MG_ESC("ct_node"), MG_ESC(ct_node));

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAeStartAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeStartAttr startattr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  startattr.enable = mg_json_get_long(r->frame, "$.params.attrs.enable", -1);
  startattr.value = mg_json_get_long(r->frame, "$.params.attrs.value", -1);

  printf(" channel= %d\n", channel);
  printf("startattr.enable = %d\n", startattr.enable);
  printf("startattr.value = %d\n", startattr.value);

  ret = IMP_ISP_Tuning_SetAeStartAttr(channel,&startattr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeStartAttr error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}
void RPC_IMP_ISP_Tuning_GetAeStartAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeStartAttr startattr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeStartAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeStartAttr(channel,&startattr);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeStartAttr error !\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("startattr.enable = %d\n", startattr.enable);
  printf("startattr.value = %d\n", startattr.value);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("enable"), startattr.enable,
  MG_ESC("value"), startattr.value);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


/* System information is read-only and does not change the running media graph. */
void RPC_IMP_System_Info(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_System_Info");
  if (web_get_op(r, NULL) != 1) { web_rpc_rc(r, -1); return; }
  IMPVersion version = {{0}};
  const char *cpu = IMP_System_GetCPUInfo();
  if (IMP_System_GetVersion(&version) < 0) {
    mg_rpc_err(r, -1, "{\"rc\":-1,\"msg\":\"IMP_System_GetVersion failed\"}");
    return;
  }
  mg_rpc_ok(r, "{%m:%d,%m:{%m:%m,%m:%m,%m:%llu}}", MG_ESC("rc"), 0,
    MG_ESC("attrs"), MG_ESC("version"), MG_ESC(version.aVersion),
    MG_ESC("cpu"), MG_ESC(cpu != NULL ? cpu : "Unknown"),
    MG_ESC("timestamp"), (unsigned long long) IMP_System_GetTimeStamp());
}

void RPC_IMP_System_ReadReg32(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_System_ReadReg32");
  uint32_t reg, value;
  char reg_text[11], value_text[11];
  if (web_attr_hex32(r, "regAddr", &reg) < 0 || web_get_op(r, NULL) != 1) {
    mg_rpc_err(r, -1, "{\"rc\":-1,\"msg\":\"GET and regAddr are required\"}");
    return;
  }
  value = IMP_System_ReadReg32(reg);
  snprintf(reg_text, sizeof(reg_text), "0x%08X", reg);
  snprintf(value_text, sizeof(value_text), "0x%08X", value);
  mg_rpc_ok(r, "{%m:%d,%m:{%m:%m,%m:%m}}", MG_ESC("rc"), 0,
    MG_ESC("attrs"), MG_ESC("regAddr"), MG_ESC(reg_text),
    MG_ESC("value"), MG_ESC(value_text));
}

void RPC_IMP_System_RebaseTimeStamp(struct mg_rpc_req *r)
{
  int64_t value;
  web_log_rpc_fields(r, "IMP_System_RebaseTimeStamp");
  if (web_get_op(r, NULL) != 2 || web_attr_int64(r, "basets", &value) < 0) {
    web_rpc_rc(r, -1); return;
  }
  web_rpc_rc(r, IMP_System_RebaseTimeStamp((int64_t)value));
}

void RPC_IMP_Encoder_RequestIDR(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_RequestIDR");
  int channel;
  if (web_get_op(r, &channel) != 2 || !web_require_encoder_channel(channel)) { web_rpc_rc(r, -1); return; }
  web_rpc_rc(r, IMP_Encoder_RequestIDR(channel));
}

void RPC_IMP_Encoder_RequestGDR(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_RequestGDR");
  long channel, frames;
  if (web_get_op(r, NULL) != 2 || web_attr_range(r, "channel", 0, 31, &channel) < 0 ||
      web_attr_range(r, "gdrFrames", 2, 10, &frames) < 0) { web_rpc_rc(r, -1); return; }
  if (!web_require_encoder_channel((int)channel)) { web_rpc_rc(r, -1); return; }
  web_rpc_rc(r, IMP_Encoder_RequestGDR(channel, frames));
}

void RPC_IMP_Encoder_RequestPskip(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_RequestPskip");
  long channel;
  if (web_get_op(r, NULL) != 2 || web_attr_range(r, "channel", 0, 31, &channel) < 0) { web_rpc_rc(r, -1); return; }
  if (!web_require_encoder_channel((int)channel)) { web_rpc_rc(r, -1); return; }
  web_rpc_rc(r, IMP_Encoder_RequestPskip(channel));
}

void RPC_IMP_Encoder_SetChnROI(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_SetChnROI");
  IMPEncoderROIAttr attr = {0};
  int channel, index, op = web_get_op(r, &channel), ret;
  long value;
  if (!web_valid_channel(channel, 32) || !web_encoder_channel_exists(channel) || web_attr_range(r, "roiIndex", 0, IMP_ENC_ROI_WIN_COUNT - 1, &value) < 0 || op == 0) { web_rpc_rc(r, -1); return; }
  index = (int)value;
  ret = IMP_Encoder_GetChnROI(channel, &attr);
  if (ret < 0) { web_rpc_rc(r, ret); return; }
  if (op == 2) {
    if (web_attr_range(r, "enable", 0, 1, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].bEnable = value;
    if (web_attr_range(r, "relatedQp", 0, 1, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].bRelatedQp = value;
    if (web_attr_range(r, "qp", -26, 51, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].s32Qp = value;
    if (web_attr_range(r, "x0", 0, 65535, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].rect.p0.x = value;
    if (web_attr_range(r, "y0", 0, 65535, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].rect.p0.y = value;
    if (web_attr_range(r, "x1", 0, 65535, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].rect.p1.x = value;
    if (web_attr_range(r, "y1", 0, 65535, &value) < 0) { web_rpc_rc(r, -1); return; } attr.roi[index].rect.p1.y = value;
    if (attr.roi[index].rect.p1.x <= attr.roi[index].rect.p0.x || attr.roi[index].rect.p1.y <= attr.roi[index].rect.p0.y) { web_rpc_rc(r, -1); return; }
    attr.roi[index].u32Index = index;
    ret = IMP_Encoder_SetChnROI(channel, &attr);
  }
  if (op == 1) {
    IMPEncoderROICfg *roi = &attr.roi[index];
    mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
      MG_ESC("rc"), 0, MG_ESC("attrs"), MG_ESC("channel"), channel,
      MG_ESC("roiIndex"), index, MG_ESC("enable"), roi->bEnable,
      MG_ESC("relatedQp"), roi->bRelatedQp, MG_ESC("qp"), roi->s32Qp,
      MG_ESC("x0"), roi->rect.p0.x, MG_ESC("y0"), roi->rect.p0.y,
      MG_ESC("x1"), roi->rect.p1.x, MG_ESC("y1"), roi->rect.p1.y);
    return;
  }
  web_rpc_rc(r, ret);
}

void RPC_IMP_Encoder_SetChnMapRoi(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_SetChnMapRoi");
  IMPEncoderMapRoiCfg cfg = {0};
  IMPEncoderMappingList list = {0};
  uint8_t map[8192], mapdata[256];
  char *map_text = mg_json_get_str(r->frame, "$.params.attrs.map");
  char *mapdata_text = mg_json_get_str(r->frame, "$.params.attrs.mapdata");
  int channel = (int) WEB_GET_LONG("channel", -1), ret;
  size_t map_count = 0, mapdata_count = 0;
  if (web_get_op(r, NULL) != 2 || !web_valid_channel(channel, 32) || map_text == NULL ||
      web_parse_byte_list(map_text, map, sizeof(map), &map_count) < 0) {
    free(map_text); free(mapdata_text); web_rpc_rc(r, -1); return;
  }
  if (!web_require_encoder_channel(channel)) {
    free(map_text); free(mapdata_text); web_rpc_rc(r, -1); return;
  }
  if (mapdata_text == NULL || web_parse_byte_list(mapdata_text, mapdata, sizeof(mapdata), &mapdata_count) < 0) {
    free(map_text); free(mapdata_text); web_rpc_rc(r, -1); return;
  }
  cfg.map = map; cfg.mapSize = (uint32_t) map_count;
  { long type, reserved; if (web_attr_range(r, "type", 0, 1, &type) < 0 || web_attr_range(r, "reserved", 0, INT_MAX, &reserved) < 0) { free(map_text); free(mapdata_text); web_rpc_rc(r, -1); return; } cfg.type = (IMPEncoderMappingType)type; cfg.reserved = (int32_t)reserved; }
  list.mapdata = mapdata; list.length = (uint32_t) mapdata_count;
  ret = IMP_Encoder_SetChnMapRoi(channel, &cfg, &list);
  free(map_text); free(mapdata_text); web_rpc_rc(r, ret);
}

static int web_encoder_vui(struct mg_rpc_req *r, int h265, const char *api)
{
  web_log_rpc_fields(r, api);
  int channel, op = web_get_op(r, &channel), ret;
  IMPEncoderCHNAttr chn_attr = {0};
  if (!web_valid_channel(channel, 32) || !web_require_encoder_channel(channel) || op == 0) return -1;
  if (op == 2 && web_validate_vui(r, h265) < 0) return -1;
  ret = IMP_Encoder_GetChnAttr(channel, &chn_attr);
  if (ret < 0) return ret;
  if (chn_attr.encAttr.picWidth <= 0 || chn_attr.encAttr.picHeight <= 0) return -1;
  if ((h265 && chn_attr.encAttr.enType != PT_H265) ||
      (!h265 && chn_attr.encAttr.enType != PT_H264)) {
    mg_rpc_err(r, -1, "{%m:%m,%m:%m}", MG_ESC("rc"), MG_ESC("-1"),
               MG_ESC("msg"), MG_ESC(h265 ? "channel is not H265" : "channel is not H264"));
    return 0;
  }
  if (h265) {
    IMPEncoderH265Vui v = {0};
    ret = IMP_Encoder_GetH265Vui(channel, &v); if (ret < 0) return ret;
    if (op == 2) {
      v.vuiAspectRatio.aspect_ratio_info_present_flag = WEB_GET_LONG("aspectRatioPresent", -1);
      v.vuiAspectRatio.aspect_ratio_idc = WEB_GET_LONG("aspectRatioIdc", -1);
      v.vuiAspectRatio.sar_width = WEB_GET_LONG("sarWidth", -1); v.vuiAspectRatio.sar_height = WEB_GET_LONG("sarHeight", -1);
      v.vuiVideoSignal.video_signal_type_present_flag = WEB_GET_LONG("videoSignalPresent", -1);
      v.vuiVideoSignal.video_format = WEB_GET_LONG("videoFormat", -1); v.vuiVideoSignal.video_full_range_flag = WEB_GET_LONG("fullRange", -1);
      v.vuiVideoSignal.colour_description_present_flag = WEB_GET_LONG("colourPresent", -1);
      v.vuiVideoSignal.colour_primaries = WEB_GET_LONG("colourPrimaries", -1); v.vuiVideoSignal.transfer_characteristics = WEB_GET_LONG("transferCharacteristics", -1); v.vuiVideoSignal.matrix_coefficients = WEB_GET_LONG("matrixCoefficients", -1);
      v.vuiTimeInfo.timing_info_present_flag = WEB_GET_LONG("timingPresent", -1); v.vuiTimeInfo.num_units_in_tick = WEB_GET_LONG("numUnitsInTick", -1); v.vuiTimeInfo.time_scale = WEB_GET_LONG("timeScale", -1); v.vuiTimeInfo.num_ticks_poc_diff_one_minus1 = WEB_GET_LONG("pocTicksMinus1", -1);
      ret = IMP_Encoder_SetH265Vui(channel, &v);
    }
    if (op == 1) mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}", MG_ESC("rc"),0,MG_ESC("attrs"), MG_ESC("channel"),channel, MG_ESC("aspectRatioPresent"),v.vuiAspectRatio.aspect_ratio_info_present_flag, MG_ESC("aspectRatioIdc"),v.vuiAspectRatio.aspect_ratio_idc, MG_ESC("sarWidth"),v.vuiAspectRatio.sar_width, MG_ESC("sarHeight"),v.vuiAspectRatio.sar_height, MG_ESC("videoSignalPresent"),v.vuiVideoSignal.video_signal_type_present_flag, MG_ESC("videoFormat"),v.vuiVideoSignal.video_format, MG_ESC("fullRange"),v.vuiVideoSignal.video_full_range_flag, MG_ESC("colourPresent"),v.vuiVideoSignal.colour_description_present_flag, MG_ESC("colourPrimaries"),v.vuiVideoSignal.colour_primaries, MG_ESC("transferCharacteristics"),v.vuiVideoSignal.transfer_characteristics, MG_ESC("matrixCoefficients"),v.vuiVideoSignal.matrix_coefficients, MG_ESC("timingPresent"),v.vuiTimeInfo.timing_info_present_flag, MG_ESC("numUnitsInTick"),v.vuiTimeInfo.num_units_in_tick, MG_ESC("timeScale"),v.vuiTimeInfo.time_scale, MG_ESC("pocTicksMinus1"),v.vuiTimeInfo.num_ticks_poc_diff_one_minus1); else web_rpc_rc(r,ret);
  } else {
    IMPEncoderH264Vui v = {0};
    ret = IMP_Encoder_GetH264Vui(channel, &v); if (ret < 0) return ret;
    if (op == 2) { v.vuiAspectRatio.aspect_ratio_info_present_flag=WEB_GET_LONG("aspectRatioPresent",-1); v.vuiAspectRatio.aspect_ratio_idc=WEB_GET_LONG("aspectRatioIdc",-1); v.vuiAspectRatio.sar_width=WEB_GET_LONG("sarWidth",-1); v.vuiAspectRatio.sar_height=WEB_GET_LONG("sarHeight",-1); v.vuiVideoSignal.video_signal_type_present_flag=WEB_GET_LONG("videoSignalPresent",-1); v.vuiVideoSignal.video_format=WEB_GET_LONG("videoFormat",-1); v.vuiVideoSignal.video_full_range_flag=WEB_GET_LONG("fullRange",-1); v.vuiVideoSignal.colour_description_present_flag=WEB_GET_LONG("colourPresent",-1); v.vuiVideoSignal.colour_primaries=WEB_GET_LONG("colourPrimaries",-1); v.vuiVideoSignal.transfer_characteristics=WEB_GET_LONG("transferCharacteristics",-1); v.vuiVideoSignal.matrix_coefficients=WEB_GET_LONG("matrixCoefficients",-1); v.vuiTimeInfo.timing_info_present_flag=WEB_GET_LONG("timingPresent",-1); v.vuiTimeInfo.fixed_frame_rate_flag=WEB_GET_LONG("fixedFrameRate",-1); v.vuiTimeInfo.num_units_in_tick=WEB_GET_LONG("numUnitsInTick",-1); v.vuiTimeInfo.time_scale=WEB_GET_LONG("timeScale",-1); ret=IMP_Encoder_SetH264Vui(channel,&v); }
    if (op == 1) mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("channel"),channel,MG_ESC("aspectRatioPresent"),v.vuiAspectRatio.aspect_ratio_info_present_flag,MG_ESC("aspectRatioIdc"),v.vuiAspectRatio.aspect_ratio_idc,MG_ESC("sarWidth"),v.vuiAspectRatio.sar_width,MG_ESC("sarHeight"),v.vuiAspectRatio.sar_height,MG_ESC("videoSignalPresent"),v.vuiVideoSignal.video_signal_type_present_flag,MG_ESC("videoFormat"),v.vuiVideoSignal.video_format,MG_ESC("fullRange"),v.vuiVideoSignal.video_full_range_flag,MG_ESC("colourPresent"),v.vuiVideoSignal.colour_description_present_flag,MG_ESC("colourPrimaries"),v.vuiVideoSignal.colour_primaries,MG_ESC("transferCharacteristics"),v.vuiVideoSignal.transfer_characteristics,MG_ESC("matrixCoefficients"),v.vuiVideoSignal.matrix_coefficients,MG_ESC("timingPresent"),v.vuiTimeInfo.timing_info_present_flag,MG_ESC("fixedFrameRate"),v.vuiTimeInfo.fixed_frame_rate_flag,MG_ESC("numUnitsInTick"),v.vuiTimeInfo.num_units_in_tick,MG_ESC("timeScale"),v.vuiTimeInfo.time_scale); else web_rpc_rc(r,ret);
  }
  return 0;
}

void RPC_IMP_Encoder_SetH264Vui(struct mg_rpc_req *r) { if (web_encoder_vui(r, 0, "IMP_Encoder_SetH264Vui") < 0) web_rpc_rc(r, -1); }
void RPC_IMP_Encoder_SetH265Vui(struct mg_rpc_req *r) { if (web_encoder_vui(r, 1, "IMP_Encoder_SetH265Vui") < 0) web_rpc_rc(r, -1); }

void RPC_IMP_Encoder_SetGDRCfg(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_SetGDRCfg");
  int ch, op=web_get_op(r,&ch), ret; IMPEncoderGDRCfg v={0};
  long value;
  if(!web_valid_channel(ch,32)||op==0){web_rpc_rc(r,-1);return;}
  if(op==2 && (web_attr_range(r,"enable",0,1,&value)<0 || web_attr_range(r,"gdrCycle",3,65535,&value)<0 || web_attr_range(r,"gdrFrames",2,10,&value)<0)){web_rpc_rc(r,-1);return;}
  ret=IMP_Encoder_GetGDRCfg(ch,&v); if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){v.enable=WEB_GET_LONG("enable",0);v.gdrCycle=WEB_GET_LONG("gdrCycle",0);v.gdrFrames=WEB_GET_LONG("gdrFrames",0);ret=IMP_Encoder_SetGDRCfg(ch,&v);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("channel"),ch,MG_ESC("enable"),v.enable,MG_ESC("gdrCycle"),v.gdrCycle,MG_ESC("gdrFrames"),v.gdrFrames);else web_rpc_rc(r,ret);
}

void RPC_IMP_Encoder_SetPskipCfg(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_SetPskipCfg");
  int ch, op=web_get_op(r,&ch), ret; IMPEncoderPskipCfg v={0};
  long value;
  if(!web_valid_channel(ch,32)||op==0){web_rpc_rc(r,-1);return;}
  if(op==2 && (web_attr_range(r,"enable",0,1,&value)<0 || web_attr_range(r,"pskipMaxFrames",1,65535,&value)<0 || web_attr_range(r,"pskipThr",0,65535,&value)<0)){web_rpc_rc(r,-1);return;}
  ret=IMP_Encoder_GetPskipCfg(ch,&v); if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){v.enable=WEB_GET_LONG("enable",0);v.pskipMaxFrames=WEB_GET_LONG("pskipMaxFrames",0);v.pskipThr=WEB_GET_LONG("pskipThr",0);ret=IMP_Encoder_SetPskipCfg(ch,&v);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("channel"),ch,MG_ESC("enable"),v.enable,MG_ESC("pskipMaxFrames"),v.pskipMaxFrames,MG_ESC("pskipThr"),v.pskipThr);else web_rpc_rc(r,ret);
}

/* FrameSource runtime attributes. Create/Destroy and frame ownership remain
 * outside Web RPC because they are managed by carrier-server threads. */
void RPC_IMP_FrameSource_SetI2dAttr(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_FrameSource_SetI2dAttr");
  int ch, op=web_get_op(r,&ch), ret; IMPFSI2DAttr v={0};
  long value;
  if(!web_valid_channel(ch,32)||op==0){web_rpc_rc(r,-1);return;}
  if(op==2 && (web_attr_range(r,"i2d_enable",0,1,&value)<0 || web_attr_range(r,"flip_enable",0,1,&value)<0 || web_attr_range(r,"mirr_enable",0,1,&value)<0 || web_attr_range(r,"rotate_enable",0,1,&value)<0 || web_attr_range(r,"rotate_angle",0,270,&value)<0 || (value != 0 && value != 90 && value != 180 && value != 270))){web_rpc_rc(r,-1);return;}
  ret=IMP_FrameSource_GetI2dAttr(ch,&v); if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){v.i2d_enable=WEB_GET_LONG("i2d_enable",0);v.flip_enable=WEB_GET_LONG("flip_enable",0);v.mirr_enable=WEB_GET_LONG("mirr_enable",0);v.rotate_enable=WEB_GET_LONG("rotate_enable",0);v.rotate_angle=WEB_GET_LONG("rotate_angle",0);ret=IMP_FrameSource_SetI2dAttr(ch,&v);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("channel"),ch,MG_ESC("i2d_enable"),v.i2d_enable,MG_ESC("flip_enable"),v.flip_enable,MG_ESC("mirr_enable"),v.mirr_enable,MG_ESC("rotate_enable"),v.rotate_enable,MG_ESC("rotate_angle"),v.rotate_angle);else web_rpc_rc(r,ret);
}

void RPC_IMP_FrameSource_SetFrameDepth(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_FrameSource_SetFrameDepth");
  int ch, op=web_get_op(r,&ch), depth=0, ret;
  long value;
  if(!web_valid_channel(ch,32)||op==0){web_rpc_rc(r,-1);return;}
  if(op==2 && web_attr_range(r,"depth",0,255,&value)<0){web_rpc_rc(r,-1);return;}
  ret=IMP_FrameSource_GetFrameDepth(ch,&depth); if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){depth=(int)value;ret=IMP_FrameSource_SetFrameDepth(ch,depth);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("channel"),ch,MG_ESC("depth"),depth);else web_rpc_rc(r,ret);
}

static void web_audio_level(struct mg_rpc_req *r, int kind, const char *api)
{
  web_log_rpc_fields(r, api);
  int dev=(int)WEB_GET_LONG("audioDevId",-1), ch=(int)WEB_GET_LONG("channel",-1), op=web_get_op(r,NULL), value=0, ret;
  if(!web_valid_audio_endpoint(kind, dev, ch)||op==0){web_rpc_rc(r,-1);return;}
  if(kind==0)ret=IMP_AI_GetVol(dev,ch,&value);else if(kind==1)ret=IMP_AO_GetVol(dev,ch,&value);else if(kind==2)ret=IMP_AI_GetGain(dev,ch,&value);else if(kind==3)ret=IMP_AO_GetGain(dev,ch,&value);else if(kind==4)ret=IMP_AI_GetDigitalGain(dev,ch,&value);else ret=IMP_AO_GetDigitalGain(dev,ch,&value);
  if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){long x; long max = kind < 2 ? 120 : (kind < 4 ? 31 : 255); if(web_attr_range(r,"value",kind < 2 ? -30 : 0,max,&x)<0){web_rpc_rc(r,-1);return;} value=x;if(kind==0)ret=IMP_AI_SetVol(dev,ch,value);else if(kind==1)ret=IMP_AO_SetVol(dev,ch,value);else if(kind==2)ret=IMP_AI_SetGain(dev,ch,value);else if(kind==3)ret=IMP_AO_SetGain(dev,ch,value);else if(kind==4)ret=IMP_AI_SetDigitalGain(dev,ch,value);else ret=IMP_AO_SetDigitalGain(dev,ch,value);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("audioDevId"),dev,MG_ESC("channel"),ch,MG_ESC("value"),value);else web_rpc_rc(r,ret);
}
void RPC_IMP_AI_SetVol(struct mg_rpc_req *r){web_audio_level(r,0, "IMP_AI_SetVol");} void RPC_IMP_AO_SetVol(struct mg_rpc_req *r){web_audio_level(r,1, "IMP_AO_SetVol");} void RPC_IMP_AI_SetGain(struct mg_rpc_req *r){web_audio_level(r,2, "IMP_AI_SetGain");} void RPC_IMP_AO_SetGain(struct mg_rpc_req *r){web_audio_level(r,3, "IMP_AO_SetGain");} void RPC_IMP_AI_SetDigitalGain(struct mg_rpc_req *r){web_audio_level(r,4, "IMP_AI_SetDigitalGain");} void RPC_IMP_AO_SetDigitalGain(struct mg_rpc_req *r){web_audio_level(r,5, "IMP_AO_SetDigitalGain");}

void RPC_IMP_AO_QueryChnStat(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_AO_QueryChnStat");
  int dev=(int)WEB_GET_LONG("audioDevId",-1),ch=(int)WEB_GET_LONG("channel",-1);IMPAudioOChnState s={0};
  if(web_get_op(r,NULL)!=1||!web_valid_audio_endpoint(1,dev,ch)||IMP_AO_QueryChnStat(dev,ch,&s)<0){web_rpc_rc(r,-1);return;}
  mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("chnTotalNum"),s.chnTotalNum,MG_ESC("chnFreeNum"),s.chnFreeNum,MG_ESC("chnBusyNum"),s.chnBusyNum);
}

void RPC_IMP_DMIC_SetLevel(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_DMIC_SetLevel");
  int dev=(int)WEB_GET_LONG("dmicDevId",-1),ch=(int)WEB_GET_LONG("channel",-1),op=web_get_op(r,NULL),kind=(int)WEB_GET_LONG("kind",0),v=0,ret;
  if(dev<0||dev>1||ch<0||ch>15||kind<0||kind>1||op==0){web_rpc_rc(r,-1);return;}
  ret=kind?IMP_DMIC_GetGain(dev,ch,&v):IMP_DMIC_GetVol(dev,ch,&v); if(ret<0){web_rpc_rc(r,ret);return;}
  if(op==2){long x; if(web_attr_range(r,"value",kind ? 0 : -30,kind ? 31 : 120,&x)<0){web_rpc_rc(r,-1);return;} v=x;ret=kind?IMP_DMIC_SetGain(dev,ch,v):IMP_DMIC_SetVol(dev,ch,v);}
  if(op==1)mg_rpc_ok(r,"{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",MG_ESC("rc"),0,MG_ESC("attrs"),MG_ESC("dmicDevId"),dev,MG_ESC("channel"),ch,MG_ESC("value"),v);else web_rpc_rc(r,ret);
}

//------------------EEEEEEEEncode--------------------------------
void RPC_IMP_Encoder_SetChnFrmRate(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderFrmRate setFps={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  setFps.frmRateNum = mg_json_get_long(r->frame, "$.params.attrs.fps", -1);

  printf(" channel= %d\n", channel);
  printf("fps = %d\n", setFps.frmRateNum );

  setFps.frmRateDen =1;
  ret = IMP_Encoder_SetChnFrmRate(channel, &setFps);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnFrmRate(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetChnFrmRate(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderFrmRate setFps={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnFrmRate(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_Encoder_GetChnFrmRate(channel, &setFps);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnFrmRate(%d) failed\n", channel);
    goto error;
  }

  printf("aa channel= %d\n", channel);
  printf("frmRateNum = %d\n", setFps.frmRateNum);
  printf("frmRateDen = %d\n", setFps.frmRateDen);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("fps"), setFps.frmRateNum);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_SetGOPSize(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderGOPSizeCfg setGop={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  setGop.gopsize = mg_json_get_long(r->frame, "$.params.attrs.gop", -1);

  printf(" channel= %d\n", channel);
  printf("gop = %d\n", setGop.gopsize );

  ret = IMP_Encoder_SetGOPSize(channel, &setGop);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetGOPSize(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetGOPSize(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderGOPSizeCfg setGop={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetGOPSize(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_Encoder_GetGOPSize(channel, &setGop);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_GetGOPSize(%d) failed\n", channel);
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("gop = %d\n", setGop.gopsize);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("gop"), setGop.gopsize);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_Encoder_SetChnQpBounds(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
 int min_qp = 0;
  int max_qp = 0;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  min_qp = mg_json_get_long(r->frame, "$.params.attrs.minQp", -1);
  max_qp = mg_json_get_long(r->frame, "$.params.attrs.maxQp", -1);


  printf(" channel= %d\n", channel);
  printf("minqp = %d\n", min_qp);
  printf("maxqp = %d\n", max_qp);

  ret = IMP_Encoder_SetChnQpBounds(channel, min_qp, max_qp);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnQpBounds(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetChnQpBounds(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int min_qp = 0;
  int max_qp = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnQpBounds(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }


  IMPEncoderCHNAttr attr={0};
  ret = IMP_Encoder_GetChnAttr(channel, &attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_GetChnAttr(%d) failed\n", channel);
    goto error;
  }

   if(type == PT_H264)
   {
   			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Cbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Cbr.maxQp;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Vbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Vbr.maxQp;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Smart.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Smart.maxQp;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264CVbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264CVbr.maxQp;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264AVbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264AVbr.maxQp;
              break;
          }
          default:
          {
              min_qp = 0;
              max_qp = 51;
              break;
          }
        }
  }
  else
  {
  			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Cbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Cbr.maxQp;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Vbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Vbr.maxQp;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Smart.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Smart.maxQp;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265CVbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265CVbr.maxQp;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265AVbr.minQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265AVbr.maxQp;
              break;
          }
          default:
           {  min_qp = 0;
              max_qp = 51;
              break;
           }
        }
  }

  printf(" channel= %d\n", channel);
  printf("0:jpeg 1:H264 2:H265 type= %d    mode=%d\n", type,attr.rcAttr.attrRcMode.rcMode);
  printf("min_qp = %d\n", min_qp);
  printf("max_qp = %d\n", max_qp);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("minQp"), min_qp,
  MG_ESC("maxQp"), max_qp);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_SetChnQpBoundsPerFrame(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int min_qp = 0;
  int max_qp = 0;
  int minqp_p = 0;
  int maxqp_p = 0;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  min_qp = mg_json_get_long(r->frame, "$.params.attrs.MinQP_I", -1);
  max_qp = mg_json_get_long(r->frame, "$.params.attrs.MaxQP_I", -1);
  //minqp_p = mg_json_get_long(r->frame, "$.params.attrs.MinQP_P", -1);
  //maxqp_p = mg_json_get_long(r->frame, "$.params.attrs.MaxQP_P", -1);
  minqp_p = min_qp;
  maxqp_p = max_qp;

  printf(" channel= %d\n", channel);
  printf("miniqp = %d\n", min_qp);
  printf("maxiqp = %d\n", max_qp);
  printf("minqqp = %d\n", minqp_p);
  printf("maxqqp = %d\n", maxqp_p);


  ret = IMP_Encoder_SetChnQpBoundsPerFrame(channel, min_qp, max_qp, minqp_p, maxqp_p);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnQpBoundsPerFrame(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetChnQpBoundsPerFrame(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int min_qp = 0;
  int max_qp = 0;
  int minqp_p = 0;
  int maxqp_p = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnQpBoundsPerFrame(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }


  IMPEncoderCHNAttr attr;
  ret = IMP_Encoder_GetChnAttr(channel, &attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_GetChnAttr(%d) failed\n", channel);
    goto error;
  }

   if(type == PT_H264)
   {
   			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Cbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Cbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH264Cbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH264Cbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Vbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Vbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH264Vbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH264Vbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264Smart.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264Smart.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH264Smart.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH264Smart.maxPQp;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264CVbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264CVbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH264CVbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH264CVbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH264AVbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH264AVbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH264AVbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH264AVbr.maxPQp;
              break;
          }
          default:
           {  min_qp = 0;
              max_qp = 51;
              //minqp_p = 0;
              //maxqp_p = 51;
              break;
           }
        }
  }
  else
  {
  			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Cbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Cbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH265Cbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH265Cbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Vbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Vbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH265Vbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH265Vbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265Smart.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265Smart.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH265Smart.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH265Smart.maxPQp;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265CVbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265CVbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH265CVbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH265CVbr.maxPQp;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              min_qp = attr.rcAttr.attrRcMode.attrH265AVbr.minIQp;
              max_qp = attr.rcAttr.attrRcMode.attrH265AVbr.maxIQp;
              //minqp_p = attr.rcAttr.attrRcMode.attrH265AVbr.minPQp;
              //maxqp_p = attr.rcAttr.attrRcMode.attrH265AVbr.maxPQp;
              break;
          }
          default:
           {  min_qp = 0;
              max_qp = 51;
              minqp_p = 0;
              maxqp_p = 51;
              break;
           }
        }
  }

  minqp_p = min_qp;
  maxqp_p = max_qp;

  printf("0:jpeg 1:H264 2:H265 type= %d    mode=%d\n", type,attr.rcAttr.attrRcMode.rcMode);
  printf(" channel= %d\n", channel);
  printf("min_iqp = %d\n", min_qp);
  printf("max_iqp = %d\n", max_qp);
  printf("min_qqp = %d\n", minqp_p);
  printf("max_qqp = %d\n", maxqp_p);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("MinQP_I"), min_qp,
  MG_ESC("MaxQP_I"), max_qp,
  MG_ESC("MinQP_P"), minqp_p,
  MG_ESC("MaxQP_P"), maxqp_p);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_Encoder_SetChnMaxPictureSize(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int MaxPictureSize_I = 0;
  int MaxPictureSize_P = 0;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  MaxPictureSize_I = mg_json_get_long(r->frame, "$.params.attrs.MaxPictureSize_I", -1);
  MaxPictureSize_P = mg_json_get_long(r->frame, "$.params.attrs.MaxPictureSize_P", -1);


  printf(" channel= %d\n", channel);
  printf("MaxPictureSize_I = %d\n", MaxPictureSize_I);
  printf("MaxPictureSize_P = %d\n", MaxPictureSize_P);

  ret = IMP_Encoder_SetChnMaxPictureSize(channel, MaxPictureSize_I, MaxPictureSize_P);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnMaxPictureSize(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetChnMaxPictureSize(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int maxIPictureSize = 0;
  int MaxPictureSize_P = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnMaxPictureSize(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }


  IMPEncoderCHNAttr attr;
  ret = IMP_Encoder_GetChnAttr(channel, &attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_GetChnAttr(%d) failed\n", channel);
    goto error;
  }

   if(type == PT_H264)
   {
   			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH264Cbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH264Cbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH264Vbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH264Vbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH264Smart.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH264Smart.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH264CVbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH264CVbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH264AVbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH264AVbr.maxPPictureSize;
              break;
          }
          default:
           {  maxIPictureSize = 0;
              MaxPictureSize_P = 51;
              break;
           }
        }
  }
  else
  {
  			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH265Cbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH265Cbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH265Vbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH265Vbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH265Smart.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH265Smart.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH265CVbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH265CVbr.maxPPictureSize;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              maxIPictureSize = attr.rcAttr.attrRcMode.attrH265AVbr.maxIPictureSize;
              MaxPictureSize_P = attr.rcAttr.attrRcMode.attrH265AVbr.maxPPictureSize;
              break;
          }
          default:
           {  maxIPictureSize = 0;
              MaxPictureSize_P = 51;
              break;
           }
        }
  }
  printf("0:jpeg 1:H264 2:H265 type= %d    mode=%d\n", type,attr.rcAttr.attrRcMode.rcMode);
  printf(" channel= %d\n", channel);
  printf("maxIPictureSize = %d\n", maxIPictureSize);
  printf("maxPPictureSize = %d\n", MaxPictureSize_P);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("MaxPictureSize_I"), maxIPictureSize,
  MG_ESC("MaxPictureSize_P"), MaxPictureSize_P);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_Encoder_SetChnBitRate(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int bitrate = 0;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  bitrate = mg_json_get_long(r->frame, "$.params.attrs.bitrate", -1);

  printf(" channel= %d\n", channel);
  printf("bitrate = %d\n", bitrate);


  ret = IMP_Encoder_SetChnBitRate(channel, bitrate, bitrate);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_SetChnBitRate(%d) failed\n", channel);
    goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetChnBitRate(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int outBitRate = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetChnBitRate(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }


  IMPEncoderCHNAttr attr;
  ret = IMP_Encoder_GetChnAttr(channel, &attr);
  if (ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_Encoder_GetChnAttr(%d) failed\n", channel);
    goto error;
  }

   if(type == PT_H264)
   {
   			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH264Cbr.outBitRate;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH264Vbr.maxBitRate;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH264Smart.maxBitRate;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH264CVbr.maxBitRate;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH264AVbr.maxBitRate;
              break;
          }
          default:
           {
              outBitRate = 0;
              break;
           }
        }
  }
  else
  {
  			switch (attr.rcAttr.attrRcMode.rcMode)
        {
          case ENC_RC_MODE_FIXQP:
					break;
          case ENC_RC_MODE_CBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH265Cbr.outBitRate;
              break;
          }
          case ENC_RC_MODE_VBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH265Vbr.maxBitRate;
              break;
          }
          case ENC_RC_MODE_SMART:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH265Smart.maxBitRate;
              break;
          }
          case ENC_RC_MODE_CVBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH265CVbr.maxBitRate;
              break;
          }
          case ENC_RC_MODE_AVBR:
          {
              outBitRate = attr.rcAttr.attrRcMode.attrH265AVbr.maxBitRate;
              break;
          }
          default:
          {
            outBitRate = 0;
            break;
          }
        }
  }
 printf("0:jpeg 1:H264 2:H265 type= %d\n", type);
  printf(" channel= %d\n", channel);
  printf("outBitRate = %d\n", outBitRate);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("bitrate"), outBitRate);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


#ifdef CARRIER_ENABLE_WEB_DEBUG_TOOLS
#define BUFFER_SIZE 4096
#define DEBUG_OUTPUT_LIMIT (1024U * 1024U)
#define LOGCAT_LINE_COUNT 20

static char *read_command_output(const char *cmd)
{
    FILE *pipe = NULL;
    char *output = NULL;
    size_t output_size = 0;
    size_t output_used = 0;
    char buffer[BUFFER_SIZE];

    if (cmd == NULL) return NULL;
    pipe = popen(cmd, "r");
    if (pipe == NULL) {
        perror("popen failed");
        return NULL;
    }

    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        size_t len = strlen(buffer);
        size_t required;
        size_t new_size;
        char *temp;

        if (output_used + len >= DEBUG_OUTPUT_LIMIT) {
            len = DEBUG_OUTPUT_LIMIT - output_used - 1;
        }
        required = output_used + len + 1;
        if (required > output_size) {
            new_size = output_size ? output_size * 2 : BUFFER_SIZE;
            if (new_size < required) new_size = required;
            if (new_size > DEBUG_OUTPUT_LIMIT) new_size = DEBUG_OUTPUT_LIMIT;
            temp = realloc(output, new_size);
            if (temp == NULL) {
                perror("realloc failed");
                free(output);
                pclose(pipe);
                return NULL;
            }
            output = temp;
            output_size = new_size;
        }
        memcpy(output + output_used, buffer, len);
        output_used += len;
    }
    pclose(pipe);

    if (output == NULL) {
        output = malloc(1);
        if (output == NULL) return NULL;
    }
    output[output_used] = '\0';
    return output;
}

static int impdbg_option_is_safe(const char *input)
{
    const unsigned char *p = (const unsigned char *) input;
    if (p == NULL || *p == '\0') return 0;
    if (p[0] == '-' && p[1] == '-') p += 2;
    if (*p == '\0') return 0;
    while (*p != '\0') {
        if (!(isalnum(*p) || *p == '_' || *p == '-')) return 0;
        ++p;
    }
    return 1;
}

static char *get_impdbg_info(const char *input)
{
    char cmd[256] = {0};
    char option_buf[96] = {0};
    const char *option = input;
    size_t option_len = 0;
    while (option != NULL && isspace((unsigned char)*option)) ++option;
    if (option != NULL) {
      option_len = strlen(option);
      while (option_len > 0 && isspace((unsigned char)option[option_len - 1])) --option_len;
    }
    if(option != NULL && option_len != 0)
    {
      if (option_len >= sizeof(option_buf)) return NULL;
      memcpy(option_buf, option, option_len);
      option_buf[option_len] = '\0';
      if (option_buf[0] == '-' && option_buf[1] == '-') {
        memmove(option_buf, option_buf + 2, option_len - 1);
      }
      if (!impdbg_option_is_safe(option_buf) ||
          snprintf(cmd, sizeof(cmd), CARRIER_IMPDBG_PATH " --%s 2>&1", option_buf) >= (int) sizeof(cmd)) {
        return NULL;
      }
    }
    else
    {
      snprintf(cmd, sizeof(cmd), CARRIER_IMPDBG_PATH " --enc_info 2>&1; "
               CARRIER_IMPDBG_PATH " --fs_info 2>&1; "
               CARRIER_IMPDBG_PATH " --system_info 2>&1");
    }
    printf("+++ %s +++\n",cmd);
    return read_command_output(cmd);
}

void RPC_IMPDBG(struct mg_rpc_req *r)
{
  //long long id = 0;
  char *op = NULL;
  char *output = NULL;
  char *option=NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");

  if(op != NULL && strcmp(op, "GET") == 0)
  {
    option = mg_json_get_str(r->frame, "$.params.attrs.option");
    if(option)
    {
      output =get_impdbg_info(option);
    }
  }
  else
  {
    mg_rpc_err(r, -2, "{\"rc\":-1, \"msg\":\"call failed\"}");
    free(op);
    free(option);
    return;
  }

  if(output ==NULL)
  {
    mg_rpc_err(r, -3, "{\"rc\":-1, \"msg\":\"call failed\"}");
    free(op);
    free(option);
    return;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("result"), MG_ESC(output)
  );

  free(op);
  free(option);
  free(output);
  return;

}
#endif

void RPC_IMP_Encoder_SetJpegQp(struct mg_rpc_req *r)
{
  web_log_rpc_fields(r, "IMP_Encoder_SetJpegQp");
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int jpegqp = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  { long channel_value, qp_value; if (web_get_op(r, NULL) != 2 || web_attr_range(r, "channel", 0, 31, &channel_value) < 0 || web_attr_range(r, "jpegqp", 1, 98, &qp_value) < 0) { web_rpc_rc(r, -1); return; } channel = (int)channel_value; jpegqp = (int)qp_value; }

  printf(" channel= %d\n", channel);
  printf("jpegqp = %d\n", jpegqp );
  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }
  if(type != PT_JPEG) {
    mg_rpc_err(r, -1, "{\"rc\":-1,\"msg\":\"channel is not JPEG\"}"); free(op); return;
  }
  {
    ret = IMP_Encoder_SetJpegQp(channel, jpegqp);
    if (ret < 0)
    {
      IMP_LOG_ERR(TAG, "IMP_Encoder_SetJpegQp(%d) failed\n", channel);
      goto error;
    }
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;


error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_Encoder_GetJpegQp(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int jpegqp = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_Encoder_SetJpegQp(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  IMPPayloadType type={0};
  ret = IMP_Encoder_GetChnEncType(channel, &type);
  if (ret < 0) {
    goto error;
  }
  if(type == PT_JPEG)
  {
    ret = IMP_Encoder_GetJpegQp(channel, &jpegqp);
    if (ret < 0)
    {
      IMP_LOG_ERR(TAG, "IMP_Encoder_GetJpegQp(%d) failed\n", channel);
      goto error;
    }
  }
  else{
    jpegqp = 0;
  }

  printf(" channel= %d\n", channel);
  printf("jpegqp = %d\n", jpegqp);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("jpegqp"), jpegqp);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


#ifdef CARRIER_ENABLE_WEB_DEBUG_TOOLS
static char *get_logcat_info(void)
{
    char *all_output = read_command_output(CARRIER_LOGCAT_PATH " -t 20 2>&1");
    char *output;
    char *start;
    char *cursor;
    size_t len;
    int line_count = 0;

    if (all_output == NULL) return NULL;
    start = all_output + strlen(all_output);
    cursor = start;
    while (cursor > all_output && line_count <= LOGCAT_LINE_COUNT) {
        --cursor;
        if (*cursor == '\n') {
            ++line_count;
            if (line_count > LOGCAT_LINE_COUNT) {
                start = cursor + 1;
                break;
            }
        }
    }
    if (cursor == all_output) start = all_output;
    len = strlen(start);
    output = malloc(len + 1);
    if (output != NULL) memcpy(output, start, len + 1);
    free(all_output);
    return output;
}
void RPC_LOGCAT(struct mg_rpc_req *r)
{
  char *op = NULL;
  char *output = NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");

  if (op == NULL || strcmp(op, "GET") != 0) {
    mg_rpc_err(r, -2, "{\"rc\":-1, \"msg\":\"call failed\"}");
    free(op);
    return;
  }

  output =get_logcat_info();
  if(output ==NULL)
  {
    mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
    free(op);
    return;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("result"), MG_ESC(output)
  );

  free(op);
  free(output);
  return;

}
#endif


static void TextDataFill(void * data, int stride_chars, int len, char * DataStr)
{
    int i, j;
    int penpos_t = 0;
    if (data == NULL || DataStr == NULL || stride_chars <= 0 || len <= 0)
        return;
    for (i = 0; i < len; i++) {
        int glyph_index = -1;
        if (DataStr[i] >= '0' && DataStr[i] <= '9')
            glyph_index = DataStr[i] - '0';
        else if (DataStr[i] == '-')
            glyph_index = 10;
        else if (DataStr[i] == ' ')
            glyph_index = 11;
        else if (DataStr[i] == ':')
            glyph_index = 12;
        else if (DataStr[i] == '.')
            glyph_index = 13;
        else if (DataStr[i] >= 'A' && DataStr[i] <= 'Z')
            glyph_index = 14 + (DataStr[i] - 'A');
        else if (DataStr[i] >= 'a' && DataStr[i] <= 'z')
            glyph_index = 40 + (DataStr[i] - 'a');
        if (glyph_index < 0 || glyph_index >= 66)
            continue;
        void *dataData = (void *)gBgramap[glyph_index].pdata;
        int fontadv = (int)gBgramap[glyph_index].width;
        if (dataData == NULL || fontadv <= 0)
            continue;
        for (j = 0; j < gBgramapHight; j++) {
            memcpy((void *)((uint32_t *)data + j * stride_chars * gBgramapWidthMax + penpos_t),
                    (void *)((uint32_t *)dataData + j * fontadv),
                    fontadv * sizeof(uint32_t));
        }
        penpos_t += fontadv;
    }
}

#define WEB_ISP_OSD_CHANNELS 4
#define WEB_ISP_OSD_LINE_BASE 4
#define WEB_ISP_OSD_LINE_LIMIT 16
#define WEB_ISP_OSD_COVER_PINUM 3
#define WEB_ISP_OSD_TEXT_LIMIT 55

/* ISP OSD blocks 0..3 and picture group 0/1 are owned by carrier-server.
 * Web controls use a documented, separate range and one dedicated cover
 * slot so Web API writes cannot overwrite the runtime OSD. */
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_web_isp_osd_stringhandle[WEB_ISP_OSD_CHANNELS] = {-1, -1, -1, -1};
static int g_web_isp_osd_line_count[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static int g_web_isp_osd_window_count[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static int g_web_isp_osd_cover_enabled[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static int g_web_isp_osd_text_chars[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static char mg_text[WEB_ISP_OSD_CHANNELS][64] = {{0}};
static unsigned int g_web_isp_osd_request_hash[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static size_t g_web_isp_osd_request_len[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};
static int g_web_isp_osd_request_valid[WEB_ISP_OSD_CHANNELS] = {0, 0, 0, 0};

static int web_isp_osd_channel_valid(int channel)
{
  return channel >= 0 && channel < WEB_ISP_OSD_CHANNELS;
}

static int web_isp_osd_clamp_text(char *text)
{
  size_t length;
  if (text == NULL)
    return -1;
  length = strlen(text);
  if (length > WEB_ISP_OSD_TEXT_LIMIT) {
    text[WEB_ISP_OSD_TEXT_LIMIT] = '\0';
    length = WEB_ISP_OSD_TEXT_LIMIT;
  }
  return (int)length;
}

static int web_isp_osd_width(int channel)
{
  switch (channel) {
    case 0: return gconf_Main_VideoWidth;
    case 1: return gconf_Sec_Main_VideoWidth;
    case 2: return gconf_Thr_Main_VideoWidth;
    case 3: return gconf_Fou_Main_VideoWidth;
    default: return 0;
  }
}

static int web_isp_osd_height(int channel)
{
  switch (channel) {
    case 0: return gconf_Main_VideoHeight;
    case 1: return gconf_Sec_Main_VideoHeight;
    case 2: return gconf_Thr_Main_VideoHeight;
    case 3: return gconf_Fou_Main_VideoHeight;
    default: return 0;
  }
}

static int web_isp_osd_clamp_pos(int value, int limit)
{
  if (limit <= 0)
    return 0;
  if (value < 0)
    return 0;
  return value >= limit ? limit - 1 : value;
}

static int web_isp_osd_clamp_extent_pos(int value, int extent, int limit)
{
  int max_pos = limit - extent;
  if (max_pos < 0)
    max_pos = 0;
  if (value < 0)
    return 0;
  return value > max_pos ? max_pos : value;
}

static void web_isp_osd_fit_rect(int requested_pos, int requested_size,
  int limit, int minimum, int *pos, int *size)
{
  int fitted_size;
  int fitted_pos;
  if (limit <= 0 || pos == NULL || size == NULL) {
    if (pos != NULL) *pos = 0;
    if (size != NULL) *size = 0;
    return;
  }
  if (minimum < 1)
    minimum = 1;
  if (minimum > limit)
    minimum = limit;
  fitted_size = requested_size;
  if (fitted_size < minimum)
    fitted_size = minimum;
  if (fitted_size > limit)
    fitted_size = limit;
  fitted_pos = requested_pos;
  if (fitted_pos < 0)
    fitted_pos = 0;
  if (fitted_pos > limit - fitted_size)
    fitted_pos = limit - fitted_size;
  *pos = fitted_pos;
  *size = fitted_size;
}

static unsigned int web_isp_osd_request_hash(const char *data, size_t length)
{
  unsigned int hash = 2166136261u;
  size_t i;
  for (i = 0; i < length; ++i) {
    hash ^= (unsigned char)data[i];
    hash *= 16777619u;
  }
  return hash;
}

static void web_isp_osd_disable_draw_block(int channel, int pinum, int type)
{
  IMPOSDRgnAttr attr;
  if (!web_isp_osd_channel_valid(channel))
    return;
  memset(&attr, 0, sizeof(attr));
  attr.type = type;
  if (type == OSD_REG_ISP_COVER) {
    attr.osdispdraw.stCoverAttr.chx = 0;
    attr.osdispdraw.stCoverAttr.pinum = pinum;
    attr.osdispdraw.stCoverAttr.mask_en = 0;
  } else {
    attr.osdispdraw.stDrawAttr.pinum = pinum;
    attr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_LINE;
    attr.osdispdraw.stDrawAttr.cfg.line.enable = 0;
  }
  (void)IMP_OSD_SetRgnAttr_ISP(channel, &attr, 0);
}
void RPC_ISP_OSD(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPOSDRgnAttr rIspOsdAttr={0};
  int line_num = 0;
  int i = 0;
  int window_num = 0;
  int cover_num = 0;
  int frame_width;
  int frame_height;
  unsigned int request_hash;
  size_t request_len;
  struct mg_str attrs;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (!web_isp_osd_channel_valid(channel)) {
    IMP_LOG_ERR(TAG, "RPC ISP OSD channel %d is outside 0..%d\n",
      channel, WEB_ISP_OSD_CHANNELS - 1);
    goto err;
  }
  attrs = mg_json_get_tok(r->frame, "$.params.attrs");
  if (attrs.buf == NULL || attrs.len == 0)
    goto err;
  /* JSON-RPC id changes on every request. Hash only attrs so an identical
   * OSD configuration does not trigger SDK updates again. */
  request_hash = web_isp_osd_request_hash(attrs.buf, attrs.len);
  request_len = attrs.len;
  frame_width = web_isp_osd_width(channel);
  frame_height = web_isp_osd_height(channel);
  if (frame_width <= 0 || frame_height <= 0)
    goto err;
  /* Include the active layout in the signature so a resolution change
   * invalidates an otherwise identical Web request. */
  request_hash ^= (unsigned int)frame_width * 16777619u;
  request_hash ^= (unsigned int)frame_height * 2166136261u;
  pthread_mutex_lock(&mutex);

  if (g_web_isp_osd_request_valid[channel] &&
      g_web_isp_osd_request_hash[channel] == request_hash &&
      g_web_isp_osd_request_len[channel] == request_len) {
    pthread_mutex_unlock(&mutex);
    mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
    free(op);
    return;
  }


  line_num = mg_json_get_long(r->frame, "$.params.attrs.line_num", 0);
  window_num = mg_json_get_long(r->frame, "$.params.attrs.wind_num", 0);
  cover_num = mg_json_get_long(r->frame, "$.params.attrs.cover_num", 0);
  if (line_num < 0 || window_num < 0 || cover_num < 0 ||
      line_num + window_num > WEB_ISP_OSD_LINE_LIMIT || cover_num > 1)
    goto err_locked;

  for (i=0; i<line_num; i++)
  {
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.enable = mg_json_get_long(r->frame, "$.params.attrs.line_enable",-1);
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx = web_isp_osd_clamp_pos(
      mg_json_get_long(r->frame, "$.params.attrs.l_start_x",-1) + 50*i, frame_width);
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty = web_isp_osd_clamp_pos(
      mg_json_get_long(r->frame, "$.params.attrs.l_start_y",-1), frame_height);
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx = web_isp_osd_clamp_pos(
      mg_json_get_long(r->frame, "$.params.attrs.l_end_x",-1) + 50*i, frame_width);
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy = web_isp_osd_clamp_pos(
      mg_json_get_long(r->frame, "$.params.attrs.l_end_y",-1), frame_height);
    if (rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx <
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx)
      rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx =
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx;
    if (rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy <
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty)
      rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy =
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty;
    if (rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.enable &&
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx ==
          rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx &&
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty ==
          rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy) {
      if (rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx + 1 < frame_width)
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx++;
      else if (rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy + 1 < frame_height)
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy++;
      else
        rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.enable = 0;
    }

    rIspOsdAttr.type = OSD_REG_ISP_LINE_RECT;
    rIspOsdAttr.osdispdraw.stDrawAttr.pinum = WEB_ISP_OSD_LINE_BASE + i;
    rIspOsdAttr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_LINE;
    rIspOsdAttr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.y_value = 255;
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.u_value = 0;
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.color.ayuv.v_value = 0;
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.width = 5;
    rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.alpha = 4; /*The range is [0,4], the smaller the value, the more transparent.*/


    ret = IMP_OSD_SetRgnAttr_ISP(channel, &rIspOsdAttr, 0);
    if(ret < 0){
        IMP_LOG_ERR(TAG, "%s, IMP_ISP_SetDrawAttr error,check param\n", __func__);
        goto err_locked;
    }
  }

for(i=0;i<window_num;i++)
{
  int window_left;
  int window_top;
  int window_width;
  int window_height;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.enable = mg_json_get_long(r->frame, "$.params.attrs.wind_enable",-1);
  web_isp_osd_fit_rect(
    (int)(mg_json_get_long(r->frame, "$.params.attrs.w_left",-1) + i *
      mg_json_get_long(r->frame, "$.params.attrs.w_width",-1) + 10*i),
    (int)mg_json_get_long(r->frame, "$.params.attrs.w_width",-1), frame_width, 2,
    &window_left, &window_width);
  web_isp_osd_fit_rect(
    (int)mg_json_get_long(r->frame, "$.params.attrs.w_top",-1),
    (int)mg_json_get_long(r->frame, "$.params.attrs.w_height",-1), frame_height, 2,
    &window_top, &window_height);
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.left = window_left;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.top = window_top;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.width = window_width;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.height = window_height;

  rIspOsdAttr.type = OSD_REG_ISP_LINE_RECT;
  rIspOsdAttr.osdispdraw.stDrawAttr.pinum = WEB_ISP_OSD_LINE_BASE + line_num + i;
  rIspOsdAttr.osdispdraw.stDrawAttr.msk_size = 20;
  rIspOsdAttr.osdispdraw.stDrawAttr.type = IMP_ISP_DRAW_WIND;
  rIspOsdAttr.osdispdraw.stDrawAttr.color_type = IMPISP_MASK_TYPE_YUV;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.y_value = 0;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.u_value = 255;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.color.ayuv.v_value = 0;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.line_width = 3;
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.alpha = 4; /*range:[0,4]*/
  rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.msk_en = 1;


  ret = IMP_OSD_SetRgnAttr_ISP(channel, &rIspOsdAttr, 0);
  if(ret < 0){
      IMP_LOG_ERR(TAG, "%s, IMP_ISP_SetDrawAttr error,check param\n", __func__);
      goto err_locked;
  }
}

if (cover_num > 0)
{
  int cover_left;
  int cover_top;
  int cover_width;
  int cover_height;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_en = mg_json_get_long(r->frame, "$.params.attrs.cover_enable",-1);
  web_isp_osd_fit_rect((int)mg_json_get_long(r->frame, "$.params.attrs.c_left",-1),
    (int)mg_json_get_long(r->frame, "$.params.attrs.c_width",-1), frame_width, 2,
    &cover_left, &cover_width);
  web_isp_osd_fit_rect((int)mg_json_get_long(r->frame, "$.params.attrs.c_top",-1),
    (int)mg_json_get_long(r->frame, "$.params.attrs.c_height",-1), frame_height, 2,
    &cover_top, &cover_height);
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_left = cover_left;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_top = cover_top;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_width = cover_width;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_height = cover_height;

  rIspOsdAttr.type = OSD_REG_ISP_COVER;
  rIspOsdAttr.osdispdraw.stCoverAttr.chx = 0;
  rIspOsdAttr.osdispdraw.stCoverAttr.pinum = WEB_ISP_OSD_COVER_PINUM;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_type = IMPISP_MASK_TYPE_RGB;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_value.argb.r_value = 0;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_value.argb.g_value = 0;
  rIspOsdAttr.osdispdraw.stCoverAttr.mask_value.argb.b_value = 255;


  ret = IMP_OSD_SetRgnAttr_ISP(channel, &rIspOsdAttr, 0);
  if(ret < 0){
      IMP_LOG_ERR(TAG, "%s, IMP_ISP_Tuning_SetMask error,check param\n", __func__);
      goto err_locked;
  }
}

/* Clear stale Web draw slots while leaving carrier-owned slots 0..3 intact. */
for (i = line_num + window_num; i < g_web_isp_osd_line_count[channel]; ++i)
  web_isp_osd_disable_draw_block(channel, WEB_ISP_OSD_LINE_BASE + i,
    OSD_REG_ISP_LINE_RECT);
g_web_isp_osd_line_count[channel] = line_num + window_num;
g_web_isp_osd_window_count[channel] = window_num;
if (cover_num == 0 && g_web_isp_osd_cover_enabled[channel])
  web_isp_osd_disable_draw_block(channel, WEB_ISP_OSD_COVER_PINUM,
    OSD_REG_ISP_COVER);
g_web_isp_osd_cover_enabled[channel] = cover_num > 0;

  IMPIspOsdAttrAsm stISPOSDAsm={0};
  int text_chars = frame_width / gBgramapWidthMax;
  if (text_chars < 1)
    text_chars = 1;
  if (text_chars > WEB_ISP_OSD_TEXT_LIMIT)
    text_chars = WEB_ISP_OSD_TEXT_LIMIT;
  if (g_web_isp_osd_stringhandle[channel] >= 0 &&
      g_web_isp_osd_text_chars[channel] != text_chars) {
    (void)IMP_ISP_Tuning_ShowOsdRgn(channel,
      g_web_isp_osd_stringhandle[channel], 0);
    (void)IMP_ISP_Tuning_DestroyOsdRgn(channel,
      g_web_isp_osd_stringhandle[channel]);
    g_web_isp_osd_stringhandle[channel] = -1;
    g_web_isp_osd_text_chars[channel] = 0;
  }
  if (g_web_isp_osd_stringhandle[channel] < 0)
    g_web_isp_osd_stringhandle[channel] = IMP_ISP_Tuning_CreateOsdRgn(channel, NULL);
  if (g_web_isp_osd_stringhandle[channel] < 0)
  {
    IMP_LOG_ERR(TAG, "[%s][%d]IMP_ISP_Tuning_CreateOsdRgn err\n", __func__, __LINE__);
    goto err_locked;
  }
  char  *text= mg_json_get_str(r->frame, "$.params.attrs.text");
  if (text == NULL)
    text = strdup("");
  web_isp_osd_clamp_text(text);
  if ((int)strlen(text) > text_chars)
    text[text_chars] = '\0';
  stISPOSDAsm.stsinglepicAttr.pic.osd_enable =
    mg_json_get_long(r->frame, "$.params.attrs.text_enable",0) ? 1 : 0;
  stISPOSDAsm.stsinglepicAttr.pic.osd_left = web_isp_osd_clamp_extent_pos(
    mg_json_get_long(r->frame, "$.params.attrs.t_left",0),
    text_chars * gBgramapWidthMax, frame_width);
  stISPOSDAsm.stsinglepicAttr.pic.osd_top = web_isp_osd_clamp_extent_pos(
    mg_json_get_long(r->frame, "$.params.attrs.t_top",-1),
    gBgramapHight, frame_height);

  {
    size_t text_len = strlen(text);
    if (text_len > (size_t)text_chars) {
      text[text_chars] = '\0';
      text_len = (size_t)text_chars;
    }
  }
  strncpy(mg_text[channel], text, sizeof(mg_text[channel]) - 1);
  mg_text[channel][sizeof(mg_text[channel]) - 1] = '\0';

  int size = text_chars * gBgramapHight * gBgramapWidthMax * sizeof(uint32_t);
  void *data = malloc(size);
  if(data == NULL)
  {
    free(text);
    goto err_locked;
  }
  memset(data, 0, size);
  TextDataFill(data, text_chars, strlen(text), text);


  stISPOSDAsm.type = ISP_OSD_REG_PIC;
  stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_argb_type = IMP_ISP_ARGB_TYPE_BGRA;
  stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_pixel_alpha_disable = IMPISP_TUNING_OPS_MODE_DISABLE;
  stISPOSDAsm.stsinglepicAttr.pic.pinum = g_web_isp_osd_stringhandle[channel];
  stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_group = 1;
  stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_overlap = 0;
  stISPOSDAsm.stsinglepicAttr.pic.osd_width = gBgramapWidthMax * text_chars;
  stISPOSDAsm.stsinglepicAttr.pic.osd_height = gBgramapHight;
  stISPOSDAsm.stsinglepicAttr.pic.osd_image = (char *)data;
  stISPOSDAsm.stsinglepicAttr.chnOSDAttr.osd_type = IMP_ISP_PIC_ARGB_8888;
  stISPOSDAsm.stsinglepicAttr.pic.osd_stride = gBgramapWidthMax * text_chars * 4;

  ret = IMP_ISP_Tuning_SetOsdRgnAttr(channel, g_web_isp_osd_stringhandle[channel], &stISPOSDAsm);
  free(text);
  if (ret < 0){
      IMP_LOG_ERR(TAG, "IMP_OSD_SetRgnAttr_PicISP error [%d]\n",__LINE__);
      free(data);
      goto err_locked;
  }
  g_web_isp_osd_text_chars[channel] = text_chars;
  ret = IMP_ISP_Tuning_ShowOsdRgn(channel, g_web_isp_osd_stringhandle[channel],
    stISPOSDAsm.stsinglepicAttr.pic.osd_enable ? 1 : 0);
  free(data);
  if (ret < 0){
      IMP_LOG_ERR(TAG, "IMP_OSD_ShowRgn_ISP error\n");
      goto err_locked;
  }
  g_web_isp_osd_request_hash[channel] = request_hash;
  g_web_isp_osd_request_len[channel] = request_len;
  g_web_isp_osd_request_valid[channel] = 1;
  pthread_mutex_unlock(&mutex);
  mg_rpc_ok(r, "{%m:%d}",MG_ESC("rc"), 0);
  free(op);
  return;
err:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
err_locked:
  pthread_mutex_unlock(&mutex);
  goto err;

}

void RPC_ISP_GET_OSD(struct mg_rpc_req *r)
{
//long long id = 0;
int channel = 0;
char *op = NULL;
int ret = 0;
IMPOSDRgnAttr rIspOsdAttr={0};
IMPIspOsdAttrAsm stISPOSDAsm={0};
int bshow=0;
MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
//id = mg_json_get_long(r->frame, "$.id", 0);
op = mg_json_get_str(r->frame, "$.params.op");
channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


if (op != NULL && strcmp(op, "SET") == 0) {
  free(op);
  return RPC_ISP_OSD(r);
}
if (op == NULL || strcmp(op, "GET") != 0 || !web_isp_osd_channel_valid(channel))
{

  goto err;
}

pthread_mutex_lock(&mutex);

ret = IMP_OSD_GetRgnAttr_ISP(channel, &rIspOsdAttr, &bshow);
if(ret < 0){
    IMP_LOG_ERR(TAG, "%s, IMP_OSD_GetRgnAttr_ISP error,check param\n", __func__);
    goto err_locked_get;
}
#if 1
printf("web ISP OSD string handle: %d\n", g_web_isp_osd_stringhandle[channel]);
if (g_web_isp_osd_stringhandle[channel] >= 0)
{

  #if 1
  ret = IMP_ISP_Tuning_GetOsdRgnAttr(channel, g_web_isp_osd_stringhandle[channel], &stISPOSDAsm);
  if (ret < 0){
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetOsdRgnAttra error [%d]\n",__LINE__);
      goto err_locked_get;
  }
  #endif
}
else
{
  stISPOSDAsm.stsinglepicAttr.pic.osd_enable = 0;
  stISPOSDAsm.stsinglepicAttr.pic.osd_left = 0;
  stISPOSDAsm.stsinglepicAttr.pic.osd_top = 0;
}
#endif

printf("line_enable: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.enable);
printf("line_startx: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx);
printf("line_starty: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty);
printf("line_endx: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx);
printf("line_endy: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy);

printf("wind_enable: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.enable);
printf("wind_left: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.left);
printf("wind_top: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.top);
printf("wind_width: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.width);
printf("wind_height: %d\n", rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.height);

printf("cover_enable: %d\n", rIspOsdAttr.osdispdraw.stCoverAttr.mask_en);
printf("cover_left: %d\n", rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_left);
printf("cover_top: %d\n", rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_top);
printf("cover_width: %d\n", rIspOsdAttr.osdispdraw.stCoverAttr.mask_width);
printf("cover_height: %d\n", rIspOsdAttr.osdispdraw.stCoverAttr.mask_height);

printf("tetx enable: %d\n", stISPOSDAsm.stsinglepicAttr.pic.osd_enable);
printf("left: %d\n", stISPOSDAsm.stsinglepicAttr.pic.osd_left);
printf("top: %d\n", stISPOSDAsm.stsinglepicAttr.pic.osd_top);
printf("channel: %d\n", channel);

 mg_rpc_ok(r, "{%m:%d, %m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%m,%m:%d,%m:%d}}",
    MG_ESC("rc"), 0,MG_ESC("attrs"),
    MG_ESC("channel"), channel,
    MG_ESC("line_enable"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.enable,
    MG_ESC("l_start_x"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.startx,
    MG_ESC("l_start_y"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.starty,
    MG_ESC("l_end_x"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endx,
    MG_ESC("l_end_y"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.line.endy,
    MG_ESC("wind_enable"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.enable,
    MG_ESC("w_left"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.left,
    MG_ESC("w_top"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.top,
    MG_ESC("w_width"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.width,
    MG_ESC("w_height"), rIspOsdAttr.osdispdraw.stDrawAttr.cfg.wind.height,
    MG_ESC("cover_enable"), rIspOsdAttr.osdispdraw.stCoverAttr.mask_en,
    MG_ESC("c_left"), rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_left,
    MG_ESC("c_top"), rIspOsdAttr.osdispdraw.stCoverAttr.mask_pos_top,
    MG_ESC("c_width"), rIspOsdAttr.osdispdraw.stCoverAttr.mask_width,
    MG_ESC("c_height"), rIspOsdAttr.osdispdraw.stCoverAttr.mask_height,
    MG_ESC("text_enable"), stISPOSDAsm.stsinglepicAttr.pic.osd_enable,
    MG_ESC("text"), MG_ESC(mg_text[channel]),
    MG_ESC("t_left"), stISPOSDAsm.stsinglepicAttr.pic.osd_left,
    MG_ESC("t_top"), stISPOSDAsm.stsinglepicAttr.pic.osd_top);

  pthread_mutex_unlock(&mutex);
  free(op);
  return;

err:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
err_locked_get:
  pthread_mutex_unlock(&mutex);
  goto err;
}


void RPC_Set_Reslution(struct mg_rpc_req *r)
{
  //long long id = 0;
int channel = 0;
char *op = NULL;
int ret = 0;
int res_en =0;
char *res=NULL;
char *res_second=NULL;
int res1_en =0;
char *res1=NULL;
char *res1_second=NULL;
int res2_en =0;
char *res2=NULL;
char *res2_second=NULL;
int res3_en =0;
char *res3=NULL;
char *res3_second=NULL;
//int gconf_Main_VideoWidth =0;
//int gconf_Main_VideoHeight =0;
MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
//id = mg_json_get_long(r->frame, "$.id", 0);
op = mg_json_get_str(r->frame, "$.params.op");
//channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
res = mg_json_get_str(r->frame, "$.params.attrs.main_reslution");
res_second = mg_json_get_str(r->frame, "$.params.attrs.second_reslution");
res_en = mg_json_get_long(r->frame, "$.params.attrs.sensor1_res_en", 1);

res1 = mg_json_get_str(r->frame, "$.params.attrs.main_reslution1");
res1_second = mg_json_get_str(r->frame, "$.params.attrs.second_reslution1");
res1_en = mg_json_get_long(r->frame, "$.params.attrs.sensor2_res_en", 1);

res2 = mg_json_get_str(r->frame, "$.params.attrs.main_reslution2");
res2_second = mg_json_get_str(r->frame, "$.params.attrs.second_reslution2");
res2_en = mg_json_get_long(r->frame, "$.params.attrs.sensor3_res_en", 1);

res3 = mg_json_get_str(r->frame, "$.params.attrs.main_reslution3");
res3_second = mg_json_get_str(r->frame, "$.params.attrs.second_reslution3");
res3_en = mg_json_get_long(r->frame, "$.params.attrs.sensor4_res_en", 1);

if(res_en)
{
  printf("reslotion = %s\n",res);
  printf("reslotion = %s\n",res_second);
  if(strcmp(res,"1920x1080")== 0)
  {
    gconf_Main_VideoWidth = 1920;
    gconf_Main_VideoHeight = 1080;
  }
  else if(strcmp(res,"1280x720")== 0)
  {
    gconf_Main_VideoWidth = 1280;
    gconf_Main_VideoHeight = 720;
  }
  else if(strcmp(res,"3840x2160")== 0)
  {
    gconf_Main_VideoWidth = 3840;
    gconf_Main_VideoHeight = 2160;
  }
  else if(strcmp(res,"2560x1440")== 0)
  {
    gconf_Main_VideoWidth = 2560;
    gconf_Main_VideoHeight = 1440;
  }
  else if(strcmp(res,"2304x1296")== 0)
  {
    gconf_Main_VideoWidth = 2304;
    gconf_Main_VideoHeight = 1296;
  }
  else if(strcmp(res,"2880x1620")== 0)
  {
    gconf_Main_VideoWidth = 2880;
    gconf_Main_VideoHeight = 1620;
  }
  else
  {
    gconf_Main_VideoWidth = 1920;
    gconf_Main_VideoHeight = 1080;
  }

  if(strcmp(res_second,"720x576")== 0)
  {
    gconf_Second_VideoWidth = 720;
    gconf_Second_VideoHeight = 576;
  }
  else if(strcmp(res_second,"640x360")== 0)
  {
    gconf_Second_VideoWidth = 640;
    gconf_Second_VideoHeight = 360;
  }
}

if(res1_en)
{
  printf("reslotion = %s\n",res1);
  printf("reslotion = %s\n",res1_second);
  if(strcmp(res1,"1920x1080")== 0)
  {
    gconf_Sec_Main_VideoWidth = 1920;
    gconf_Sec_Main_VideoHeight = 1080;
  }
  else if(strcmp(res1,"1280x720")== 0)
  {
    gconf_Sec_Main_VideoWidth = 1280;
    gconf_Sec_Main_VideoHeight = 720;
  }
  else if(strcmp(res1,"3840x2160")== 0)
  {
    gconf_Sec_Main_VideoWidth = 3840;
    gconf_Sec_Main_VideoHeight = 2160;
  }
  else if(strcmp(res1,"2560x1440")== 0)
  {
    gconf_Sec_Main_VideoWidth = 2560;
    gconf_Sec_Main_VideoHeight = 1440;
  }
  else if(strcmp(res1,"2304x1296")== 0)
  {
    gconf_Sec_Main_VideoWidth = 2304;
    gconf_Sec_Main_VideoHeight = 1296;
  }
  else if(strcmp(res1,"2880x1620")== 0)
  {
    gconf_Sec_Main_VideoWidth = 2880;
    gconf_Sec_Main_VideoHeight = 1620;
  }
  else
  {
    gconf_Sec_Main_VideoWidth = 1920;
    gconf_Sec_Main_VideoHeight = 1080;
  }

  if(strcmp(res1_second,"720x576")== 0)
  {
    gconf_Sec_Second_VideoWidth = 720;
    gconf_Sec_Second_VideoHeight = 576;
  }
  else if(strcmp(res1_second,"640x360")== 0)
  {
    gconf_Sec_Second_VideoWidth = 640;
    gconf_Sec_Second_VideoHeight = 360;
  }
}

if(res2_en)
{
  printf("reslotion = %s\n",res2);
  printf("reslotion = %s\n",res2_second);
  if(strcmp(res2,"1920x1080")== 0)
  {
    gconf_Thr_Main_VideoWidth = 1920;
    gconf_Thr_Main_VideoHeight = 1080;
  }
  else if(strcmp(res2,"1280x720")== 0)
  {
    gconf_Thr_Main_VideoWidth = 1280;
    gconf_Thr_Main_VideoHeight = 720;
  }
  else if(strcmp(res2,"3840x2160")== 0)
  {
    gconf_Thr_Main_VideoWidth = 3840;
    gconf_Thr_Main_VideoHeight = 2160;
  }
  else if(strcmp(res2,"2560x1440")== 0)
  {
    gconf_Thr_Main_VideoWidth = 2560;
    gconf_Thr_Main_VideoHeight = 1440;
  }
  else if(strcmp(res2,"2304x1296")== 0)
  {
    gconf_Thr_Main_VideoWidth = 2304;
    gconf_Thr_Main_VideoHeight = 1296;
  }
  else if(strcmp(res2,"2880x1620")== 0)
  {
    gconf_Thr_Main_VideoWidth = 2880;
    gconf_Thr_Main_VideoHeight = 1620;
  }
  else
  {
    gconf_Thr_Main_VideoWidth = 1920;
    gconf_Thr_Main_VideoHeight = 1080;
  }

  if(strcmp(res2_second,"720x576")== 0)
  {
    gconf_Thr_Second_VideoWidth = 720;
    gconf_Thr_Second_VideoHeight = 576;
  }
  else if(strcmp(res2_second,"640x360")== 0)
  {
    gconf_Thr_Second_VideoWidth = 640;
    gconf_Thr_Second_VideoHeight = 360;
  }
}

if(res3_en)
{
  printf("reslotion = %s\n",res3);
  printf("reslotion = %s\n",res3_second);
  if(strcmp(res3,"1920x1080")== 0)
  {
    gconf_Fou_Main_VideoWidth = 1920;
    gconf_Fou_Main_VideoHeight = 1080;
  }
  else if(strcmp(res3,"1280x720")== 0)
  {
    gconf_Fou_Main_VideoWidth = 1280;
    gconf_Fou_Main_VideoHeight = 720;
  }
  else if(strcmp(res3,"3840x2160")== 0)
  {
    gconf_Fou_Main_VideoWidth = 3840;
    gconf_Fou_Main_VideoHeight = 2160;
  }
  else if(strcmp(res3,"2560x1440")== 0)
  {
    gconf_Fou_Main_VideoWidth = 2560;
    gconf_Fou_Main_VideoHeight = 1440;
  }
  else if(strcmp(res3,"2304x1296")== 0)
  {
    gconf_Fou_Main_VideoWidth = 2304;
    gconf_Fou_Main_VideoHeight = 1296;
  }
  else if(strcmp(res3,"2880x1620")== 0)
  {
    gconf_Fou_Main_VideoWidth = 2880;
    gconf_Fou_Main_VideoHeight = 1620;
  }
  else
  {
    gconf_Fou_Main_VideoWidth = 1920;
    gconf_Fou_Main_VideoHeight = 1080;
  }

  if(strcmp(res3_second,"720x576")== 0)
  {
    gconf_Fou_Second_VideoWidth = 720;
    gconf_Fou_Second_VideoHeight = 576;
  }
  else if(strcmp(res3_second,"640x360")== 0)
  {
    gconf_Fou_Second_VideoWidth = 640;
    gconf_Fou_Second_VideoHeight = 360;
  }
}

sdk_is_init =1;
/* 热重建：删除旧 RTSP 会话并重建 VideoInput（内部会再次执行 imp_init）。
 * imp_init 在 sdk_is_init==1 时只拆/建通道层、跳过系统级初始化，且
 * imp_deinit 不会调用 IMP_System_Exit，因此 DBG 调试注册（impdbg）保留。 */
delete_allsubsession();

rtsp_proc();


mg_rpc_ok(r, "{%m:%d, %m:{%m:%d}}",
    MG_ESC("rc"), 0,MG_ESC("attrs"),
    MG_ESC("channel"), channel);

free(op);
return;

}

void RPC_Change_Reslution(struct mg_rpc_req *r)
{
//long long id = 0;
int channel = 0;
char *op = NULL;
int ret = 0;
char res[16]={0};
char res_second[16]={0};
char res1[16]={0};
char res1_second[16]={0};
char res2[16]={0};
char res2_second[16]={0};
char res3[16]={0};
char res3_second[16]={0};
//int gconf_Main_VideoWidth =0;
//int gconf_Main_VideoHeight =0;
MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
//id = mg_json_get_long(r->frame, "$.id", 0);
op = mg_json_get_str(r->frame, "$.params.op");

if (strcmp(op, "SET") == 0) {
  free(op);
  return RPC_Set_Reslution(r);
}

if (strcmp(op, "GET") != 0 )
{
  printf("%s %d\n",__func__,__LINE__);
  goto err;
}
/* GET 返回实际生效的分辨率：读编码器通道属性覆盖 gconf（SDK 可能对
 * 请求值做了调整，例如非标分辨率被拒；以实际通道为准，失败则回退 gconf）。 */
{
    IMPEncoderCHNAttr gattr;
    if (IMP_Encoder_GetChnAttr(0, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Main_VideoWidth = gattr.encAttr.picWidth;
        gconf_Main_VideoHeight = gattr.encAttr.picHeight;
    }
    if (gconf_sensor_num > 1 && IMP_Encoder_GetChnAttr(3, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Sec_Main_VideoWidth = gattr.encAttr.picWidth;
        gconf_Sec_Main_VideoHeight = gattr.encAttr.picHeight;
    }
    if (gconf_sensor_num > 2 && IMP_Encoder_GetChnAttr(6, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Thr_Main_VideoWidth = gattr.encAttr.picWidth;
        gconf_Thr_Main_VideoHeight = gattr.encAttr.picHeight;
    }
    if (gconf_sensor_num > 3 && IMP_Encoder_GetChnAttr(9, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Fou_Main_VideoWidth = gattr.encAttr.picWidth;
        gconf_Fou_Main_VideoHeight = gattr.encAttr.picHeight;
    }
    if (IMP_Encoder_GetChnAttr(1, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Second_VideoWidth = gattr.encAttr.picWidth;
        gconf_Second_VideoHeight = gattr.encAttr.picHeight;
    }
    if (gconf_sensor_num > 1 && IMP_Encoder_GetChnAttr(4, &gattr) == 0 && gattr.encAttr.picWidth > 0) {
        gconf_Sec_Second_VideoWidth = gattr.encAttr.picWidth;
        gconf_Sec_Second_VideoHeight = gattr.encAttr.picHeight;
    }
}
printf("gconf_Main_VideoWidth=%d gconf_Main_VideoHeight=%d\n",gconf_Main_VideoWidth,gconf_Main_VideoHeight);

if(gconf_Main_VideoWidth == 1920 && gconf_Main_VideoHeight == 1080)
{
  strncpy(res,"1920x1080",16);
}
else if(gconf_Main_VideoWidth == 1280 && gconf_Main_VideoHeight == 720)
{
  strncpy(res,"1280x720",16);
}
else if(gconf_Main_VideoWidth == 3840 && gconf_Main_VideoHeight == 2160)
{
  strncpy(res,"3840x2160",16);
}
else if(gconf_Main_VideoWidth == 2560 && gconf_Main_VideoHeight == 1440)
{
  strncpy(res,"2560x1440",16);
}
else if(gconf_Main_VideoWidth == 2304 && gconf_Main_VideoHeight == 1296)
{
  strncpy(res,"2304x1296",16);
}
else if(gconf_Main_VideoWidth == 2880 && gconf_Main_VideoHeight == 1620)
{
  strncpy(res,"2880x1620",16);
}
else
{
  strncpy(res,"1920x1080",16);
}
printf("gconf_Second_VideoWidth=%d gconf_Second_VideoHeight=%d\n",gconf_Second_VideoWidth,gconf_Second_VideoHeight);
if(gconf_Second_VideoWidth == 720 && gconf_Second_VideoHeight == 576)
{
  strncpy(res_second,"720x576",16);
}
else if(gconf_Second_VideoWidth == 640 && gconf_Second_VideoHeight == 360)
{
  strncpy(res_second,"640x360",16);
}

/*sensor  2 */
printf("gconf_Sec_Main_VideoWidth=%d gconf_Sec_Main_VideoHeight=%d\n",gconf_Sec_Main_VideoWidth,gconf_Sec_Main_VideoHeight);
if(gconf_Sec_Main_VideoWidth == 1920 && gconf_Sec_Main_VideoHeight == 1080)
{
  strncpy(res1,"1920x1080",16);
}
else if(gconf_Sec_Main_VideoWidth == 1280 && gconf_Sec_Main_VideoHeight == 720)
{
  strncpy(res1,"1280x720",16);
}
else if(gconf_Sec_Main_VideoWidth == 3840 && gconf_Sec_Main_VideoHeight == 2160)
{
  strncpy(res1,"3840x2160",16);
}
else if(gconf_Sec_Main_VideoWidth == 2560 && gconf_Sec_Main_VideoHeight == 1440)
{
  strncpy(res1,"2560x1440",16);
}
else if(gconf_Sec_Main_VideoWidth == 2304 && gconf_Sec_Main_VideoHeight == 1296)
{
  strncpy(res1,"2304x1296",16);
}
else if(gconf_Sec_Main_VideoWidth == 2880 && gconf_Sec_Main_VideoHeight == 1620)
{
  strncpy(res1,"2880x1620",16);
}
else
{
  strncpy(res1,"1920x1080",16);
}

printf("gconf_Sec_Second_VideoWidth=%d gconf_Sec_Second_VideoHeight=%d\n",gconf_Sec_Second_VideoWidth,gconf_Sec_Second_VideoHeight);
if(gconf_Sec_Second_VideoWidth == 720 && gconf_Sec_Second_VideoHeight == 576)
{
  strncpy(res1_second,"720x576",16);
}
else if(gconf_Sec_Second_VideoWidth == 640 && gconf_Sec_Second_VideoHeight == 360)
{
  strncpy(res1_second,"640x360",16);
}

/*sensor 3 */
printf("gconf_Thr_Main_VideoWidth=%d gconf_Thr_Main_VideoHeight=%d\n",gconf_Thr_Main_VideoWidth,gconf_Thr_Main_VideoHeight);

if(gconf_Thr_Main_VideoWidth == 1920 && gconf_Thr_Main_VideoHeight == 1080)
{
  strncpy(res2,"1920x1080",16);
}
else if(gconf_Thr_Main_VideoWidth == 1280 && gconf_Thr_Main_VideoHeight == 720)
{
  strncpy(res2,"1280x720",16);
}
else if(gconf_Thr_Main_VideoWidth == 3840 && gconf_Thr_Main_VideoHeight == 2160)
{
  strncpy(res2,"3840x2160",16);
}
else if(gconf_Thr_Main_VideoWidth == 2560 && gconf_Thr_Main_VideoHeight == 1440)
{
  strncpy(res2,"2560x1440",16);
}
else if(gconf_Thr_Main_VideoWidth == 2304 && gconf_Thr_Main_VideoHeight == 1296)
{
  strncpy(res2,"2304x1296",16);
}
else if(gconf_Thr_Main_VideoWidth == 2880 && gconf_Thr_Main_VideoHeight == 1620)
{
  strncpy(res2,"2880x1620",16);
}
else
{
  strncpy(res2,"1920x1080",16);
}

printf("gconf_Thr_Second_VideoWidth=%d gconf_Thr_Second_VideoHeight=%d\n",gconf_Thr_Second_VideoWidth,gconf_Thr_Second_VideoHeight);

if(gconf_Thr_Second_VideoWidth == 720 && gconf_Thr_Second_VideoHeight == 576)
{
  strncpy(res2_second,"720x576",16);
}
else if(gconf_Thr_Second_VideoWidth == 640 && gconf_Thr_Second_VideoHeight == 360)
{
  strncpy(res2_second,"640x360",16);
}

/*sensor 4 */
printf("gconf_Fou_Main_VideoWidth=%d gconf_Fou_Main_VideoHeight=%d\n",gconf_Fou_Main_VideoWidth,gconf_Fou_Main_VideoHeight);

if(gconf_Fou_Main_VideoWidth == 1920 && gconf_Fou_Main_VideoHeight == 1080)
{
  strncpy(res3,"1920x1080",16);
}
else if(gconf_Fou_Main_VideoWidth == 1280 && gconf_Fou_Main_VideoHeight == 720)
{
  strncpy(res3,"1280x720",16);
}
else if(gconf_Fou_Main_VideoWidth == 3840 && gconf_Fou_Main_VideoHeight == 2160)
{
  strncpy(res3,"3840x2160",16);
}
else if(gconf_Fou_Main_VideoWidth == 2560 && gconf_Fou_Main_VideoHeight == 1440)
{
  strncpy(res3,"2560x1440",16);
}
else if(gconf_Fou_Main_VideoWidth == 2304 && gconf_Fou_Main_VideoHeight == 1296)
{
  strncpy(res3,"2304x1296",16);
}
else if(gconf_Fou_Main_VideoWidth == 2880 && gconf_Fou_Main_VideoHeight == 1620)
{
  strncpy(res3,"2880x1620",16);
}
else
{
  strncpy(res3,"1920x1080",16);
}
printf("gconf_Fou_Second_VideoWidth=%d gconf_Fou_Second_VideoHeight=%d\n",gconf_Fou_Second_VideoWidth,gconf_Fou_Second_VideoHeight);

if(gconf_Fou_Second_VideoWidth == 720 && gconf_Fou_Second_VideoHeight == 576)
{
  strncpy(res3_second,"720x576",16);
}
else if(gconf_Fou_Second_VideoWidth == 640 && gconf_Fou_Second_VideoHeight == 360)
{
  strncpy(res3_second,"640x360",16);
}

mg_rpc_ok(r, "{%m:%d, %m:{%m:%d,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m}}",
    MG_ESC("rc"), 0,MG_ESC("attrs"),
    MG_ESC("channel"), channel,
    MG_ESC("main_reslution"), MG_ESC(res),
    MG_ESC("second_reslution"), MG_ESC(res_second),
    MG_ESC("main_reslution1"), MG_ESC(res1),
    MG_ESC("second_reslution1"), MG_ESC(res1_second),
    MG_ESC("main_reslution2"), MG_ESC(res2),
    MG_ESC("second_reslution2"), MG_ESC(res2_second),
    MG_ESC("main_reslution3"), MG_ESC(res3),
    MG_ESC("second_reslution3"), MG_ESC(res3_second));

free(op);
return;

err:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void Change_Set_StreamType(struct mg_rpc_req *r)
{
  //long long id = 0;
int channel = 0;
char *op = NULL;
int ret = 0;
int type_en =0;
char *type=NULL;
char *type_second=NULL;
int type1_en =0;
char *type1=NULL;
char *type1_second=NULL;
int type2_en =0;
char *type2=NULL;
char *type2_second=NULL;
int type3_en =0;
char *type3=NULL;
char *type3_second=NULL;

MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
//id = mg_json_get_long(r->frame, "$.id", 0);
op = mg_json_get_str(r->frame, "$.params.op");

type = mg_json_get_str(r->frame, "$.params.attrs.main_mode");
type_second = mg_json_get_str(r->frame, "$.params.attrs.second_mode");
type_en = mg_json_get_long(r->frame, "$.params.attrs.sensor1_mode_en", 0);

type1 = mg_json_get_str(r->frame, "$.params.attrs.main_mode1");
type1_second = mg_json_get_str(r->frame, "$.params.attrs.second_mode1");
type1_en = mg_json_get_long(r->frame, "$.params.attrs.sensor2_mode_en", 0);

type2 = mg_json_get_str(r->frame, "$.params.attrs.main_mode2");
type2_second = mg_json_get_str(r->frame, "$.params.attrs.second_mode2");
type2_en = mg_json_get_long(r->frame, "$.params.attrs.sensor3_mode_en", 0);

type3 = mg_json_get_str(r->frame, "$.params.attrs.main_mode3");
type3_second = mg_json_get_str(r->frame, "$.params.attrs.second_mode3");
type3_en = mg_json_get_long(r->frame, "$.params.attrs.sensor4_mode_en", 0);

if(type_en)
{
  printf("type = %s\n",type);
  printf("type_sec = %s\n",type_second);
  if(strcmp(type,"H265")== 0)
  {
    gconf_Main_PayLoad = PT_H265;
  }
  else
  {
     gconf_Main_PayLoad = PT_H264;
  }

  if(strcmp(type_second,"H265")== 0)
  {
    gconf_Second_PayLoad = PT_H265;
  }
  else
  {
     gconf_Second_PayLoad = PT_H264;
  }
}

if(type1_en)
{
  printf("type1 = %s\n",type1);
  printf("type1_sec = %s\n",type1_second);
  if(strcmp(type1,"H265")== 0)
  {
    gconf_Sec_Main_PayLoad = PT_H265;
  }
  else
  {
     gconf_Sec_Main_PayLoad = PT_H264;
  }

  if(strcmp(type1_second,"H265")== 0)
  {
    gconf_Sec_Second_PayLoad = PT_H265;
  }
  else
  {
     gconf_Sec_Second_PayLoad = PT_H264;
  }
}

if(type2_en)
{
  printf("type2 = %s\n",type2);
  printf("type2_sec = %s\n",type2_second);
  if(strcmp(type2,"H265")== 0)
  {
    gconf_Thr_Main_PayLoad = PT_H265;
  }
  else
  {
     gconf_Thr_Main_PayLoad = PT_H264;
  }

  if(strcmp(type2_second,"H265")== 0)
  {
    gconf_Thr_Second_PayLoad = PT_H265;
  }
  else
  {
     gconf_Thr_Second_PayLoad = PT_H264;
  }
}

if(type3_en)
{
  printf("type3 = %s\n",type3);
  printf("type3_sec = %s\n",type3_second);
  if(strcmp(type3,"H265")== 0)
  {
    gconf_Fou_Main_PayLoad = PT_H265;
  }
  else
  {
     gconf_Fou_Main_PayLoad = PT_H264;
  }

  if(strcmp(type3_second,"H265")== 0)
  {
    gconf_Fou_Second_PayLoad = PT_H265;
  }
  else
  {
     gconf_Fou_Second_PayLoad = PT_H264;
  }
}

sdk_is_init =1;
/* 码流类型切换：热重建，逻辑同分辨率切换（imp_init 只重建通道层，
 * 不触发系统级反初始化，DBG 调试注册保留）。 */
delete_allsubsession();

rtsp_proc();

mg_rpc_ok(r, "{%m:%d, %m:{%m:%d}}",
    MG_ESC("rc"), 0,MG_ESC("attrs"),
    MG_ESC("channel"), channel);

free(op);
return;

}

void RPC_Change_StreamType(struct mg_rpc_req *r)
{
//long long id = 0;
int channel = 0;
char *op = NULL;
int ret = 0;
char type[8]={0};
char type_second[8]={0};
char type1[8]={0};
char type1_second[8]={0};
char type2[8]={0};
char type2_second[8]={0};
char type3[8]={0};
char type3_second[8]={0};

MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
//id = mg_json_get_long(r->frame, "$.id", 0);
op = mg_json_get_str(r->frame, "$.params.op");

if (strcmp(op, "SET") == 0) {
  free(op);
  return Change_Set_StreamType(r);
}

if (strcmp(op, "GET") != 0 )
{
  printf("%s %d\n",__func__,__LINE__);
  goto err;
}

printf("gconf_Main_PayLoad=%d \n",gconf_Main_PayLoad);

if(gconf_Main_PayLoad == PT_H265)
{
  strncpy(type,"H265",8);
}
else
{
  strncpy(type,"H264",8);
}

printf("gconf_Second_PayLoad=%d\n",gconf_Second_PayLoad);
if(gconf_Second_PayLoad == PT_H265)
{
  strncpy(type_second,"H265",8);
}
else
{
  strncpy(type_second,"H264",8);
}

/*sensor  2 */
printf("gconf_Sec_Main_PayLoad=%d \n",gconf_Sec_Main_PayLoad);

if(gconf_Sec_Main_PayLoad == PT_H265)
{
  strncpy(type1,"H265",8);
}
else
{
  strncpy(type1,"H264",8);
}

printf("gconf_Sec_Second_PayLoad=%d\n",gconf_Sec_Second_PayLoad);
if(gconf_Sec_Second_PayLoad == PT_H265)
{
  strncpy(type1_second,"H265",8);
}
else
{
  strncpy(type1_second,"H264",8);
}


/*sensor 3 */
printf("gconf_Thr_Main_PayLoad=%d \n",gconf_Thr_Main_PayLoad);

if(gconf_Thr_Main_PayLoad == PT_H265)
{
  strncpy(type2,"H265",8);
}
else
{
  strncpy(type2,"H264",8);
}

printf("gconf_Thr_Second_PayLoad=%d\n",gconf_Thr_Second_PayLoad);
if(gconf_Thr_Second_PayLoad == PT_H265)
{
  strncpy(type2_second,"H265",8);
}
else
{
  strncpy(type2_second,"H264",8);
}


/*sensor 4 */
printf("gconf_Fou_Main_PayLoad=%d \n",gconf_Fou_Main_PayLoad);

if(gconf_Fou_Main_PayLoad == PT_H265)
{
  strncpy(type3,"H265",8);
}
else
{
  strncpy(type3,"H264",8);
}

printf("gconf_Fou_Second_PayLoad=%d\n",gconf_Fou_Second_PayLoad);
if(gconf_Fou_Second_PayLoad == PT_H265)
{
  strncpy(type3_second,"H265",8);
}
else
{
  strncpy(type3_second,"H264",8);
}



mg_rpc_ok(r, "{%m:%d, %m:{%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m}}",
    MG_ESC("rc"), 0, MG_ESC("attrs"),
    MG_ESC("main_mode"), MG_ESC(type),
    MG_ESC("second_mode"), MG_ESC(type_second),
    MG_ESC("main_mode1"), MG_ESC(type1),
    MG_ESC("second_mode1"), MG_ESC(type1_second),
    MG_ESC("main_mode2"), MG_ESC(type2),
    MG_ESC("second_mode2"), MG_ESC(type2_second),
    MG_ESC("main_mode3"), MG_ESC(type3),
    MG_ESC("second_mode3"), MG_ESC(type3_second));

free(op);
return;

err:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


#ifdef __cplusplus
extern "C" {
    #endif
    // 声明需要被C调用的C++函数
    void ivs_init(void);

    #ifdef __cplusplus
}
#endif


void RPC_SET_IVS_ENABLE(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int enable =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  enable = mg_json_get_long(r->frame, "$.params.attrs.ivs_enable", 0);

  printf("isivs= %d\n", enable);

  if(enable && isivs )
  {
    mg_rpc_ok(r, "{%m:%d}",MG_ESC("rc"), 0);
    return ;
  }
  else if(enable && !isivs)
  {
    isivs = 1;
    ivs_init();
  }
  else if(!enable && isivs)
  {
    isivs = 0;
  }
  mg_rpc_ok(r, "{%m:%d}",MG_ESC("rc"), 0);

  free(op);
  return;
}

void RPC_IVS_ENABLE(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderFrmRate setFps={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_SET_IVS_ENABLE(r);
  }
  if (strcmp(op, "GET") != 0)
  {
    goto error;
  }


  printf("isivs= %d\n", isivs);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("ivs_enable"), isivs);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IVS_FPS(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPEncoderFrmRate setFps={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");

  if (strcmp(op, "GET") != 0)
  {
    goto error;
  }


  printf("ivsfps= %d\n", ivsfps);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("fps"), ivsfps);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


#define ROWS 15
#define COLS 15
#define EXPECTED_COUNT (ROWS * COLS)  // 15*15=225，固定元素数量
#define MAX_VAL 255                   // unsigned char 最大值

/**
 * 将逗号分隔的字符串解析到 unsigned char 二维数组
 * @param str 输入字符串（格式："0,1,2,...,255"）
 * @param array 目标二维数组（15x15 unsigned char）
 * @return 0：成功；-1~-5：错误码（见下方说明）
 */
int parse_string_to_uchar_array(const char *str, unsigned char array[ROWS][COLS]) {
    // 1. 基础参数校验
    if (str == NULL || array == NULL) {
        return -1;  // 输入参数为NULL
    }

    // 2. 复制字符串（避免修改原字符串，适配strtok）
    char *dup = strdup(str);
    if (dup == NULL) {
        return -2;  // 内存分配失败
    }

    int count = 0;
    char *token = strtok(dup, ",");  // 按逗号分割字符串

    // 3. 逐个解析并填充数组
    while (token != NULL && count < EXPECTED_COUNT) {
        // 跳过前导空白（空格、制表符等）
        char *start = token;
        while (isspace((unsigned char)*start)) {
            start++;
        }

        // 检查空值（如连续逗号导致的空token）
        if (*start == '\0') {
            free(dup);
            return -3;  // 格式错误（空元素）
        }

        // 解析数值（支持0~255的无符号整数）
        char *endptr;
        unsigned long num = strtoul(start, &endptr, 10);  // 用strtoul解析无符号数

        // 验证解析结果（是否成功读取数字）
        if (start == endptr) {
            free(dup);
            return -3;  // 格式错误（非数字字符）
        }

        // 跳过数字后的空白字符，检查是否有非法尾随字符
        while (isspace((unsigned char)*endptr)) {
            endptr++;
        }
        if (*endptr != '\0') {  // 数字后有非空白字符（如字母、符号）
            free(dup);
            return -3;  // 格式错误（非法尾随字符）
        }

        // 4. 检查是否超出 unsigned char 范围（0~255）
        if (num > MAX_VAL) {
            free(dup);
            return -4;  // 数值超出范围
        }

        // 5. 计算数组索引并存储（按行优先填充）
        int row = count / COLS;    // 行索引 = 总计数 / 每行元素数
        int col = count % COLS;    // 列索引 = 总计数 % 每行元素数
        array[row][col] = (unsigned char)num;  // 存储为unsigned char

        count++;
        token = strtok(NULL, ",");  // 解析下一个元素
    }

    // 释放临时字符串内存
    free(dup);

    // 6. 检查元素数量是否达标
    if (count != EXPECTED_COUNT) {
        return -5;  // 元素数量不足（需225个）
    }

    return 0;  // 解析成功
}
void RPC_IMP_ISP_Tuning_SetAeWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAEWeightAttr weight={0};
  char *ColorMatrix=NULL;
  int i =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  ColorMatrix = mg_json_get_str(r->frame, "$.params.attrs.weight");

  printf(" channel= %d\n", channel);
  printf("ColorMatrix = %s\n", ColorMatrix);


  ret=parse_string_to_uchar_array(ColorMatrix, weight.ae_weight.weight);
  if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }

  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 225);

  // 每行打印5个元素，对齐排版
  int j=0;
  for(i =0;i<15;i++)
  {
    for (j = 0; j < 15; j++)
    {
        printf("weight.weight[%2d][%2d] = %2d ", i,j,weight.ae_weight.weight[i][j]);

    }
  }

  weight.weight_enable= 1;
  ret = IMP_ISP_Tuning_SetAeWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeWeight error !\n");
      goto error;
  }



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAeWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAEWeightAttr weight={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeWeight(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeWeight error !\n");
      goto error;
  }



  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 225);

  // 每行打印5个元素，对齐排版
  int i=0;
  int j=0;
  for(i =0;i<15;i++)
  {
    for (j = 0; j < 15; j++)
    {
        //printf("weight.weight[%3d][%3d] = %3d ", i,j,weight.ae_weight.weight[i][j]);

        // 每行结束或最后一个元素时换行
        if ( i == 15) {
           // printf("\n");
        }
    }
  }
  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    int maxSize = 225*10+1; // 最大9 *10个字符
     char numStr[21]; // 足够存储最大的float值
    for(i=0; i < 15; i++)
    {
     for ( j = 0; j < 15; j++) {

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%d", weight.ae_weight.weight[i][j]);
        strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
        if ((i * j) != 196) {
            strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
        }
    }
  }

  printf("ColorMatrix: %s\n",ColorMatrix);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("weight"), MG_ESC(ColorMatrix));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetAeLightCompensation(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPAeLightCompensationAttr attrH={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attrH.mode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  attrH.strength = mg_json_get_long(r->frame, "$.params.attrs.strength", -1);


  printf("=======================================\n");
  printf(" channel= %d\n", channel);
  printf("mode = %d\n", attrH.mode);
  printf("strength = %d\n", attrH.strength);

  ret=IMP_ISP_Tuning_SetAeLightCompensation(channel,&attrH);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeLightCompensation set failed\n");
      goto error;
  }
  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_Tuning_GetAeLightCompensation(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeLightCompensationAttr attrH={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeLightCompensation(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }


  ret=IMP_ISP_Tuning_GetAeLightCompensation(channel,&attrH);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeLightCompensation set failed \n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("attrH.mode= %d\n", attrH.mode);
  printf("strength = %d\n", attrH.strength);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("mode"), attrH.mode,
  MG_ESC("strength"), attrH.strength);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_GetAwbGlobalStatistics(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAWBGlobalStatisInfo awbstatis={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }


  ret=IMP_ISP_Tuning_GetAwbGlobalStatistics(channel,&awbstatis);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbGlobalStatistics set failed \n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("r_gain= %d\n", awbstatis.statis_weight_gain.rgain);
  printf("b_gain = %d\n", awbstatis.statis_weight_gain.bgain);
  printf("statis_gol_gain.r= %d\n", awbstatis.statis_gol_gain.rgain);
  printf("statis_gol_gain.b = %d\n", awbstatis.statis_gol_gain.bgain);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("r_gain"), awbstatis.statis_weight_gain.rgain,
  MG_ESC("b_gain"), awbstatis.statis_weight_gain.bgain,
  MG_ESC("gol_r_gain"), awbstatis.statis_gol_gain.rgain,
  MG_ESC("gol_b_gain"),awbstatis.statis_gol_gain.bgain);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAwbStatistics(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAWBStatisInfo weight={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAwbStatistics(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbStatistics error !\n");
      goto error;
  }



  printf(" channel= %d\n", channel);

  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[1024 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    int maxSize = 1024*10+1; // 最大9 *10个字符
     char numStr[21]; // 足够存储最大的float值
     int i=0,j=0;
    for(i=0; i < 32; i++)
    {
     for ( j = 0; j < 32; j++) {

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%d", weight.awb_r.zone[i][j]);
        strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
        if ((i * j) != 961) {
            strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
        }
    }
  }

    // 创建足够大的缓冲区存储格式化后的数组
    char ColorMatrixb[1024 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    for(i=0; i < 32; i++)
    {
     for ( j = 0; j < 32; j++) {

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%d", weight.awb_b.zone[i][j]);
        strncat(ColorMatrixb, numStr, maxSize - strlen(ColorMatrixb) - 1);
        if ((i * j) != 961) {
            strncat(ColorMatrixb, ",", maxSize - strlen(ColorMatrixb) - 1);
        }
    }
  }

    // 创建足够大的缓冲区存储格式化后的数组
    char ColorMatrixg[1024 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    for(i=0; i < 32; i++)
    {
     for ( j = 0; j < 32; j++) {

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%d", weight.awb_g.zone[i][j]);
        strncat(ColorMatrixg, numStr, maxSize - strlen(ColorMatrixg) - 1);
        if ((i * j) != 961) {
            strncat(ColorMatrixg, ",", maxSize - strlen(ColorMatrixg) - 1);
        }
    }
   }

  //printf("ColorMatrix: %s\n",ColorMatrix);

  //printf("ColorMatrixg: %s\n",ColorMatrixg);

  //printf("ColorMatrixb: %s\n",ColorMatrixb);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%m,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("awb_r"), MG_ESC(ColorMatrix),
  MG_ESC("awb_g"), MG_ESC(ColorMatrixg),
  MG_ESC("awb_b"), MG_ESC(ColorMatrixb));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAeExpList(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeExpListAttr attr={0};

  char *elist = NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.mode  = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  elist = mg_json_get_str(r->frame, "$.params.attrs.elist");


  printf(" channel= %d\n", channel);
  printf("mode: %d\n",attr.mode);
  printf("elist = %s\n", elist);

  ret=parseu32Table(elist, attr.elist,80);
  if (ret != 0) {
      printf("parseu32Table error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }

  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== elist (共%d个元素) =====\n", 80);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 80; i++) {
      printf("elist[%3d] = %3d   ", i, attr.elist[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 80) {
          printf("\n");
      }
  }
  
  ret = IMP_ISP_Tuning_SetAeExpList(channel,&attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAeExpList error !\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

char* formatelistArray(uint32_t* gamma, char* buffer, size_t bufferSize, int len) {
    if (gamma == NULL || buffer == NULL || bufferSize == 0 || len <= 0) return NULL;

    char temp[32];  // 适配u32最大数值的字符串长度
    size_t offset = 0;
    int i;

    // 初始化缓冲区
    buffer[0] = '\0';

    // 逐个添加数组元素
    for (i = 0; i < len; i++) {
        // 格式化当前u32元素（无符号十进制）
        snprintf(temp, sizeof(temp), "%u", gamma[i]);

        // 检查缓冲区空间（当前元素长度 + 可能的逗号）
        size_t required = strlen(temp) + (i < len - 1 ? 1 : 0);  // 最后一个元素不需要逗号
        if (offset + required >= bufferSize) {
            // 空间不足时截断，保留已写入内容
            buffer[offset] = '\0';
            return buffer;
        }

        // 写入当前元素
        strcpy(buffer + offset, temp);
        offset += strlen(temp);

        // 非最后一个元素添加逗号分隔
        if (i < len - 1) {
            buffer[offset++] = ',';
        }
    }

    // 终止字符串
    if (offset < bufferSize) {
        buffer[offset] = '\0';
    } else {
        // 极端情况：刚好填满缓冲区，强制终止
        buffer[bufferSize - 1] = '\0';
    }

    return buffer;
}

void RPC_IMP_ISP_Tuning_GetAeExpList(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeExpListAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAeExpList(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeExpList(channel,&attr);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeExpList error !\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== elist (共%d个元素) =====\n", 80);

  // 每行打印5个元素，对齐排版
  int i=0;
  for (i = 0; i < 80; i++) {
      printf("elist[%3d] = %3d   ", i, attr.elist[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 80) {
          printf("\n");
      }
  }


  // 创建足够大的缓冲区存储格式化后的数组
  char elist[80*10]={0};  // 每个元素最多10个字符（如"255,"）

  // 格式化gamma数组为字符串
  if (formatelistArray(attr.elist, elist, sizeof(elist),80) == NULL) {
     goto error;
  }
  printf("mode: %d\n",attr.mode);
  printf("elist: %s\n",elist);

  #if 1
  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("mode"), attr.mode,
  MG_ESC("elist"), MG_ESC(elist));
 #endif
  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_SetSensorRegister(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPSensorRegister reg={0};
  char addr[16]={0};
  char value[16]={0};
  char *op = NULL;
  char *reg_addr=NULL;
  char *reg_value=NULL;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));

  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  reg_addr = mg_json_get_str(r->frame, "$.params.attrs.addr");
  reg_value = mg_json_get_str(r->frame, "$.params.attrs.value");

  printf("=======================================\n");
  printf(" channel= %d\n", channel);
  printf("addr = %s\n", addr);
  printf("value = %s\n", value);

  char *endptr=NULL;  // 用于检测转换是否完全成功
  reg.addr = (uint32_t)strtoul(reg_addr, &endptr, 16);
  reg.value = (uint32_t)strtoul(reg_value, &endptr, 16);

  // 转换成功，可用于后续操作
  printf("转换后的寄存器地址: 0x%08X\n", reg.addr);
  printf("转换后的寄存器值: 0x%08X\n", reg.value);

  ret=IMP_ISP_SetSensorRegister(channel,&reg);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_SetGensorRegister Get failed attrH");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_GetSensorRegister(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPSensorRegister reg={0};
  char addr[16]={0};
  char value[16]={0};
  char *reg_addr=NULL;
  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  reg_addr = mg_json_get_str(r->frame, "$.params.attrs.addr");

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_SetSensorRegister(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  char *endptr=NULL;  // 用于检测转换是否完全成功
  reg.addr = (uint32_t)strtoul(reg_addr, &endptr, 16);

  // 检查转换是否成功
  if (*endptr != '\0') {
      // 转换失败（字符串包含非十六进制字符）
      printf("错误：无效的寄存器地址格式: %s\n", addr);
      goto error;
  }

  // 转换成功，可用于后续操作
  printf("转换后的寄存器地址: 0x%08X\n", reg.addr);


  ret=IMP_ISP_GetSensorRegister(channel,&reg);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_GetGensorRegister Get failed attrH");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("reg.addr = 0x%08x\n", reg.addr);
  printf("reg.value = 0x%8x\n", reg.value);

  snprintf(addr,16,"0x%08x", reg.addr);
  snprintf(value,16,"0x%08x", reg.value);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("addr"), MG_ESC(addr),
  MG_ESC("value"), MG_ESC(value));

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetSensorAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPSENSORAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetSensorAttr(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetSensorAttr error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("vts = %d\n", attr.vts);
  printf("hts = %d\n", attr.hts);
  printf("fps = %d\n", attr.fps);
  printf("w = %d\n", attr.width);
  printf("h = %d\n", attr.height);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("vts"), attr.vts,
  MG_ESC("hts"), attr.hts,
  MG_ESC("fps"), attr.fps,
  MG_ESC("width"), attr.width,
  MG_ESC("height"), attr.height
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetScalerLv(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPScalerLvAttr attr={0};
  char *op = NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  op = mg_json_get_str(r->frame, "$.params.op");
  if (strcmp(op, "GET") == 0 )
  {
    mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
    return;
  }

  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  attr.chx =  mg_json_get_long(r->frame, "$.params.attrs.chx", -1);
  attr.mode =  mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  attr.level =  mg_json_get_long(r->frame, "$.params.attrs.level", -1);

  printf("=======================================\n");
  printf(" channel= %d\n", channel);
  printf("attr.chx = %d\n", attr.chx);
  printf("attr.mode = %d\n", attr.mode);
  printf("attr.level = %d\n", attr.level);

  ret=IMP_ISP_Tuning_SetScalerLv(channel,&attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetScalerLv set error\n");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_IMP_ISP_HB_SetAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  unsigned short time=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  time = mg_json_get_long(r->frame, "$.params.attrs.time", -1);


  printf(" channel= %d\n", channel);
  printf("time = %d\n", time);

  ret = IMP_ISP_HB_SetAttr(channel, &time);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_HB_SetAttr");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_HB_GetAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  unsigned short time=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_HB_SetAttr(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_HB_GetAttr(channel, &time);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_HB_GetAttr error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("time = %d\n", time);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("time"), time);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_GetAeStatistics(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAEStatisInfo ae_statis={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeStatistics(channel, &ae_statis);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeStatistics error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);

  char ae_hist_5bin[64]={0};
  snprintf(ae_hist_5bin, sizeof(ae_hist_5bin), "%d, %d, %d, %d, %d",
    ae_statis.ae_hist_5bin[0], ae_statis.ae_hist_5bin[1], ae_statis.ae_hist_5bin[2], ae_statis.ae_hist_5bin[3], ae_statis.ae_hist_5bin[4]);

  // 每行打印5个元素，对齐排版
  int i=0;
  int j=0;
  for(i =0;i<15;i++)
  {
    for (j = 0; j < 15; j++)
    {
        //printf("ae_statis.ae_statis.statis[%3d][%3d] = %3d ", i,j,ae_statis.ae_statis.statis[i][j]);

        // 每行结束或最后一个元素时换行
        if ( i == 15) {
           // printf("\n");
        }
    }
  }
  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  int maxSize = 225*10+1; // 最大9 *10个字符
  char numStr[21]; // 足够存储最大的float值
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {

      // 将uint64_t转换为字符串并追加

      snprintf(numStr, sizeof(numStr), "%d", ae_statis.ae_statis.statis[i][j]);
      strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
      if ((i * j) != 196)
      {
          strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
      }
    }
  }

  printf("ColorMatrix: %s\n",ColorMatrix);

    printf("===== elist (共%d个元素) =====\n", 80);

  // 每行打印5个元素，对齐排版
  #if 0
  for (i = 0; i < 256; i++) {
      printf("ae_hist_256bin[%3d] = %3d   ", i, ae_statis.ae_hist_256bin[i]);

      // 每行结束或最后一个元素时换行
      if ((i + 1) % 5 == 0 || i == 80) {
          printf("\n");
      }
  }
#endif

  // 创建足够大的缓冲区存储格式化后的数组
  char ae_hist_256bin[256*10]={0};  // 每个元素最多10个字符（如"255,"）

  // 格式化gamma数组为字符串
  if (formatelistArray(ae_statis.ae_hist_256bin, ae_hist_256bin, sizeof(ae_hist_256bin),256) == NULL) {
     goto error;
  }

  printf("ae_hist_256bin: %s\n",ae_hist_256bin);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%m,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("statis"), MG_ESC(ColorMatrix),
  MG_ESC("ae_hist_5bin"), MG_ESC(ae_hist_5bin),
  MG_ESC("ae_hist_256bin"), MG_ESC(ae_hist_256bin));

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_GetAeOnlyReadAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAeOnlyReadAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAeOnlyReadAttr(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAeOnlyReadAttr error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("TotalGainDb = %d\n", attr.TotalGainDb);
  printf("TotalGainDbShort = %d\n", attr.TotalGainDbShort);
  printf("ExposureValue = %llu\n", attr.ExposureValue);
  printf("EVLog2 = %d\n", attr.EVLog2);
  printf("luma = %d\n", attr.luma);
  printf("luma_scence = %d\n", attr.luma_scence);
  printf("stable = %d\n", attr.stable);
  printf("target = %d\n", attr.target);
  printf("ae_mean = %d\n", attr.ae_mean);
  printf("bv = %d\n", attr.bv);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%llu,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("TotalGainDb"), attr.TotalGainDb,
  MG_ESC("TotalGainDbShort"), attr.TotalGainDbShort,
  MG_ESC("ExposureValue"), attr.ExposureValue,
  MG_ESC("EVLog2"), attr.EVLog2,
  MG_ESC("luma"), attr.luma,
  MG_ESC("luma_scence"), attr.luma_scence,
  MG_ESC("stable"), attr.stable,
  MG_ESC("target"), attr.target,
  MG_ESC("ae_mean"), attr.ae_mean,
  MG_ESC("bv"), attr.bv);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_GetAFMetricesInfo(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAFMetricsInfo metric={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAFMetricesInfo(channel, &metric);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAFMetricesInfo error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("metric.af_metrics = %d\n", metric.af_metrics);
  printf("metric.af_metrics_alt = %d\n", metric.af_metrics_alt);
  printf("metric.af_frame_num = %d\n", metric.af_frame_num);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("af_metrics"), metric.af_metrics,
  MG_ESC("af_metrics_alt"), metric.af_metrics_alt,
  MG_ESC("af_frame_num"), metric.af_frame_num);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_SetCsccrMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCsccrModeAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  attr.mode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  attr.parameters.input_y_min = mg_json_get_long(r->frame, "$.params.attrs.input_y_min", -1);
  attr.parameters.input_y_max = mg_json_get_long(r->frame, "$.params.attrs.input_y_max", -1);
  attr.parameters.output_y_min = mg_json_get_long(r->frame, "$.params.attrs.output_y_min", -1);
  attr.parameters.output_y_max = mg_json_get_long(r->frame, "$.params.attrs.output_y_max", -1);
  attr.parameters.input_uv_min = mg_json_get_long(r->frame, "$.params.attrs.input_uv_min", -1);
  attr.parameters.input_uv_max = mg_json_get_long(r->frame, "$.params.attrs.input_uv_max", -1);
  attr.parameters.output_uv_min = mg_json_get_long(r->frame, "$.params.attrs.output_uv_min", -1);
  attr.parameters.output_uv_max = mg_json_get_long(r->frame, "$.params.attrs.output_uv_max", -1);

  printf(" channel= %d\n", channel);
  printf("mode = %d\n", attr.mode);
  printf("input_y_min = %d\n", attr.parameters.input_y_min);
  printf("input_y_max = %d\n", attr.parameters.input_y_max);
  printf("output_y_min = %d\n", attr.parameters.output_y_min);
  printf("output_y_max = %d\n", attr.parameters.output_y_max);
  printf("input_uv_min = %d\n", attr.parameters.input_uv_min);
  printf("input_uv_max = %d\n", attr.parameters.input_uv_max);
  printf("output_uv_min = %d\n", attr.parameters.output_uv_min);
  printf("output_uv_max = %d\n", attr.parameters.output_uv_max);

  ret = IMP_ISP_SetCsccrMode(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_SetCsccrMode");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_GetCsccrMode(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPCsccrModeAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_SetCsccrMode(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_GetCsccrMode(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_GetCsccrMode error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("mode = %d\n", attr.mode);
  printf("input_y_min = %d\n", attr.parameters.input_y_min);
  printf("input_y_max = %d\n", attr.parameters.input_y_max);
  printf("output_y_min = %d\n", attr.parameters.output_y_min);
  printf("output_y_max = %d\n", attr.parameters.output_y_max);
  printf("input_uv_min = %d\n", attr.parameters.input_uv_min);
  printf("input_uv_max = %d\n", attr.parameters.input_uv_max);
  printf("output_uv_min = %d\n", attr.parameters.output_uv_min);
  printf("output_uv_max = %d\n", attr.parameters.output_uv_max);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("mode"), attr.mode,
  MG_ESC("input_y_min"), attr.parameters.input_y_min,
  MG_ESC("input_y_max"), attr.parameters.input_y_max,
  MG_ESC("output_y_min"), attr.parameters.output_y_min,
  MG_ESC("output_y_max"), attr.parameters.output_y_max,
  MG_ESC("input_uv_min"), attr.parameters.input_uv_min,
  MG_ESC("input_uv_max"), attr.parameters.input_uv_max,
  MG_ESC("output_uv_min"), attr.parameters.output_uv_min,
  MG_ESC("output_uv_max"), attr.parameters.output_uv_max
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetAfWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWeight weight={0};
  char *ColorMatrix=NULL;
  int i =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);
  ColorMatrix = mg_json_get_str(r->frame, "$.params.attrs.weight");

  printf(" channel= %d\n", channel);
  printf("ColorMatrix = %s\n", ColorMatrix);


  ret=parse_string_to_uchar_array(ColorMatrix, weight.weight);
  if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }

  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 225);

  // 每行打印5个元素，对齐排版
  int j=0;
  for(i =0;i<15;i++)
  {
    for (j = 0; j < 15; j++)
    {
        printf("weight.weight[%2d][%2d] = %2d ", i,j,weight.weight[i][j]);

    }
  }


  ret = IMP_ISP_Tuning_SetAfWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAfWeight error !\n");
      goto error;
  }



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAfWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPWeight weight={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAfWeight(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAfWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAfWeight error !\n");
      goto error;
  }



  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 225);

  // 每行打印5个元素，对齐排版
  int i=0;
  int j=0;
  for(i =0;i<15;i++)
  {
    for (j = 0; j < 15; j++)
    {
       // printf("weight.weight[%3d][%3d] = %3d ", i,j,weight.weight[i][j]);

        // 每行结束或最后一个元素时换行
        if ( i == 15) {
          //  printf("\n");
        }
    }
  }
  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
    // 构建逗号分隔的字符串
    int maxSize = 225*10+1; // 最大9 *10个字符
     char numStr[21]; // 足够存储最大的float值
    for(i=0; i < 15; i++)
    {
     for ( j = 0; j < 15; j++) {

        // 将uint64_t转换为字符串并追加

        snprintf(numStr, sizeof(numStr), "%d", weight.weight[i][j]);
        strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
        if ((i * j) != 196) {
            strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
        }
    }
  }

  printf("ColorMatrix: %s\n",ColorMatrix);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("weight"), MG_ESC(ColorMatrix));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

#define ROWS1 32
#define COLS1 32
#define EXPECTED_COUNT1 (ROWS1 * COLS1)  // 32*32=1024，固定元素数量
#define MAX_VAL1 255                     // unsigned char 最大值（0~255）

/**
 * 将逗号分隔的字符串解析到 unsigned char 二维数组
 * @param str 输入字符串（格式："0,1,2,...,255"，共1024个元素）
 * @param array 目标二维数组（32x32 unsigned char）
 * @return 0：成功；-1~-5：错误码
 */
int parse_string_to_uchar_Awbarray(const char *str, unsigned char array[ROWS1][COLS1]) {
    // 1. 基础参数校验
    if (str == NULL || array == NULL) {
        return -1;  // 输入参数为NULL
    }

    // 2. 复制字符串（避免修改原字符串，适配strtok）
    char *dup = strdup(str);
    if (dup == NULL) {
        return -2;  // 内存分配失败
    }

    int count = 0;
    char *token = strtok(dup, ",");  // 按逗号分割字符串

    // 3. 逐个解析并填充数组
    while (token != NULL && count < EXPECTED_COUNT1) {  // 修复：EXPECTED_COUNT -> EXPECTED_COUNT1
        // 跳过前导空白（空格、制表符等）
        char *start = token;
        while (isspace((unsigned char)*start)) {
            start++;
        }

        // 检查空值（如连续逗号导致的空token）
        if (*start == '\0') {
            free(dup);
            return -3;  // 格式错误（空元素）
        }

        // 解析数值（支持0~255的无符号整数）
        char *endptr;
        unsigned long num = strtoul(start, &endptr, 10);  // 用strtoul解析无符号数

        // 验证解析结果（是否成功读取数字）
        if (start == endptr) {
            free(dup);
            return -3;  // 格式错误（非数字字符）
        }

        // 跳过数字后的空白字符，检查是否有非法尾随字符
        while (isspace((unsigned char)*endptr)) {
            endptr++;
        }
        if (*endptr != '\0') {  // 数字后有非空白字符（如字母、符号）
            free(dup);
            return -3;  // 格式错误（非法尾随字符）
        }

        // 4. 检查是否超出 unsigned char 范围（0~255）
        if (num > MAX_VAL1) {
            free(dup);
            return -4;  // 数值超出范围
        }

        // 5. 计算数组索引并存储（按行优先填充）
        int row = count / COLS1;    // 行索引 = 总计数 / 每行元素数
        int col = count % COLS1;    // 列索引 = 总计数 % 每行元素数
        array[row][col] = (unsigned char)num;  // 存储为unsigned char

        count++;
        token = strtok(NULL, ",");  // 解析下一个元素
    }

    // 释放临时字符串内存
    free(dup);

    // 6. 检查元素数量是否达标
    if (count != EXPECTED_COUNT1) {  // 修复：EXPECTED_COUNT -> EXPECTED_COUNT1
        return -5;  // 元素数量不足（需1024个）
    }

    return 0;  // 解析成功
}
    
void RPC_IMP_ISP_Tuning_SetAwbWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAwbWeight weight={0};
  char *ColorMatrix=NULL;
  int i =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  ColorMatrix = mg_json_get_str(r->frame, "$.params.attrs.weight");

  printf(" channel= %d\n", channel);
  printf("ColorMatrix = %s\n", ColorMatrix);


  ret=parse_string_to_uchar_Awbarray(ColorMatrix, weight.weight);
  if (ret != 0) {
      printf("parsefloatTable error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"parse_string_to_uchar_Awbarray failed\"}",ret);
      return;
  }

  printf(" channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 32*32);

  // 每行打印5个元素，对齐排版
  int j=0;
  for(i =0;i<32;i++)
  {
    for (j = 0; j < 32; j++)
    {
        //printf("weight.weight[%2d][%2d] = %2d ", i,j,weight.weight[i][j]);

    }
  }


  ret = IMP_ISP_Tuning_SetAwbWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAwbWeight error !\n");
      goto error;
  }


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}
void RPC_IMP_ISP_Tuning_GetAwbWeight(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAwbWeight weight={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAwbWeight(r);
  }
  
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }
  printf("=11111111111111==== 数组值 (共%d个元素) =====\n", 32*32);

  ret = IMP_ISP_Tuning_GetAwbWeight(channel,&weight);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbWeight error !\n");
      goto error;
  }



  printf("222222222222222222 channel= %d\n", channel);
  // 打印表头
  printf("===== 数组值 (共%d个元素) =====\n", 32*32);

  // 每行打印5个元素，对齐排版
  int i=0;
  int j=0;
  for(i =0;i<32;i++)
  {
    for (j = 0; j < 32; j++)
    {
        //printf("weight.weight[%3d][%3d] = %3d ", i,j,weight.weight[i][j]);

        // 每行结束或最后一个元素时换行
        if ( i == 32) {
            //printf("\n");
        }
    }
  }
  // 创建足够大的缓冲区存储格式化后的数组
  char ColorMatrix[32*32 * 5]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  int maxSize = 32*32*5+1;
  char numStr[21]; // 足够存储最大的float值
  for(i=0; i < 32; i++)
  {
    for ( j = 0; j < 32; j++) {

    // 将uint64_t转换为字符串并追加

      snprintf(numStr, sizeof(numStr), "%d", weight.weight[i][j]);
      strncat(ColorMatrix, numStr, maxSize - strlen(ColorMatrix) - 1);
      if ((i * j) != (31*31)) {
        strncat(ColorMatrix, ",", maxSize - strlen(ColorMatrix) - 1);
      }
    }
  }

  printf("ColorMatrix: %s\n",ColorMatrix);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("weight"), MG_ESC(ColorMatrix));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAwbOnlyReadAttr(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAwbOnlyReadAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAwbOnlyReadAttr(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbOnlyReadAttr error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("ct = %d\n", attr.ct);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("ct"), attr.ct);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetAwbCtTrendOffset(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAwbCtTrendOffset attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.thres_lm = mg_json_get_long(r->frame, "$.params.attrs.thres_lm", -1);
  attr.thres_hm = mg_json_get_long(r->frame, "$.params.attrs.thres_hm", -1);
  attr.gain_h.rgain = mg_json_get_long(r->frame, "$.params.attrs.gain_h_rgain", -1);
  attr.gain_h.bgain = mg_json_get_long(r->frame, "$.params.attrs.gain_h_bgain", -1);
  attr.gain_m.rgain = mg_json_get_long(r->frame, "$.params.attrs.gain_m_rgain", -1);
  attr.gain_m.bgain = mg_json_get_long(r->frame, "$.params.attrs.gain_m_bgain", -1);
  attr.gain_l.rgain = mg_json_get_long(r->frame, "$.params.attrs.gain_l_rgain", -1);
  attr.gain_l.bgain = mg_json_get_long(r->frame, "$.params.attrs.gain_l_bgain", -1);

  printf(" channel= %d\n", channel);
  printf("thres_lm = %d\n", attr.thres_lm);
  printf("thres_hm = %d\n", attr.thres_hm);
  printf("gain_h_rgain = %d\n", attr.gain_h.rgain);
  printf("gain_h_bgain = %d\n", attr.gain_h.bgain);
  printf("gain_m_rgain = %d\n", attr.gain_m.rgain);
  printf("gain_m_bgain = %d\n", attr.gain_m.bgain);
  printf("gain_l_rgain = %d\n", attr.gain_l.rgain);
  printf("gain_l_bgain = %d\n", attr.gain_l.bgain);

  ret = IMP_ISP_Tuning_SetAwbCtTrendOffset(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetAwbCtTrendOffset");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAwbCtTrendOffset(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAwbCtTrendOffset attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetAwbCtTrendOffset(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAwbCtTrendOffset(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAwbCtTrendOffset error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("thres_lm = %d\n", attr.thres_lm);
  printf("thres_hm = %d\n", attr.thres_hm);
  printf("gain_h_rgain = %d\n", attr.gain_h.rgain);
  printf("gain_h_bgain = %d\n", attr.gain_h.bgain);
  printf("gain_m_rgain = %d\n", attr.gain_m.rgain);
  printf("gain_m_bgain = %d\n", attr.gain_m.bgain);
  printf("gain_l_rgain = %d\n", attr.gain_l.rgain);
  printf("gain_l_bgain = %d\n", attr.gain_l.bgain);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("thres_lm"), attr.thres_lm,
  MG_ESC("thres_hm"), attr.thres_hm,
  MG_ESC("gain_h_rgain"), attr.gain_h.rgain,
  MG_ESC("gain_h_bgain"), attr.gain_h.bgain,
  MG_ESC("gain_m_rgain"), attr.gain_m.rgain,
  MG_ESC("gain_m_bgain"), attr.gain_m.bgain,
  MG_ESC("gain_l_rgain"), attr.gain_l.rgain,
  MG_ESC("gain_l_bgain"), attr.gain_l.bgain
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetFaceAeLuma(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAeLuma attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);


  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetFaceAeLuma(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMPISPFaceAeLuma error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("global = %d\n", attr.global);
  printf("roi = %d\n", attr.roi);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("roi"), attr.roi,
  MG_ESC("global"), attr.global);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_SetFaceAe(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.enable = mg_json_get_long(r->frame, "$.params.attrs.enable", -1);
  attr.left = mg_json_get_long(r->frame, "$.params.attrs.left", -1);
  attr.top = mg_json_get_long(r->frame, "$.params.attrs.top", -1);
  attr.right = mg_json_get_long(r->frame, "$.params.attrs.right", -1);
  attr.bottom = mg_json_get_long(r->frame, "$.params.attrs.bottom", -1);
  attr.target = mg_json_get_long(r->frame, "$.params.attrs.target", -1);

  printf(" channel= %d\n", channel);
  printf("enable = %d\n", attr.enable);
  printf("left = %d\n", attr.left);
  printf("top = %d\n", attr.top);
  printf("right = %d\n", attr.right);
  printf("bottom = %d\n", attr.bottom);
  printf("target = %d\n", attr.target);

  ret = IMP_ISP_Tuning_SetFaceAe(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetFaceAe  failed");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetFaceAe(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetFaceAe(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetFaceAe(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAe error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("enable = %d\n", attr.enable);
  printf("left = %d\n", attr.left);
  printf("top = %d\n", attr.top);
  printf("right = %d\n", attr.right);
  printf("bottom = %d\n", attr.bottom);
  printf("target = %d\n", attr.target);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("enable"), attr.enable,
  MG_ESC("left"), attr.left,
  MG_ESC("top"), attr.top,
  MG_ESC("right"), attr.right,
  MG_ESC("bottom"), attr.bottom,
  MG_ESC("target"), attr.target
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetFaceAwb(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.enable = mg_json_get_long(r->frame, "$.params.attrs.enable", -1);
  attr.left = mg_json_get_long(r->frame, "$.params.attrs.left", -1);
  attr.top = mg_json_get_long(r->frame, "$.params.attrs.top", -1);
  attr.right = mg_json_get_long(r->frame, "$.params.attrs.right", -1);
  attr.bottom = mg_json_get_long(r->frame, "$.params.attrs.bottom", -1);
  attr.target = mg_json_get_long(r->frame, "$.params.attrs.target", -1);

  printf(" channel= %d\n", channel);
  printf("enable = %d\n", attr.enable);
  printf("left = %d\n", attr.left);
  printf("top = %d\n", attr.top);
  printf("right = %d\n", attr.right);
  printf("bottom = %d\n", attr.bottom);
  printf("target = %d\n", attr.target);

  ret = IMP_ISP_Tuning_SetFaceAwb(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetFaceAwb  failed");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetFaceAwb(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAttr attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetFaceAwb(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetFaceAwb(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAwb error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("enable = %d\n", attr.enable);
  printf("left = %d\n", attr.left);
  printf("top = %d\n", attr.top);
  printf("right = %d\n", attr.right);
  printf("bottom = %d\n", attr.bottom);
  printf("target = %d\n", attr.target);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("enable"), attr.enable,
  MG_ESC("left"), attr.left,
  MG_ESC("top"), attr.top,
  MG_ESC("right"), attr.right,
  MG_ESC("bottom"), attr.bottom,
  MG_ESC("target"), attr.target
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}



void RPC_IMP_ISP_Tuning_SetFaceAeWeiget(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAeWeiget attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.global_weight = mg_json_get_long(r->frame, "$.params.attrs.global_weight", -1);
  attr.roi_weight = mg_json_get_long(r->frame, "$.params.attrs.roi_weight", -1);
  attr.smooth = mg_json_get_long(r->frame, "$.params.attrs.smooth", -1);


  printf(" channel= %d\n", channel);
  printf("global_weight = %d\n", attr.global_weight);
  printf("roi_weight = %d\n", attr.roi_weight);
  printf("smooth = %d\n", attr.smooth);


  ret = IMP_ISP_Tuning_SetFaceAeWeiget(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetFaceAeWeiget  failed");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetFaceAeWeiget(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPFaceAeWeiget attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetFaceAeWeiget(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetFaceAeWeiget(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetFaceAeWeiget error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("global_weight = %d\n", attr.global_weight);
  printf("roi_weight = %d\n", attr.roi_weight);
  printf("smooth = %d\n", attr.smooth);



  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("global_weight"), attr.global_weight,
  MG_ESC("roi_weight"), attr.roi_weight,
  MG_ESC("smooth"), attr.smooth
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetTmoFaceae(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPTmoFaceae attr={0};
  int i=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.tmo_roinum = mg_json_get_long(r->frame, "$.params.attrs.tmo_roinum", -1);
  attr.tmo_xcent[0] = mg_json_get_long(r->frame, "$.params.attrs.tmo_xcent", -1);
  attr.tmo_ycent[0] = mg_json_get_long(r->frame, "$.params.attrs.tmo_ycent", -1);
  attr.tmo_distep[0] = mg_json_get_long(r->frame, "$.params.attrs.tmo_distep", -1);
  attr.tmo_uplumthr[0] = mg_json_get_long(r->frame, "$.params.attrs.tmo_uplumthr", -1);
  attr.tmo_upk[0] = mg_json_get_long(r->frame, "$.params.attrs.tmo_upk", -1);

  printf(" channel= %d\n", channel);
  printf("tmo_roinum = %d\n", attr.tmo_roinum);
  printf("tmo_xcent = %hd\n", attr.tmo_xcent[0]);
  printf("tmo_ycent = %hd\n", attr.tmo_ycent[0]);
  printf("tmo_distep = %hd\n", attr.tmo_distep[0]);
  printf("tmo_uplumthr = %hd\n", attr.tmo_uplumthr[0]);
  printf("tmo_upk = %d\n", attr.tmo_upk[0]);


  if(attr.tmo_roinum > 1 && attr.tmo_roinum <= 6)
  {
      for(i=0;i<attr.tmo_roinum; i++)
      {
        attr.tmo_xcent[i] = i* 100+attr.tmo_xcent[0];
        attr.tmo_ycent[i] = i* 100 +attr.tmo_ycent[0];
        attr.tmo_distep[i] = attr.tmo_distep[0];
        attr.tmo_uplumthr[i] = attr.tmo_uplumthr[0] ;
        attr.tmo_upk[i] = attr.tmo_upk[0];
      }
  }

  ret = IMP_ISP_Tuning_SetTmoFaceae(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetTmoFaceae  failed");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_StartNightMode(struct mg_rpc_req *r)
{

  int channel = 0;
  char *op = NULL;
  int ret = 0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  printf(" channel= %d\n", channel);

  ret = IMP_ISP_StartNightMode(channel);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_StartNightMode  failed");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetAfStatistics(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPAFStatisInfo attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetAfStatistics(channel,&attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetAfStatistics error !\n");
      goto error;
  }


  printf(" channel= %d\n", channel);
  printf("--%d  --%d\n",attr.Af_Fir0.statis[0][1],attr.Af_Fir0.statis[7][1]);
  // 每行打印5个元素，对齐排版
  int i=0;
  int j=0;
  int maxSize = 225*10+1; // 最大9 *10个字符
  char numStr[21];

  char Af_Fir0[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_Fir0.statis[i][j]);
      strncat(Af_Fir0, numStr, maxSize - strlen(Af_Fir0) - 1);
      if ((i * j) != 196) {
          strncat(Af_Fir0, ",", maxSize - strlen(Af_Fir0) - 1);
      }
    }
  }
  printf("Af_Fir0: %s\n",Af_Fir0);

  char Af_Fir1[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_Fir1.statis[i][j]);
      strncat(Af_Fir1, numStr, maxSize - strlen(Af_Fir1) - 1);
      if ((i * j) != 196) {
          strncat(Af_Fir1, ",", maxSize - strlen(Af_Fir1) - 1);
      }
    }
  }
  printf("Af_Fir1: %s\n",Af_Fir1);


  char Af_Iir0[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_Iir0.statis[i][j]);
      strncat(Af_Iir0, numStr, maxSize - strlen(Af_Iir0) - 1);
      if ((i * j) != 196) {
          strncat(Af_Iir0, ",", maxSize - strlen(Af_Iir0) - 1);
      }
    }
  }
  printf("Af_Fir1: %s\n",Af_Iir0);


  char Af_Iir1[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_Iir1.statis[i][j]);
      strncat(Af_Iir1, numStr, maxSize - strlen(Af_Iir1) - 1);
      if ((i * j) != 196) {
          strncat(Af_Iir1, ",", maxSize - strlen(Af_Iir1) - 1);
      }
    }
  }
  printf("Af_Fir1: %s\n",Af_Iir1);


  char Af_YSum[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_YSum.statis[i][j]);
      strncat(Af_YSum, numStr, maxSize - strlen(Af_YSum) - 1);
      if ((i * j) != 196) {
          strncat(Af_YSum, ",", maxSize - strlen(Af_YSum) - 1);
      }
    }
  }
  printf("Af_YSum: %s\n",Af_YSum);


  char Af_HighLumaCnt[225 * 10]={0};  // 每个元素最多10个字符（如"255,"）
  // 构建逗号分隔的字符串
  for(i=0; i < 15; i++)
  {
    for ( j = 0; j < 15; j++)
    {
      snprintf(numStr, sizeof(numStr), "%d", attr.Af_HighLumaCnt.statis[i][j]);
      strncat(Af_HighLumaCnt, numStr, maxSize - strlen(Af_HighLumaCnt) - 1);
      if ((i * j) != 196) {
          strncat(Af_HighLumaCnt, ",", maxSize - strlen(Af_HighLumaCnt) - 1);
      }
    }
  }
  printf("Af_HighLumaCnt: %s\n",Af_HighLumaCnt);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m,%m:%m}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("Af_Fir0"), MG_ESC(Af_Fir0),
  MG_ESC("Af_Fir1"), MG_ESC(Af_Fir1),
  MG_ESC("Af_Iir0"), MG_ESC(Af_Iir0),
  MG_ESC("Af_Iir1"), MG_ESC(Af_Iir1),
  MG_ESC("Af_YSum"), MG_ESC(Af_YSum),
  MG_ESC("Af_HighLumaCnt"), MG_ESC(Af_HighLumaCnt));


  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void RPC_IMP_ISP_Tuning_SetStatisConfig(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPStatisConfig attr={0};
  char *histThresh=NULL;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  attr.ae.ae_sta_en = mg_json_get_long(r->frame, "$.params.attrs.ae_sta_en", -1);
  attr.ae.local.start_h = mg_json_get_long(r->frame, "$.params.attrs.start_h", -1);
  attr.ae.local.start_v = mg_json_get_long(r->frame, "$.params.attrs.start_v", -1);
  attr.ae.local.node_h = mg_json_get_long(r->frame, "$.params.attrs.node_h", -1);
  attr.ae.local.node_v = mg_json_get_long(r->frame, "$.params.attrs.node_v", -1);

  histThresh = mg_json_get_str(r->frame, "$.params.attrs.histThresh");
  ret=parsecharTable(histThresh,attr.ae.histThresh,4);
  if (ret != 0) {
      printf("attr.ae.histThresh error!\n");
      mg_rpc_err(r, -1, "{\"rc\":%d, \"msg\":\"call failed\"}",ret);
      return;
  }

  attr.awb.awb_sta_en = mg_json_get_long(r->frame, "$.params.attrs.awb_sta_en", -1);
  attr.awb.local.start_h = mg_json_get_long(r->frame, "$.params.attrs.start_h1", -1);
  attr.awb.local.start_v = mg_json_get_long(r->frame, "$.params.attrs.start_v1", -1);
  attr.awb.local.node_h = mg_json_get_long(r->frame, "$.params.attrs.node_h1", -1);
  attr.awb.local.node_v = mg_json_get_long(r->frame, "$.params.attrs.node_v1", -1);
  attr.awb.mode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);

  attr.af.af_sta_en = mg_json_get_long(r->frame, "$.params.attrs.af_sta_en", -1);
  attr.af.local.start_h = mg_json_get_long(r->frame, "$.params.attrs.start_h2", -1);
  attr.af.local.start_v = mg_json_get_long(r->frame, "$.params.attrs.start_v2", -1);
  attr.af.local.node_h = mg_json_get_long(r->frame, "$.params.attrs.node_h2", -1);
  attr.af.local.node_v = mg_json_get_long(r->frame, "$.params.attrs.node_v2", -1);
  attr.awb.mode = mg_json_get_long(r->frame, "$.params.attrs.mode", -1);
  attr.af.af_metrics_shift = mg_json_get_long(r->frame, "$.params.attrs.af_metrics_shift", -1);
  attr.af.af_delta = mg_json_get_long(r->frame, "$.params.attrs.af_delta", -1);
  attr.af.af_theta = mg_json_get_long(r->frame, "$.params.attrs.af_theta", -1);
  attr.af.af_hilight_th = mg_json_get_long(r->frame, "$.params.attrs.af_hilight_th", -1);
  attr.af.af_alpha_alt = mg_json_get_long(r->frame, "$.params.attrs.af_alpha_alt", -1);
  attr.af.af_belta_alt = mg_json_get_long(r->frame, "$.params.attrs.af_belta_alt", -1);

  printf(" channel= %d\n", channel);
  printf("ae_sta_en = %d\n", attr.ae.ae_sta_en);
  printf("start_h = %d\n", attr.ae.local.start_h);
  printf("start_v = %d\n", attr.ae.local.start_v);
  printf("node_h = %d\n", attr.ae.local.node_h);
  printf("node_v = %d\n", attr.ae.local.node_v);
  printf("histThresh[0] = %d, histThresh[1]=%d histThresh[2]=%d histThresh[3]=%d\n", attr.ae.histThresh[0],attr.ae.histThresh[1],attr.ae.histThresh[2],attr.ae.histThresh[3]);

  printf("awb_sta_en = %d\n", attr.awb.awb_sta_en);
  printf("start_h1 = %d\n", attr.awb.local.start_h);
  printf("start_v1 = %d\n", attr.awb.local.start_v);
  printf("node_h1 = %d\n", attr.awb.local.node_h);
  printf("node_v1 = %d\n", attr.awb.local.node_v);
  printf("mode = %d\n", attr.awb.mode);

  printf("af_sta_en = %d\n", attr.af.af_sta_en);
  printf("start_h2 = %d\n", attr.af.local.start_h);
  printf("start_v2 = %d\n", attr.af.local.start_v);
  printf("node_h2 = %d\n", attr.af.local.node_h);
  printf("node_v2 = %d\n", attr.af.local.node_v);
  printf("af_metrics_shift = %d\n", attr.af.af_metrics_shift);
  printf("af_delta = %d\n", attr.af.af_delta);
  printf("af_theta = %d\n", attr.af.af_theta);
  printf("af_hilight_th = %d\n", attr.af.af_hilight_th);
  printf("af_alpha_alt = %d\n", attr.af.af_alpha_alt);
  printf("af_belta_alt = %d\n", attr.af.af_belta_alt);




  ret = IMP_ISP_Tuning_SetStatisConfig(channel, &attr);
  if (ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetStatisConfig");
      goto error;
  }

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_IMP_ISP_Tuning_GetStatisConfig(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPStatisConfig attr={0};

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_IMP_ISP_Tuning_SetStatisConfig(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetStatisConfig(channel, &attr);
  if(ret < 0)
  {
      IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetStatisConfig error !\n");
      goto error;
  }

  printf(" channel= %d\n", channel);
  printf("ae_sta_en = %d\n", attr.ae.ae_sta_en);
  printf("start_h = %d\n", attr.ae.local.start_h);
  printf("start_v = %d\n", attr.ae.local.start_v);
  printf("node_h = %d\n", attr.ae.local.node_h);
  printf("node_v = %d\n", attr.ae.local.node_v);
  printf("histThresh[0] = %d, histThresh[1]=%d histThresh[2]=%d histThresh[3]=%d\n", attr.ae.histThresh[0],attr.ae.histThresh[1],attr.ae.histThresh[2],attr.ae.histThresh[3]);

  printf("awb_sta_en = %d\n", attr.awb.awb_sta_en);
  printf("start_h1 = %d\n", attr.awb.local.start_h);
  printf("start_v1 = %d\n", attr.awb.local.start_v);
  printf("node_h1 = %d\n", attr.awb.local.node_h);
  printf("node_v1 = %d\n", attr.awb.local.node_v);
  printf("mode = %d\n", attr.awb.mode);

  printf("af_sta_en = %d\n", attr.af.af_sta_en);
  printf("start_h2 = %d\n", attr.af.local.start_h);
  printf("start_v2 = %d\n", attr.af.local.start_v);
  printf("node_h2 = %d\n", attr.af.local.node_h);
  printf("node_v2 = %d\n", attr.af.local.node_v);
  printf("af_metrics_shift = %d\n", attr.af.af_metrics_shift);
  printf("af_delta = %d\n", attr.af.af_delta);
  printf("af_theta = %d\n", attr.af.af_theta);
  printf("af_hilight_th = %d\n", attr.af.af_hilight_th);
  printf("af_alpha_alt = %d\n", attr.af.af_alpha_alt);
  printf("af_belta_alt = %d\n", attr.af.af_belta_alt);


  char histThresh[256]={0};
  snprintf(histThresh, sizeof(histThresh), "%d,%d,%d,%d", attr.ae.histThresh[0],attr.ae.histThresh[1],attr.ae.histThresh[2],attr.ae.histThresh[3]);

  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%m,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("ae_sta_en"), attr.ae.ae_sta_en,
  MG_ESC("start_h"), attr.ae.local.start_h,
  MG_ESC("start_v"), attr.ae.local.start_v,
  MG_ESC("node_h"), attr.ae.local.node_h,
  MG_ESC("node_v"),attr.ae.local.node_v,
  MG_ESC("histThresh"), MG_ESC(histThresh),
  MG_ESC("awb_sta_en"), attr.awb.awb_sta_en,
  MG_ESC("start_h1"), attr.awb.local.start_h,
  MG_ESC("start_v1"), attr.awb.local.start_v,
  MG_ESC("node_h1"), attr.awb.local.node_h,
  MG_ESC("node_v1"),attr.awb.local.node_v,
  MG_ESC("mode"), attr.awb.mode,
  MG_ESC("af_sta_en"), attr.af.af_sta_en,
  MG_ESC("start_h2"), attr.af.local.start_h,
  MG_ESC("start_v2"), attr.af.local.start_v,
  MG_ESC("node_h2"), attr.af.local.node_h,
  MG_ESC("node_v2"),attr.af.local.node_v,
  MG_ESC("af_metrics_shift"), attr.af.af_metrics_shift,
  MG_ESC("af_delta"), attr.af.af_delta,
  MG_ESC("af_theta"), attr.af.af_theta,
  MG_ESC("af_hilight_th"), attr.af.af_hilight_th,
  MG_ESC("af_alpha_alt"), attr.af.af_alpha_alt,
  MG_ESC("af_belta_alt"), attr.af.af_belta_alt
  );

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

int webserver_set_ircut(int enable)
{
	/*
	   IRCUTN = PB29
	   IRCUTP = PB30
	*/
	int fd, fd0, fd1;
	char on[4], off[4];

	int gpio0 = 61;
	int gpio1 = 62;
	char tmp[128];

	if (!access("/tmp/setir",0)) {
		if (enable) {
			system("/tmp/setir 0 1");
		} else {
			system("/tmp/setir 1 0");
		}
		return 0;
	}

	fd = open("/sys/class/gpio/export", O_WRONLY);
	if(fd < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/export error !");
		return -1;
	}

	sprintf(tmp, "%d", gpio0);
	write(fd, tmp, 2);
	sprintf(tmp, "%d", gpio1);
	write(fd, tmp, 2);

	close(fd);

	sprintf(tmp, "/sys/class/gpio/gpio%d/direction", gpio0);
	fd0 = open(tmp, O_RDWR);
	if(fd0 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/direction error !", gpio0);
		return -1;
	}

	sprintf(tmp, "/sys/class/gpio/gpio%d/direction", gpio1);
	fd1 = open(tmp, O_RDWR);
	if(fd1 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/direction error !", gpio1);
		return -1;
	}

	write(fd0, "out", 3);
	write(fd1, "out", 3);

	close(fd0);
	close(fd1);

	sprintf(tmp, "/sys/class/gpio/gpio%d/active_low", gpio0);
	fd0 = open(tmp, O_RDWR);
	if(fd0 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/active_low error !", gpio0);
		return -1;
	}

	sprintf(tmp, "/sys/class/gpio/gpio%d/active_low", gpio1);
	fd1 = open(tmp, O_RDWR);
	if(fd1 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/active_low error !", gpio1);
		return -1;
	}

	write(fd0, "0", 1);
	write(fd1, "0", 1);

	close(fd0);
	close(fd1);

	sprintf(tmp, "/sys/class/gpio/gpio%d/value", gpio0);
	fd0 = open(tmp, O_RDWR);
	if(fd0 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/value error !", gpio0);
		return -1;
	}

	sprintf(tmp, "/sys/class/gpio/gpio%d/value", gpio1);
	fd1 = open(tmp, O_RDWR);
	if(fd1 < 0) {
		IMP_LOG_DBG(TAG, "open /sys/class/gpio/gpio%d/value error !", gpio1);
		return -1;
	}

	sprintf(on, "%d", enable);
	sprintf(off, "%d", !enable);

	write(fd0, "0", 1);
	usleep(10*1000);

	write(fd0, on, strlen(on));
	write(fd1, off, strlen(off));

	if (!enable) {
		usleep(10*1000);
		write(fd0, off, strlen(off));
	}

	close(fd0);
	close(fd1);

	return 0;
}

static int g_ircut_enable[4] = {0};
void RPC_SET_IRCUT_ENABLE(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  int enable =0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  enable = mg_json_get_long(r->frame, "$.params.attrs.ircut_enable", 0);

  printf("ircut= %d\n", enable);

  webserver_set_ircut(enable);

  mg_rpc_ok(r, "{%m:%d}",MG_ESC("rc"), 0);

  free(op);
  return;
}

void RPC_IRCUT_ENABLE(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPRunningMode mode=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_SET_IRCUT_ENABLE(r);
  }
  if (strcmp(op, "GET") != 0)
  {
    goto error;
  }
#if 0
  ret = IMP_ISP_Tuning_GetISPRunningMode(channel,&mode);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_GetISPRunningMode error !\n");
    goto error;
  }
 #endif   
  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("ircut_enable"), 0);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}

void RPC_SET_DAYNIGHTMODE_AND_IRCUT(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  int ret = 0;
  IMPISPRunningMode mode=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  GET_ATTR_INT(mode, daynightmode)


  printf("=======================================\n");
  printf("channel = %d\n", channel);
  printf("daynightmode = %d\n", mode);


  ret = IMP_ISP_Tuning_SetISPRunningMode(channel,&mode);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMP_ISP_Tuning_SetISPRunningMode error !\n");
    goto error;
  }

  webserver_set_ircut(!mode);  //使能好像不对 先取反 功能是正常的

  mg_rpc_ok(r, "{%m:%d}", MG_ESC("rc"), 0);
  return;
error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  return;
}

void RPC_DAYNIGHTMODE_AND_IRCUT(struct mg_rpc_req *r)
{
  //long long id = 0;
  int channel = 0;
  char *op = NULL;
  int ret = 0;
  IMPISPRunningMode mode=0;

  MG_INFO(("RPC request: %.*s", (int) r->frame.len, r->frame.buf));
  //id = mg_json_get_long(r->frame, "$.id", 0);
  op = mg_json_get_str(r->frame, "$.params.op");
  channel = mg_json_get_long(r->frame, "$.params.attrs.channel", -1);

  if (strcmp(op, "SET") == 0) {
    free(op);
    return RPC_SET_DAYNIGHTMODE_AND_IRCUT(r);
  }
  if (strcmp(op, "GET") != 0 || channel < 0)
  {
    goto error;
  }

  ret = IMP_ISP_Tuning_GetISPRunningMode(channel,&mode);
  if(ret < 0)
  {
    IMP_LOG_ERR(TAG, "IMPISP_RUNNING_MODE_DAY error !\n");
    goto error;
  }

  printf(" channel= %d\n", channel);
  printf("mode = %d\n", mode);


  mg_rpc_ok(r, "{%m:%d,%m:{%m:%d,%m:%d}}",
  MG_ESC("rc"), 0, MG_ESC("attrs"),
  MG_ESC("channel"), channel,
  MG_ESC("daynightmode"), mode);

  free(op);
  return;

error:
  mg_rpc_err(r, -1, "{\"rc\":-1, \"msg\":\"call failed\"}");
  free(op);
  return;
}


void* webserver_thread(void* arg) {
  struct mg_mgr mgr;        // Event manager
  mg_mgr_init(&mgr);        // Init event manager
  mg_log_set(MG_LL_DEBUG);  // Set log level
  //mg_timer_add(&mgr, 5000, MG_TIMER_REPEAT, timer_fn, &mgr);  // Init timer

  // Configure JSON-RPC functions we're going to handle


  //system
  mg_rpc_add(&s_rpc_head, mg_str("IMP_System_Info"), RPC_IMP_System_Info, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_System_ReadReg32"), RPC_IMP_System_ReadReg32, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_System_RebaseTimeStamp"), RPC_IMP_System_RebaseTimeStamp, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_FrameSource_SetI2dAttr"), RPC_IMP_FrameSource_SetI2dAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_FrameSource_SetFrameDepth"), RPC_IMP_FrameSource_SetFrameDepth, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AI_SetVol"), RPC_IMP_AI_SetVol, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AO_SetVol"), RPC_IMP_AO_SetVol, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AI_SetGain"), RPC_IMP_AI_SetGain, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AO_SetGain"), RPC_IMP_AO_SetGain, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AI_SetDigitalGain"), RPC_IMP_AI_SetDigitalGain, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AO_SetDigitalGain"), RPC_IMP_AO_SetDigitalGain, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_AO_QueryChnStat"), RPC_IMP_AO_QueryChnStat, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_DMIC_SetLevel"), RPC_IMP_DMIC_SetLevel, NULL);
#ifdef CARRIER_ENABLE_WEB_DEBUG_TOOLS
  mg_rpc_add(&s_rpc_head, mg_str("IMPDBG"), RPC_IMPDBG, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("LOGCAT"), RPC_LOGCAT, NULL);
#endif
  mg_rpc_add(&s_rpc_head, mg_str("Change_Reslution"), RPC_Change_Reslution, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("Change_StreamType"), RPC_Change_StreamType, NULL);

  //OSD
  mg_rpc_add(&s_rpc_head, mg_str("ISP_OSD"), RPC_ISP_GET_OSD, NULL);
  //ivs
  mg_rpc_add(&s_rpc_head, mg_str("IVS_ENABLE"), RPC_IVS_ENABLE, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IVS_FPS"), RPC_IVS_FPS, NULL);
  //isp
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_SetMaskBlock"), RPC_IMP_ISP_Tuning_SetMaskBlock, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_SetFrameDropOnce"), RPC_IMP_ISP_SetFrameDropOnce, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetBrightness"), RPC_IMP_ISP_Tuning_GetBrightness, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetISPRunningMode"), RPC_IMP_ISP_Tuning_GetISPRunningMode, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetSensorFPS"), RPC_IMP_ISP_Tuning_GetSensorFPS, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetHVFLIP"), RPC_IMP_ISP_Tuning_GetHVFLIP, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_SwitchBin"), RPC_IMP_ISP_Tuning_SwitchBin, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAEFlickerFlag"), RPC_IMP_ISP_Tuning_GetAEFlickerFlag, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAutoZoom"), RPC_IMP_ISP_Tuning_GetAutoZoom, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetModuleControl"), RPC_IMP_ISP_Tuning_GetModuleControl, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetModule_Ratio"), RPC_IMP_ISP_Tuning_GetModule_Ratio, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetWdrOutputMode"), RPC_IMP_ISP_Tuning_GetWdrOutputMode, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_GetFrameDrop"), RPC_IMP_ISP_GetFrameDrop, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeExprInfo"), RPC_IMP_ISP_Tuning_GetAeExprInfo, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetGammaAttr"), RPC_IMP_ISP_Tuning_GetGammaAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeTargetAttr"), RPC_IMP_ISP_Tuning_GetAeTargetAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetCCMAttr"), RPC_IMP_ISP_Tuning_GetCCMAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetISPCSCAttr"), RPC_IMP_ISP_Tuning_GetISPCSCAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbAttr"), RPC_IMP_ISP_Tuning_GetAwbAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeStartAttr"), RPC_IMP_ISP_Tuning_GetAeStartAttr, NULL);

  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeLightCompensation"), RPC_IMP_ISP_Tuning_GetAeLightCompensation, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbGlobalStatistics"), RPC_IMP_ISP_Tuning_GetAwbGlobalStatistics, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbStatistics"), RPC_IMP_ISP_Tuning_GetAwbStatistics, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeWeight"), RPC_IMP_ISP_Tuning_GetAeWeight, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeExpList"), RPC_IMP_ISP_Tuning_GetAeExpList, NULL);

  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_GetSensorRegister"), RPC_IMP_ISP_GetSensorRegister, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetSensorAttr"), RPC_IMP_ISP_Tuning_GetSensorAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_HB_GetAttr"), RPC_IMP_ISP_HB_GetAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_SetScalerLv"), RPC_IMP_ISP_Tuning_SetScalerLv, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_GetCsccrMode"), RPC_IMP_ISP_GetCsccrMode, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAFMetricesInfo"), RPC_IMP_ISP_Tuning_GetAFMetricesInfo, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeOnlyReadAttr"), RPC_IMP_ISP_Tuning_GetAeOnlyReadAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAeStatistics"), RPC_IMP_ISP_Tuning_GetAeStatistics, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAfWeight"), RPC_IMP_ISP_Tuning_GetAfWeight, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbWeight"), RPC_IMP_ISP_Tuning_GetAwbWeight, NULL);

  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbCtTrendOffset"), RPC_IMP_ISP_Tuning_GetAwbCtTrendOffset, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAwbOnlyReadAttr"), RPC_IMP_ISP_Tuning_GetAwbOnlyReadAttr, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetFaceAeLuma"), RPC_IMP_ISP_Tuning_GetFaceAeLuma, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetFaceAe"), RPC_IMP_ISP_Tuning_GetFaceAe, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetFaceAeWeiget"), RPC_IMP_ISP_Tuning_GetFaceAeWeiget, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetFaceAwb"), RPC_IMP_ISP_Tuning_GetFaceAwb, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_SetTmoFaceae"), RPC_IMP_ISP_Tuning_SetTmoFaceae, NULL);

  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetAfStatistics"), RPC_IMP_ISP_Tuning_GetAfStatistics, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_StartNightMode"), RPC_IMP_ISP_StartNightMode, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_ISP_Tuning_GetStatisConfig"), RPC_IMP_ISP_Tuning_GetStatisConfig, NULL);
  // encode aaaaaaaa
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnAttrRcMode"), RPC_IMP_Encoder_GetChnAttrRcMode, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnFrmRate"), RPC_IMP_Encoder_GetChnFrmRate, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetGOPSize"), RPC_IMP_Encoder_GetGOPSize, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnQpBounds"), RPC_IMP_Encoder_GetChnQpBounds, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnQpBoundsPerFrame"), RPC_IMP_Encoder_GetChnQpBoundsPerFrame, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnMaxPictureSize"), RPC_IMP_Encoder_GetChnMaxPictureSize, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetChnBitRate"), RPC_IMP_Encoder_GetChnBitRate, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_GetJpegQp"), RPC_IMP_Encoder_GetJpegQp, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetJpegQp"), RPC_IMP_Encoder_SetJpegQp, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_RequestIDR"), RPC_IMP_Encoder_RequestIDR, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetChnROI"), RPC_IMP_Encoder_SetChnROI, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetChnMapRoi"), RPC_IMP_Encoder_SetChnMapRoi, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetH264Vui"), RPC_IMP_Encoder_SetH264Vui, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetH265Vui"), RPC_IMP_Encoder_SetH265Vui, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetGDRCfg"), RPC_IMP_Encoder_SetGDRCfg, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_RequestGDR"), RPC_IMP_Encoder_RequestGDR, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_SetPskipCfg"), RPC_IMP_Encoder_SetPskipCfg, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("IMP_Encoder_RequestPskip"), RPC_IMP_Encoder_RequestPskip, NULL);
 //ircut
  mg_rpc_add(&s_rpc_head, mg_str("IRCUT_ENABLE"), RPC_IRCUT_ENABLE, NULL);
  mg_rpc_add(&s_rpc_head, mg_str("DAYNIGHTMODE_AND_IRCUT"), RPC_DAYNIGHTMODE_AND_IRCUT, NULL);


  mg_rpc_add(&s_rpc_head, mg_str("rpc.list"), mg_rpc_list, &s_rpc_head);



  printf("Starting WS listener on %s/websocket\n", s_listen_on);
  if (mg_http_listen(&mgr, s_listen_on, fn, NULL) == NULL)
    printf("Web listener creation failed on %s\n", s_listen_on);
  while (!webserver_stop_requested)
    mg_mgr_poll(&mgr, 1000);
  mg_mgr_free(&mgr);                            // Deallocate event manager
  mg_rpc_del(&s_rpc_head, NULL);                // Deallocate RPC handlers
  return 0;
}

int webserver_init(void)
{
  if (webserver_thread_started)
    return 0;
  webserver_stop_requested = 0;
  int ret = pthread_create(&server_thread_id, NULL, webserver_thread, NULL);
  if (ret != 0) {
    printf("Create server thread failed!\n");
    return -1;
  }
  webserver_thread_started = 1;
  return 0;
}

static void web_isp_osd_deinit(void)
{
  int channel;
  pthread_mutex_lock(&mutex);
  for (channel = 0; channel < WEB_ISP_OSD_CHANNELS; ++channel) {
    int slot;
    for (slot = 0; slot < g_web_isp_osd_line_count[channel]; ++slot)
      web_isp_osd_disable_draw_block(channel,
        WEB_ISP_OSD_LINE_BASE + slot, OSD_REG_ISP_LINE_RECT);
    if (g_web_isp_osd_cover_enabled[channel])
      web_isp_osd_disable_draw_block(channel,
        WEB_ISP_OSD_COVER_PINUM, OSD_REG_ISP_COVER);
    if (g_web_isp_osd_stringhandle[channel] >= 0) {
      (void)IMP_ISP_Tuning_ShowOsdRgn(channel,
        g_web_isp_osd_stringhandle[channel], 0);
      (void)IMP_ISP_Tuning_DestroyOsdRgn(channel,
        g_web_isp_osd_stringhandle[channel]);
      g_web_isp_osd_stringhandle[channel] = -1;
    }
    g_web_isp_osd_line_count[channel] = 0;
    g_web_isp_osd_window_count[channel] = 0;
    g_web_isp_osd_cover_enabled[channel] = 0;
    g_web_isp_osd_text_chars[channel] = 0;
    g_web_isp_osd_request_hash[channel] = 0;
    g_web_isp_osd_request_len[channel] = 0;
    g_web_isp_osd_request_valid[channel] = 0;
    memset(mg_text[channel], 0, sizeof(mg_text[channel]));
  }
  pthread_mutex_unlock(&mutex);
}

int webserver_deinit(void)
{
  webserver_stop_requested = 1;
  if (webserver_thread_started && !pthread_equal(pthread_self(), server_thread_id)) {
    int ret = pthread_join(server_thread_id, NULL);
    if (ret != 0)
      printf("Join server thread failed: %d\n", ret);
  }
  webserver_thread_started = 0;
  web_isp_osd_deinit();
  return 0;
}
