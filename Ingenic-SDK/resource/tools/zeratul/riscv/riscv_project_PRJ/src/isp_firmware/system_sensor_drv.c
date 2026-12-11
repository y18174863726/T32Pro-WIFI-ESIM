#include "riscv.h"
#include "lib_tisp.h"
#include "tx-isp-core.h"
#include "tx-isp-common.h"
#include "system_sensor_drv.h"

sensor_attr_t g_sensorAttr[4] = {0};

sensor_attr_t *get_sensor_attr(uint32_t vinum)
{
    return &g_sensorAttr[vinum];
}

static void sensor_hw_reset_enable(void)
{
}

static void sensor_hw_reset_disable(void)
{
}

static int32_t sensor_alloc_analog_gain(int32_t gain, sensor_context_t *p_ctx)
{
    unsigned int again = 0;
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;

    gain = attr->sensor_ctrl.alloc_again(gain, LOG2_GAIN_SHIFT, &again);
    p_ctx->again = again;
    /* printf("result gain is 0x%x\n",again); */

    return gain;
}

static int32_t sensor_alloc_analog_gain_short(int32_t gain, sensor_context_t *p_ctx)
{
#if 0
    unsigned int again = 0;
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;

    gain = attr->sensor_ctrl.alloc_again_short(gain, LOG2_GAIN_SHIFT, &again);
    p_ctx->again_short = again;
    /* printf("result gain is 0x%x\n",again); */
#endif
    return gain;
}

static int32_t sensor_alloc_digital_gain(int32_t gain, sensor_context_t *p_ctx)
{
#if 0
    unsigned int dgain = 0;
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;

    gain = attr->sensor_ctrl.alloc_dgain(gain, LOG2_GAIN_SHIFT, &dgain);
    p_ctx->dgain = dgain;
    /* printf("result gain is 0x%x\n",p_ctx->dgain.value); */
#endif

    return gain;
}

static int32_t sensor_alloc_digital_gain_short(int32_t gain, sensor_context_t *p_ctx)
{
#if 0
    unsigned int dgain = 0;
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;

    if(attr->sensor_ctrl.alloc_dgain_short == NULL){
        gain = 0;
        p_ctx->dgain_short = 0;
    } else {
        gain = attr->sensor_ctrl.alloc_dgain_short(gain, LOG2_GAIN_SHIFT, &dgain);
        p_ctx->dgain_short = dgain;
        /* printf("result gain is 0x%x\n",p_ctx->dgain.value); */
    }
#endif
    return gain;
}

static uint32_t sensor_alloc_integration_time(uint32_t int_time, sensor_context_t *p_ctx)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    unsigned int sensor_it = 0;

    if(attr->sensor_ctrl.alloc_integration_time == NULL){
        p_ctx->it = int_time;
    } else {
        int_time = attr->sensor_ctrl.alloc_integration_time(int_time, 0, &sensor_it);
        p_ctx->it = sensor_it;
    }

    return int_time;
}

static uint32_t sensor_alloc_integration_time_short(uint32_t int_time, sensor_context_t *p_ctx)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    unsigned int sensor_it = 0;

    if(attr->sensor_ctrl.alloc_integration_time == NULL){
        p_ctx->it_short = int_time;
    } else {
        int_time = attr->sensor_ctrl.alloc_integration_time_short(int_time, 0, &sensor_it);
        p_ctx->it_short = sensor_it;
    }

    return int_time;

}

static void sensor_set_integration_time(uint16_t int_time, sensor_param_t* param)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[param->sensor_ctx.sensor_id]->attr;
	 printf_debug("[ %s:%d ] it id is %d, it is %d,%d\n", __func__, __LINE__, param->sensor_ctx.sensor_id, attr->integration_time.value, int_time); 
	if(attr->sensor_ctrl.set_integration_time == NULL){
		return ;
	}
   // if(int_time != attr->integration_time.value){
        attr->integration_time.value = int_time;
        //设置长帧曝光
        attr->sensor_ctrl.set_integration_time(int_time);
   // }
}

static void sensor_set_integration_time_short(uint16_t int_time, sensor_param_t* param)
{
#if 0
    //printf("%s,%d: int_time = %d\n", __func__, __LINE__, int_time);
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[param->sensor_ctx.sensor_id]->attr;
    if(int_time != attr->integration_time_short.value){
        /* printf("%s,%d: int_time = %d\n", __func__, __LINE__, int_time); */
        attr->integration_time_short.value = int_time;
        //设置短帧曝光
    }
#endif
}

static void sensor_set_analog_gain(uint32_t again_reg_val, sensor_context_t *p_ctx)
{
	struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
	/* printf("[ %s:%d ] gain id is %d, gain is %d,%d\n", __func__, __LINE__, p_ctx->sensor_id, attr->again.value, again_reg_val); */
	if(attr->sensor_ctrl.set_analog_gain == NULL){
		return ;
	}
	//if(again_reg_val != attr->again.value){
		attr->again.value = again_reg_val;
		//设置增益
		attr->sensor_ctrl.set_analog_gain(again_reg_val);
	//}
}

