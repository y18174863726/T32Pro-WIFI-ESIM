#ifndef __FAST_START_PARAMS_H__
#define __FAST_START_PARAMS_H__

extern int ldc_mode;
extern int use_num_sensor;
extern int camera_mode;
extern int check_sensor_num;
extern unsigned long ir_switch_mode;
extern unsigned long photosensitive_value;
extern unsigned long isp_debug_flag;
extern unsigned long isp_skip_count;
extern unsigned long isp_discard_count;
extern unsigned long ir_threshold_min;
extern unsigned long ir_threshold_max;
extern unsigned long frame_channel_width[12];
extern unsigned long frame_channel_height[12];
extern unsigned long frame_channel_max_width[12];
extern unsigned long frame_channel_max_height[12];
extern unsigned long frame_channel_nrvbs[12];
extern unsigned long direct_mode_save_kernel_ch1;
extern unsigned long sensor_number;
extern unsigned long i2c_num;
extern unsigned long high_framerate_mode_num;
extern unsigned long high_framerate_kernel_mode_en;
extern unsigned long high_framerate_risc_v_mode_en;
extern unsigned long sensor_calibration_mode;
extern unsigned long sensor0_calibration_mode;
extern unsigned long sensor1_calibration_mode;
extern unsigned long frame_channel_i2d_pool[12];
extern int mdns_en;
extern unsigned int user_wdr_mode;
extern long g_day_ae_val;
extern long g_night_ae_val;
extern long g_ae_coeff;
extern long g_wb_r;
extern long g_wb_b;

extern unsigned int direct_mode;

/* TODO */
extern struct tx_isp_sensor_fast_attr sensor0;
extern struct tx_isp_sensor_fast_attr sensor1;
extern struct tx_isp_sensor_fast_attr sensor2;
extern struct tx_isp_sensor_fast_attr sensor3;

#endif /* __FAST_START_PARAMS_H__ */