static void sensor_set_analog_gain_short(uint32_t again_reg_val, sensor_context_t *p_ctx)
{
#if 0
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    if(again_reg_val != attr->again_short.value){
        attr->again_short.value = again_reg_val;
        //设置短帧增益
    }
#endif
}

static void sensor_set_digital_gain(uint32_t dgain_reg_val, sensor_context_t *p_ctx)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    if(dgain_reg_val != attr->dgain.value){
        attr->dgain.value = dgain_reg_val;
    }
}

static void sensor_set_digital_gain_short(uint32_t dgain_reg_val, sensor_context_t *p_ctx)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    if(dgain_reg_val != attr->dgain_short.value){
        attr->dgain_short.value = dgain_reg_val;
    }
}

static uint16_t sensor_get_normal_fps(sensor_param_t* param)
{
    unsigned int fps = g_ispcore->vin[param->sensor_ctx.sensor_id]->fps.value;
    return (((fps >> 16) / (fps & 0xffff)) << 8) + ((((fps >> 16) % (fps & 0xffff)) << 8) / (fps & 0xffff));
}

static uint16_t sensor_read_black_pedestal(int i,uint32_t gain)
{
    unsigned int black = 0;
    return black;
}

static void sensor_set_mode(uint8_t mode, sensor_param_t* param)
{
    /* unsigned char tx_mode = TX_ISP_SENSOR_PREVIEW_RES_MAX_FPS; */
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[param->sensor_ctx.sensor_id]->attr;
    struct tisp_mbus_framefmt *mbus = &(g_ispcore->vin[param->sensor_ctx.sensor_id]->mbus);
#if 0
    if(mode == SENSOR_SEQUENCE_PREVIEW_RES_MAX_FPS){
        tx_mode = TX_ISP_SENSOR_PREVIEW_RES_MAX_FPS;
    }else if(mode == SENSOR_SEQUENCE_FULL_RES_MAX_FPS){
        tx_mode = TX_ISP_SENSOR_FULL_RES_MAX_FPS;
    }else{
        printf("^^^ %s mode(%d) is invalid! ^^^\n",__func__, mode);
        return;
    }
#endif
    param->active.width = mbus->width;
    param->active.height = mbus->height;
    param->total.width = attr->total_width;
    param->total.height = attr->total_height;
    param->min_integration_time = attr->integration_time.min;
    param->max_integration_time = attr->integration_time.max;
    param->min_integration_time_short = attr->integration_time_short.min;
    param->max_integration_time_short = attr->integration_time_short.max;
    param->max_integration_time_long = attr->integration_time.max;
    param->integration_time_limit = attr->integration_time.max;
    param->mode = mode;
}

static void sensor_start_changes(sensor_context_t *p_ctx)
{
    /* struct tx_isp_subdev *sd = &g_ispcore->sd; */
    return;
    /* tx_isp_call_subdev_notify(sd, TX_ISP_EVENT_SENSOR_PREPARE_CHANGE, NULL); */
    //      printf("^^^ %s ^^^\n",__func__);
    // Does not support this function!
}

static void sensor_end_changes(sensor_context_t *p_ctx)
{
    /* struct tx_isp_subdev *sd = &g_ispcore->sd; */
    return;
    /* tx_isp_call_subdev_notify(sd, TX_ISP_EVENT_SENSOR_FINISH_CHANGE, NULL); */
    //      printf("^^^ %s ^^^\n",__func__);
    // Does not support this function!
}

static uint16_t sensor_get_id(sensor_context_t *p_ctx)
{
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[p_ctx->sensor_id]->attr;
    return attr->chip_id;
}

static void sensor_set_wdr_mode(uint8_t mode, sensor_param_t* param)
{
    //      printf("^^^ %s ^^^\n",__func__);
    // This sensor does not support native WDR
}

static uint32_t sensor_fps_control(uint8_t fps, sensor_param_t* param)
{
#if 0
    struct tx_isp_sensor_attribute *attr = g_ispcore->vin[param->sensor_ctx.sensor_id]->attr;

    param->total.width = attr->total_width;
    param->total.height = attr->total_height;
    param->min_integration_time = attr->integration_time.min;
    param->max_integration_time = attr->integration_time.max;
    param->min_integration_time_short = attr->integration_time_short.min;
    param->max_integration_time_short = attr->integration_time_short.max;
#endif
    return g_ispcore->vin[param->sensor_ctx.sensor_id]->fps.value;
}

#if 0
static void sensor_set_fps(uint32_t fps, sensor_param_t* param)
{
    /* struct tx_isp_sensor_attribute *attr = g_ispcore->vin[param->sensor_ctx.sensor_id].attr; */
    uint32_t *ori_fps = &g_ispcore->vin[param->sensor_ctx.sensor_id].fps;

    if (fps != *ori_fps) {
        g_ispcore->i2c_msgs[param->sensor_ctx.sensor_id][TX_ISP_I2C_SET_FPS].flag = 1;
        g_ispcore->i2c_msgs[param->sensor_ctx.sensor_id][TX_ISP_I2C_SET_FPS].value = fps;
        *ori_fps = fps;
    }
}
#endif

static void sensor_disable_isp(sensor_context_t *p_ctx)
{
}

static uint32_t sensor_get_lines_per_second(sensor_param_t* param)
{
    uint32_t lines_per_second=0;
    return lines_per_second;
}

static inline unsigned int fixed16_add_fixed16(unsigned int f1, unsigned int f2)
{
    unsigned int i = ((f1 >> TX_ISP_GAIN_FIXED_POINT) + (f2 >> TX_ISP_GAIN_FIXED_POINT)) << TX_ISP_GAIN_FIXED_POINT;
    unsigned int p = (f1 & ((1 << TX_ISP_GAIN_FIXED_POINT) - 1)) + (f2 & ((1 << TX_ISP_GAIN_FIXED_POINT) - 1));
    return i + p;
}

int sensor_init(int vinum)
{
	sensor_attr_t *stSensorAttr = &g_sensorAttr[vinum];
    struct tx_isp_sensor_attribute *attr = NULL;
    struct tx_isp_video_in *vin = NULL;
    vin = g_ispcore->vin[vinum];

    attr = vin->attr;
    if(NULL == attr){
        return -1;
    }
#if 1
    stSensorAttr->sensor_param.max_again = attr->again.max;
    stSensorAttr->sensor_param.max_dgain = attr->dgain.max;
    stSensorAttr->sensor_param.integration_time_apply_delay = attr->integration_time.apply_delay;
    stSensorAttr->sensor_param.analog_gain_apply_delay = attr->again.apply_delay;
    stSensorAttr->sensor_param.digital_gain_apply_delay = attr->dgain.apply_delay;
    stSensorAttr->sensor_param.analog_gain_short_apply_delay = attr->again_short.apply_delay;
    stSensorAttr->sensor_param.digital_gain_short_apply_delay = attr->dgain_short.apply_delay;
    stSensorAttr->sensor_param.min_integration_time = attr->integration_time.min;
    stSensorAttr->sensor_param.max_integration_time = attr->integration_time.max;
    stSensorAttr->sensor_param.min_integration_time_short = attr->integration_time_short.min;
    stSensorAttr->sensor_param.max_integration_time_short = attr->integration_time_short.max;
    stSensorAttr->sensor_param.max_again_short = attr->again_short.max;
    stSensorAttr->sensor_param.max_dgain_short = attr->dgain_short.max;
    stSensorAttr->sensor_param.fps                            = vin->fps.value;
    stSensorAttr->sensor_param.min_fps                        = vin->fps.min;
    stSensorAttr->sensor_param.max_fps                        = vin->fps.max;
    stSensorAttr->sensor_param.total.width                    = attr->total_width;
    stSensorAttr->sensor_param.total.height                   = attr->total_height;
    stSensorAttr->sensor_ctrl.hw_reset_disable = sensor_hw_reset_disable;
    stSensorAttr->sensor_ctrl.hw_reset_enable = sensor_hw_reset_enable;
    stSensorAttr->sensor_ctrl.alloc_analog_gain = sensor_alloc_analog_gain;
    stSensorAttr->sensor_ctrl.alloc_analog_gain_short = sensor_alloc_analog_gain_short;
    stSensorAttr->sensor_ctrl.alloc_digital_gain = sensor_alloc_digital_gain;
    stSensorAttr->sensor_ctrl.alloc_digital_gain_short = sensor_alloc_digital_gain_short;
    stSensorAttr->sensor_ctrl.alloc_integration_time = sensor_alloc_integration_time;
    stSensorAttr->sensor_ctrl.alloc_integration_time_short = sensor_alloc_integration_time_short;
    stSensorAttr->sensor_ctrl.set_integration_time = sensor_set_integration_time;
    stSensorAttr->sensor_ctrl.set_integration_time_short = sensor_set_integration_time_short;
    stSensorAttr->sensor_ctrl.start_changes = sensor_start_changes;
    stSensorAttr->sensor_ctrl.end_changes = sensor_end_changes;
    stSensorAttr->sensor_ctrl.set_analog_gain = sensor_set_analog_gain;
    stSensorAttr->sensor_ctrl.set_analog_gain_short = sensor_set_analog_gain_short;
    stSensorAttr->sensor_ctrl.set_digital_gain = sensor_set_digital_gain;
    stSensorAttr->sensor_ctrl.set_digital_gain_short = sensor_set_digital_gain_short;
    stSensorAttr->sensor_ctrl.get_normal_fps = sensor_get_normal_fps;
    stSensorAttr->sensor_ctrl.read_black_pedestal = sensor_read_black_pedestal;
    stSensorAttr->sensor_ctrl.set_mode = sensor_set_mode;
    stSensorAttr->sensor_ctrl.set_wdr_mode = sensor_set_wdr_mode;
    stSensorAttr->sensor_ctrl.fps_control = sensor_fps_control;
    stSensorAttr->sensor_ctrl.get_id = sensor_get_id;
    stSensorAttr->sensor_ctrl.disable_isp = sensor_disable_isp;
    stSensorAttr->sensor_ctrl.get_lines_per_second = sensor_get_lines_per_second;
    /* ctrl->set_fps = sensor_set_fps; */
#endif
	return 0;
}
