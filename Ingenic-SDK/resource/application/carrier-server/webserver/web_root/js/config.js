let pendingRequests = new Map();
const REQUEST_TIMEOUT = 4000;
// 当前选中的API
let currentCategory = 'SYSTEM';
let currentApi = 'IMPDBG';

const apiConfigs = {
    "SYSTEM": {
        "IMP_System_Info": {
            title: "System information", desc: "读取 SDK 版本、CPU/芯片型号和 IMP 时间戳", buttons: ["GET"],
            params: [{name: "version", type: "textarea", id: "version", rows: 1, value: "", desc: "只读"}, {name: "cpu", type: "textarea", id: "cpu", rows: 1, value: "", desc: "只读"}, {name: "timestamp", type: "number", id: "timestamp", value: 0, desc: "只读"}]
        },
        "IMP_System_ReadReg32": {
            title: "System / ReadReg32", desc: "读取指定物理地址的 32 位寄存器，仅建议用于已确认的寄存器", buttons: ["GET"],
            params: [{name: "寄存器地址", type: "text", id: "regAddr", value: "0x00000000", desc: "十六进制，格式 0x00000000~0xFFFFFFFF"}, {name: "读取值", type: "text", id: "value", value: "0x00000000", desc: "只读，返回格式 0x00000000~0xFFFFFFFF"}]
        },
        "IMP_System_RebaseTimeStamp": {
            title: "System / RebaseTimeStamp", desc: "设置 IMP 系统时间戳基准，basets 为微秒；int64 范围取决于目标 ABI", buttons: ["SET"],
            params: [{name: "基准时间戳(us)", type: "number", id: "basets", value: 0, desc: "int64，单位微秒"}]
        },
        "IMP_FrameSource_SetI2dAttr": {title:"FrameSource / I2D", desc:"配置旋转、镜像和翻转；rotate_angle 合法值为 0/90/180/270", buttons:["GET","SET"], params:[{name:"通道",type:"number",id:"channel",value:0,min:0,max:31},{name:"I2D使能",type:"checkbox",id:"i2d_enable",value:false},{name:"上下翻转",type:"checkbox",id:"flip_enable",value:false},{name:"左右镜像",type:"checkbox",id:"mirr_enable",value:false},{name:"旋转",type:"checkbox",id:"rotate_enable",value:false},{name:"角度",type:"number",id:"rotate_angle",value:0,allowed:[0,90,180,270]}]},
        "IMP_FrameSource_SetFrameDepth": {title:"FrameSource / Frame Depth", desc:"配置帧缓存深度", buttons:["GET","SET"], params:[{name:"通道",type:"number",id:"channel",value:0,min:0,max:31},{name:"深度",type:"number",id:"depth",value:0,min:0,max:32}]},
        "IMP_AI_SetVol": {title:"Audio AI / Volume",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AI device=1/channel=0；音量范围 -30~120",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:1,min:1,max:1},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:-30,max:120}]},
        "IMP_AO_SetVol": {title:"Audio AO / Volume",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AO device=0/channel=0；音量范围 -30~120",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:0,min:0,max:0},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:-30,max:120}]},
        "IMP_AI_SetGain": {title:"Audio AI / Gain",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AI device=1/channel=0；模拟增益范围 0~31",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:1,min:1,max:1},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:0,max:31}]},
        "IMP_AO_SetGain": {title:"Audio AO / Gain",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AO device=0/channel=0；模拟增益范围 0~31",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:0,min:0,max:0},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:0,max:31}]},
        "IMP_AI_SetDigitalGain": {title:"Audio AI / Digital Gain",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AI device=1/channel=0；数字增益范围 0~255",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:1,min:1,max:1},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:0,max:255}]},
        "IMP_AO_SetDigitalGain": {title:"Audio AO / Digital Gain",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AO device=0/channel=0；数字增益范围 0~255",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"audioDevId",value:0,min:0,max:0},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"数值",type:"number",id:"value",value:0,min:0,max:255}]},
        "IMP_AO_QueryChnStat": {title:"Audio AO / Channel Status",desc:"需使用 --audio 启动 carrier-server 后生效；当前活动端点为 AO device=0/channel=0",buttons:["GET"],params:[{name:"设备",type:"number",id:"audioDevId",value:0,min:0,max:0},{name:"通道",type:"number",id:"channel",value:0,min:0,max:0},{name:"总缓存",type:"number",id:"chnTotalNum",value:0},{name:"空闲缓存",type:"number",id:"chnFreeNum",value:0},{name:"忙缓存",type:"number",id:"chnBusyNum",value:0}]},
        "IMP_DMIC_SetLevel": {title:"DMIC / Volume and Gain",desc:"需使用 --audio 启动 carrier-server 后生效；DMIC 音量或增益，kind=0 为音量，kind=1 为增益",buttons:["GET","SET"],params:[{name:"设备",type:"number",id:"dmicDevId",value:0,min:0,max:1},{name:"通道",type:"number",id:"channel",value:0,min:0,max:15},{name:"类型",type:"number",id:"kind",value:0,min:0,max:1},{name:"数值",type:"number",id:"value",value:0,min:-30,max:120}]},
        "IMPDBG": {
            title: "IMPDBG ",
            desc: "usage: ./impdbg --option [args]; 输入 -- 后面的参数，例如 enc_info",
            buttons : ["GET"],
            params: [
                 {name: "option", type: "textarea", id: "option",rows: 1, value: "  ",desc: "eg: --enc_info"},
                 {name: "result", type: "textarea", id: "result",rows: 20, value: "  ",desc: ""}
            ]
        },
        "Change_Reslution": {
            title: "VENC - Change_Reslution",
            desc:"修改分辨率",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor1_res_en", type:"checkbox", id:"sensor1_res_en", value: true, desc: "[sensor1 切换分辨率使能,设置时有效]"},
                {name: "main_reslution", type: "select",id: "main_reslution",options: ["3840x2160", "2560x1440", "2304x1296", "1920x1080", "1280x720","2880x1620"],value: "3840x2160"},
                {name: "second_reslution", type: "select",id: "second_reslution",options: ["720x576", "640x360"],value: "640x360"},
                {name: "sensor2_res_en", type:"checkbox", id:"sensor2_res_en", value: true, desc: "[sensor2 切换分辨率使能,设置时有效]"},
                {name: "main_reslution", type: "select",id: "main_reslution1",options: ["3840x2160", "2560x1440", "2304x1296", "1920x1080", "1280x720","2880x1620"],value: "3840x2160"},
                {name: "second_reslution", type: "select",id: "second_reslution1",options: ["720x576", "640x360"],value: "640x360"},
                {name: "sensor3_res_en", type:"checkbox", id:"sensor3_res_en", value: true, desc: "[sensor3 切换分辨率使能,设置时有效]"},
                {name: "main_reslution", type: "select",id: "main_reslution2",options: ["3840x2160", "2560x1440", "2304x1296", "1920x1080", "1280x720","2880x1620"],value: "3840x2160"},
                {name: "second_reslution", type: "select",id: "second_reslution2",options: ["720x576", "640x360"],value: "640x360"},
                {name: "sensor4_res_en", type:"checkbox", id:"sensor4_res_en", value: true, desc: "[sensor4 切换分辨率使能,设置时有效]"},
                {name: "main_reslution", type: "select",id: "main_reslution3",options: ["3840x2160", "2560x1440", "2304x1296", "1920x1080", "1280x720","2880x1620"],value: "3840x2160"},
                {name: "second_reslution", type: "select",id: "second_reslution3",options: ["720x576", "640x360"],value: "640x360"}
                ]
        },
        "Change_StreamType": {
            title: "VENC - Change_StreamType",
            desc:"修改码流类型",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor1_mode_en", type:"checkbox", id:"sensor1_mode_en", value: true, desc: "[sensor1 切换码流类型 设置使能有效]"},
                {name: "main_type", type: "select",id: "main_mode",options: ["H265", "H264"],value: "H265"},
                {name: "second_type", type: "select",id: "second_mode",options: ["H265", "H264"],value: "H265"},
                {name: "sensor2_mode_en", type:"checkbox", id:"sensor2_mode_en", value: true, desc: "[sensor2 切换码流类型 设置使能有效]"},
                {name: "main_type", type: "select",id: "main_mode1",options: ["H265", "H264"],value: "H265"},
                {name: "second_type", type: "select",id: "second_mode1",options:["H265", "H264"],value: "H265"},
                {name: "sensor3_mode_en", type:"checkbox", id:"sensor3_mode_en", value: true, desc: "[sensor3 切换码流类型 设置使能有效]"},
                {name: "main_type", type: "select",id: "main_mode2",options: ["H265", "H264"],value: "H265"},
                {name: "second_type", type: "select",id: "second_mode2",options: ["H265", "H264"],value: "H265"},
                {name: "sensor4_mode_en", type:"checkbox", id:"sensor4_mode_en", value: true, desc: "[sensor4 切换码流类型 设置使能有效]"},
                {name: "main_type", type: "select",id: "main_mode3",options: ["H265", "H264"],value: "H265"},
                {name: "second_type", type: "select",id: "second_mode3",options: ["H265", "H264"],value: "H265"}
                ]
        },
        "LOGCAT": {
            title: "LOGCAT ",
            desc: " ./logcat ",
            buttons : ["GET"],
            params: [
                 {name: "result", type: "textarea", id: "result",rows: 20, value: "  ",desc: ""}
            ]
        }
    },
    "OSD": {
        "ISP_OSD": {
            title: "ISP_OSD ",
            desc: "支持画线、画框、遮挡、文字(不支持汉字,最多55个字符)",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "line_enable", type:"checkbox", id:"line_enable", value: false, desc: "画线使能"},
                 {name: "line_num", type: "number",id: "line_num",value: 0,min: 0, max: 4,desc:"线的数量 第N条坐标是下面的加上一定的偏移"},
                 {name: "start_x", type: "number",id: "l_start_x",value: 0,min: 0, max: 3840,desc:"起始点x坐标"},
                 {name: "start_y", type: "number",id: "l_start_y",value: 0,min: 0, max: 3840,desc:"起始点y坐标"},
                 {name: "end_x", type: "number",id: "l_end_x",value: 0,min: 0, max: 3840,desc:"结束点x坐标"},
                 {name: "end_y", type: "number",id: "l_end_y",value: 0,min: 0, max: 3840,desc:"结束点y坐标"},
                 {name: "wind_enable", type:"checkbox", id:"wind_enable", value: false, desc: "画框使能"},
                 {name: "wind_num", type: "number",id: "wind_num",value: 0,min: 0, max: 4,desc:"框的数量 第N个框的坐标是下面的加上一定的偏移"},
                 {name: "left", type: "number",id: "w_left",value: 0,min: 0, max: 3840,desc:"左上点x坐标"},
                 {name: "top", type: "number",id: "w_top",value: 0,min: 0, max: 3840,desc:"左上点y坐标"},
                 {name: "width", type: "number",id: "w_width",value: 0,min: 0, max: 3840,desc:"宽"},
                 {name: "height", type: "number",id: "w_height",value: 0,min: 0, max: 3840,desc:"高"},
                 {name: "cover_enable", type:"checkbox", id:"cover_enable", value: false, desc: "遮挡使能"},
                 {name: "cover_num", type: "number",id: "cover_num",value: 0,min: 0, max: 1,desc:"独立遮挡区域数量，当前最多1个"},
                 {name: "left", type: "number",id: "c_left",value: 0,min: 0, max: 3840,desc:"左上点x坐标"},
                 {name: "top", type: "number",id: "c_top",value: 0,min: 0, max: 3840,desc:"左上点y坐标"},
                 {name: "width", type: "number",id: "c_width",value: 0,min: 0, max: 3840,desc:"宽"},
                 {name: "height", type: "number",id: "c_height",value: 0,min: 0, max: 3840,desc:"高"},
                 {name: "text_enable", type:"checkbox", id:"text_enable", value: false, desc: "文本使能"},
                 {name: "text", type: "textarea", id: "text",rows: 1, value: "  ",desc: "自定义文本最多55个字符"},
                 {name: "left", type: "number",id: "t_left",value: 0,min: 0, max: 3840,desc:"起始点x坐标"},
                 {name: "top", type: "number",id: "t_top",value: 0,min: 0, max: 3840,desc:"起始点y坐标"}
            ]
        }
    },
     "IVS": {
        "IVS_ENABLE": {
            title: "IVS 开关 ",
            desc: "是否打开算法",
            buttons : ["GET","SET"],
            params: [
                 {name: "ivs_enable", type:"checkbox", id:"ivs_enable", value: false, desc: "算法使能"}
            ]
        },
        "IVS_FPS": {
            title: "IVS 帧率获取 ",
            desc: "获取算法帧率",
            buttons : ["GET"],
            params: [
                {name: "fps", type: "number",id: "fps",value: 0,min: 0, max: 30,desc:"算法帧率"}
            ]
        }
    },
    "IRCUT": {
        "IRCUT_ENABLE": {
            title: "ircut开关",
            desc: "是否打开ircut 白天红膜过滤红外线，夜晚绿膜",
            buttons : ["GET","SET"],
            params: [
                 {name: "ircut_enable", type:"checkbox", id:"ircut_enable", value: false, desc: "勾上为白天红色膜，反之夜晚 （仅配置）"}
            ]
        },
        "DAYNIGHTMODE_AND_IRCUT": {
            title: "ISP - IMP_ISP_Tuning_GetISPRunningMode and ircut",
            desc: "调整日夜模式并且同时开关闭ircut，白天红膜过滤红外线，夜晚绿膜",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                { name: "日夜模式", type: "number", id: "daynightmode", value: 0, min: 0, max: 1,desc: "[0:日模式且镜头红膜过滤红外线, 1:夜模式且镜头绿膜]"}]
        }
    },
    "ISP": {
        "IMP_ISP_Tuning_SetMaskBlock": {
            title: "ISP - IMP_ISP_Tuning_SetMaskBlock", desc: "配置 ISP 通道遮挡块", buttons: ["GET", "SET"],
            params: [
                {name: "sensor", type: "number", id: "channel", value: 0, min: 0, max: 3}, {name: "通道", type: "number", id: "chx", value: 0, min: 0, max: 2}, {name: "块号", type: "number", id: "pinum", value: 0, min: 0, max: 3}, {name: "使能", type: "checkbox", id: "mask_en", value: false}, {name: "top", type: "number", id: "mask_pos_top", value: 0, min: 0}, {name: "left", type: "number", id: "mask_pos_left", value: 0, min: 0}, {name: "width", type: "number", id: "mask_width", value: 320, min: 0}, {name: "height", type: "number", id: "mask_height", value: 240, min: 0}, {name: "颜色类型", type: "number", id: "mask_type", value: 1, min: 0, max: 1}, {name: "R", type: "number", id: "r_value", value: 0, min: 0, max: 255}, {name: "G", type: "number", id: "g_value", value: 0, min: 0, max: 255}, {name: "B", type: "number", id: "b_value", value: 0, min: 0, max: 255}, {name: "Y", type: "number", id: "y_value", value: 0, min: 0, max: 255}, {name: "U", type: "number", id: "u_value", value: 128, min: 0, max: 255}, {name: "V", type: "number", id: "v_value", value: 128, min: 0, max: 255}
            ]
        },
        "IMP_ISP_SetFrameDropOnce": {
            title: "ISP - IMP_ISP_SetFrameDropOnce", desc: "配置一次性丢帧", buttons: ["GET", "SET"],
            params: [{name: "sensor", type: "number", id: "channel", value: 0, min: 0, max: 3}, {name: "ch0使能", type: "number", id: "ch0_enable", value: 0, min: 0, max: 1}, {name: "ch0周期", type: "number", id: "ch0_lsize", value: 3, min: 0, max: 31}, {name: "ch0标记", type: "number", id: "ch0_fmark", value: 5, min: 0}, {name: "ch1使能", type: "number", id: "ch1_enable", value: 0, min: 0, max: 1}, {name: "ch1周期", type: "number", id: "ch1_lsize", value: 3, min: 0, max: 31}, {name: "ch1标记", type: "number", id: "ch1_fmark", value: 5, min: 0}, {name: "ch2使能", type: "number", id: "ch2_enable", value: 0, min: 0, max: 1}, {name: "ch2周期", type: "number", id: "ch2_lsize", value: 3, min: 0, max: 31}, {name: "ch2标记", type: "number", id: "ch2_fmark", value: 5, min: 0}]
        },
        "IMP_ISP_Tuning_GetSensorFPS": {
            title: "ISP - IMP_ISP_Tuning_GetSensorFPS",
            desc: "配置sensor帧率",
            buttons : ["SET","GET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "帧率", type: "number", id: "sensorfps", value: 15, min: 1, max: 30,desc:"[1-30]"}
            ]
        },
        "IMP_ISP_Tuning_GetBrightness": {
            title: "ISP - IMP_ISP_Tuning_GetBrightness",
            desc: "配置ISP对比度、亮度、饱和度、锐度、色调等参数",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                { name: "亮度", type: "number", id: "brightness", value: 128, min: 0, max: 255,desc:"[0-255]" },
                { name: "对比度", type: "number", id: "contrast", value: 128, min: 0, max: 255,desc:"[0-255]" },
                { name: "锐度", type: "number", id: "sharpness", value: 128, min: 0, max: 255,desc:"[0-255]"  },
                { name: "饱和度", type: "number", id: "saturation", value: 128, min: 0, max: 255,desc:"[0-255]"  },
                { name: "色调", type: "number", id: "bcshhue", value: 128, min: 0, max: 255,desc:"[0-255]"  }]
        },
        "IMP_ISP_Tuning_GetISPRunningMode": {
            title: "ISP - IMP_ISP_Tuning_GetISPRunningMode",
            desc: "调整日夜模式",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "自动切换", type: "checkbox", id: "autoir", value: true, desc: "勾上=自动日夜切换, 不勾=手动模式"},
                { name: "日夜模式", type: "number", id: "daynightmode", value: 0, min: 0, max: 1,desc: "[0:日模式,1:夜模式]"}]
        },
        "IMP_ISP_Tuning_GetHVFLIP": {
            title: "ISP - IMP_ISP_Tuning_GetHVFLIP",
            desc: "调整ISP或sensor翻转、镜像",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "sensor filp模式", type: "number", id: "sensor_mode", value: 0, min: 0, max: 3,desc: "[0:正常模式,1:镜像 2:翻转 3:翻转镜像]"},
                 {name: "isp filp模式", type: "number", id: "isp_mode", value: 0, min: 0, max: 3,desc: "[0:正常模式,1:镜像 2:翻转 3:翻转镜像]"},
                 {name: "提示", type:"static",desc: "[sensor和isp不可以同时镜像或同时翻转]"}
                ]
        },
        "IMP_ISP_Tuning_SwitchBin": {
            title: "ISP - IMP_ISP_Tuning_SwitchBin",
            desc: "切换bin 文件,如果切换日夜模式bin文件需要搭配IMP_ISP_Tuning_GetISPRunningMode这个接口",
            buttons : ["SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "日夜模式", type: "number", id: "bin_mode", value: 0, min: 0, max: 3,desc: "[0:日模式 1:夜模式 2:宽动态日模式 3:宽动态夜模式]"},
                 {name: "bin文件路径", type: "textarea", id: "bin_name",rows: 1, value: "  ",desc: "eg:/etc/sensor/gc2063-PRJ007-day.bin"}
                ]
        },
        "IMP_ISP_Tuning_GetAEFlickerFlag": {
            title: "ISP - IMP_ISP_Tuning_GetAEFlickerFlag - IMP_ISP_Tuning_SetAntiFlickerAttr",
            desc: "依据水波纹存在标志设置获取水波纹属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "是否有水波纹", type:"checkbox", id:"flicker_flag", value: false, desc: "[水波纹标志位,不可设置只能获取，只读属性]"},
                 {name: "水波纹模式", type: "number",id: "flicker_mode",value: 0,min: 0, max: 2,desc:"[0:disable 1:normal 2:auto]"},
                 {name: "水波纹频率", type: "number",id: "flicker_freq",value: 0,min: 0, max: 1,desc:"[50HZ 、60HZ]"}
                ]
        },
        "IMP_ISP_Tuning_GetAutoZoom": {
            title: "ISP - IMP_ISP_Tuning_GetAutoZoom",
            desc:"auto zoom 缩放倍数有限制,尽量小,不同sensor限制也不一,不然会容易overflow",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "left", type:"number", id:"left", value: 0, min: 0, max: 3840,desc: "请根据实际分辨率配置[0-3840]"},
                 {name: "top", type: "number",id: "top",value: 0,min: 0, max: 2160,desc:"请根据实际分辨率配置[0-2160]"},
                 {name: "width", type: "number",id: "width",value: 0,min: 0, max: 3840,desc:"请根据实际分辨率配置[0-3840]"},
                 {name: "height", type: "number",id: "height",value: 0,min: 0, max: 2160,desc:"请根据实际分辨率配置[0-2160]"}
                ]
        },
        "IMP_ISP_Tuning_GetModuleControl": {
            title: "ISP - IMP_ISP_Tuning_GetModuleControl",
            desc:"模块控制接口，不需要过那个模块时关闭对应模块",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "DPC", type:"checkbox", id:"dpc", value: false, desc: "bypass dpc"},
                {name: "GIB", type:"checkbox", id:"gib", value: false, desc: "bypass gib"},
                {name: "LSC", type:"checkbox", id:"lsc", value: false, desc: "bypass lsc"},
                {name: "AWBG", type:"checkbox", id:"awbg", value: false, desc: "bypass awbg"},
                {name: "TMO", type:"checkbox", id:"tmo", value: false, desc: "bypass tmo"},
                {name: "DMSC", type:"checkbox", id:"dmsc", value: false, desc: "bypass dmsc"},
                {name: "CCM", type:"checkbox", id:"ccm", value: false, desc: "bypass ccm"},
                {name: "GAMMA", type:"checkbox", id:"gamma", value: false, desc: "bypass gamma"},
                {name: "DEFOG", type:"checkbox", id:"defog", value: false, desc: "bypass defog"},
                {name: "CSC", type:"checkbox", id:"csc", value: false, desc: "bypass csc"},
                {name: "LCE", type:"checkbox", id:"lce", value: false, desc: "bypass lce"},
                {name: "MDNS", type:"checkbox", id:"mdns", value: false, desc: "bypass mdns"},
                {name: "YDNS", type:"checkbox", id:"ydns", value: false, desc: "bypass ydns"},
                {name: "BCSH", type:"checkbox", id:"bcsh", value: false, desc: "bypass bcsh"},
                {name: "CLM", type:"checkbox", id:"clm", value: false, desc: "bypass clm"},
                {name: "YSP", type:"checkbox", id:"ysp", value: false, desc: "bypass ysp"},
                {name: "SDNS", type:"checkbox", id:"sdns", value: false, desc: "bypass sdns"},
                {name: "CDNS", type:"checkbox", id:"cdns", value: false, desc: "bypass cdns"},
                {name: "CSCCR", type:"checkbox", id:"csccr", value: false, desc: "bypass csccr"},
                {name: "RDNS", type:"checkbox", id:"rdns", value: false, desc: "bypass rdns"},
                {name: "DECMP", type:"checkbox", id:"decmp", value: false, desc: "bypass decmp"},
                {name: "WDR", type:"checkbox", id:"wdr", value: false, desc: "bypass wdr"}
                ]
            },
            "IMP_ISP_Tuning_GetModule_Ratio": {
            title: "ISP - IMP_ISP_Tuning_GetModule_Ratio",
            desc:"设置各个模块的强度 ",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "module_seq", type:"number", id:"seq", value: 0, min: 0, max: 4,desc:"[0:2D降噪 1:3D降噪 2:DRC 3:DPC 4:DFLOG]"},
                {name: "ratio", type:"number", id:"ratio", value: 128, min: 0, max: 256,desc:"[128为默认强度,大于128增加强度,小于128降低强度]"}
                ]
            },
            "IMP_ISP_Tuning_GetWdrOutputMode": {
            title: "ISP - IMP_ISP_Tuning_GetWdrOutputMode",
            desc:"线性wdr切换",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "wdr是否开启", type:"checkbox", id:"wdr_enable", value: false,desc:"[不支持设置,仅获取当前wdr是否开启]"},
                {name: "mode", type:"number", id:"mode", value: 0, min: 0, max: 3,desc:"[0:12bit混合模式 1:长帧模式 2短帧模式: 3:16bit混合模式]"}
                ]
            },
            "IMP_ISP_GetFrameDrop": {
            title: "ISP - IMP_ISP_GetFrameDrop",
            desc:"设置isp丢帧属性 每接收(lsize+1)帧就会丢(fmark无效位数)帧,例如:lsize=3,fmark=0x5(每4帧丢第2和第4帧)",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "channel1_enable", type:"checkbox", id:"channel1_enable", value: false,desc:"[通道1丢帧配置是否使能]"},
                {name: "channel1_size", type:"number", id:"channel1_size", value: 0, min: 0, max: 31,desc:"[sum (range:0~31)]"},
                {name: "channel1_mark", type:"number", id:"channel1_mark", value: 0, min: 0, max: 256,desc:"[bit mark(1:output 0:drop)]"},
                {name: "channel2_enable", type:"checkbox", id:"channel2_enable", value: false,desc:"[通道2丢帧配置是否使能]"},
                {name: "channel2_size", type:"number", id:"channel2_size", value: 0, min: 0, max: 31,desc:"[sum (range:0~31)]"},
                {name: "channel2_mark", type:"number", id:"channel2_mark", value: 0, min: 0, max: 256,desc:"[bit mark(1:output 0:drop)]"},
                {name: "channel3_enable", type:"checkbox", id:"channel3_enable", value: false,desc:"[通道3丢帧配置是否使能]"},
                {name: "channel3_size", type:"number", id:"channel3_size", value: 0, min: 0, max: 31,desc:"[sum (range:0~31)]"},
                {name: "channel3_mark", type:"number", id:"channel3_mark", value: 0, min: 0, max: 256,desc:"[bit mark(1:output 0:drop)]"}
                ]
            },
            "IMP_ISP_Tuning_GetAeExprInfo": {
            title: "ISP - IMP_ISP_Tuning_GetAeExprInfo",
            desc:"获取、设置AE曝光信息 其中AeIntegrationTime、AeMaxIntegrationTime会根据不同sensor被限制",
            buttons : ["GET","SET"],
            params: [
                {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                {name: "是否手动设置", type:"checkbox", id:"ismanual", value: true, desc: "[以下的参数是否手动设置,提供这个配置仅为可以还原自动,不勾选时,参数值无效]"},
                {name: "AeIntegrationTimeUnit", type:"number", id:"AeIntegrationTimeUnit", value: 0, min: 0, max: 1,desc:"[AE曝光单位 0:line 1:us]"},
                {name: "AeIntegrationTime", type:"number", id:"AeIntegrationTime", value: 0, min: 0, max: 65535,desc:"[AE手动模式下的曝光值]"},
                {name: "AeAGain", type:"number", id:"AeAGain", value: 0, min: 0, max: 65535,desc:"[AE Sensor 模拟增益值，单位是倍数 x 1024]"},
                {name: "AeDGain", type:"number", id:"AeDGain", value: 0, min: 0, max: 65535,desc:"[AE Sensor数字增益值,单位是倍数 x 1024]"},
                {name: "AeIspDGain", type:"number", id:"AeIspDGain", value: 0, min: 0, max: 65535,desc:"[AE ISP 数字增益值，单位倍数 x 1024]"},
                {name: "AeMinIntegrationTime", type:"number", id:"AeMinIntegrationTime", value: 0, min: 0, max: 65535,desc:"[AE最小曝光时间]"},
                {name: "AeMinAGain", type:"number", id:"AeMinAGain", value: 0, min: 0, max: 65535,desc:"[最小模拟增益值，单位是倍数 x 1024]"},
                {name: "AeMinDgain", type:"number", id:"AeMinDgain", value: 0, min: 0, max: 65535,desc:"[最小数字增益值,单位是倍数 x 1024]"},
                {name: "AeMinIspDGain", type:"number", id:"AeMinIspDGain", value: 0, min: 0, max: 65535,desc:"[AE 最小ISP 数字增益值，单位倍数 x 1024]"},
                {name: "AeMaxIntegrationTime", type:"number", id:"AeMaxIntegrationTime", value: 0, min: 0, max: 65535,desc:"[AE最大曝光时间]"},
                {name: "AeMaxAGain", type:"number", id:"AeMaxAGain", value: 0, min: 0, max: 65535,desc:"[最大模拟增益值，单位是倍数 x 1024]"},
                {name: "AeMaxDgain", type:"number", id:"AeMaxDgain", value: 0, min: 0, max: 65535,desc:"[最大数字增益值,单位是倍数 x 1024]"},
                {name: "AeMaxIspDGain", type:"number", id:"AeMaxIspDGain", value: 0, min: 0, max: 65535,desc:"[AE ISP 数字增益值，单位倍数 x 1024]"}
                ]
            },
            "IMP_ISP_Tuning_GetGammaAttr": {
            title: "ISP - IMP_ISP_Tuning_GetGammaAttr",
            desc: "设置、获取gmma 参数 gamma_table gamma[129] 仅user自定义模式配置有效",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "Curve_type", type: "number", id: "Curve_type", value: 0, min: 0, max: 3,desc: "[0:default 1:srgb 2:rec709 3:hdr 4:user]"},
                 {name: "gamma_table[129]", type: "textarea", id: "gamma_table",rows: 5, value: "  ",desc: "gamma量化表 gamma[129] 仅user自定义模式有效 eg:[1,1,...1,1] 请以中括号格式输入"}
                ]
            },
             "IMP_ISP_Tuning_GetAeTargetAttr": {
            title: "ISP - IMP_ISP_Tuning_GetAeTargetAttr",
            desc: "设置、获取AE目标属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "atCompEn", type:"checkbox", id:"atCompEn", value: true, desc: "[AE Target补偿使能]"},
                 {name: "atComp", type: "number", id: "atComp", value: 0,min: 0, max: 255,desc: "[AE Target补偿值 小于128变暗 大于128变亮]"},
                 {name: "atListEn", type:"checkbox", id:"atListEn", value: true, desc: "[目标亮度使能]"},
                 {name: "atList[15]", type: "textarea", id: "atList",rows: 1, value: "  ",desc: "目标亮度表"},
                 {name: "evListEn", type:"checkbox", id:"evListEn", value: true, desc: "[曝光增益使能]"},
                 {name: "evList[15]", type: "textarea", id: "evList",rows: 1, value: "  ",desc: "曝光增益表"}
                ]
            },
            "IMP_ISP_Tuning_GetCCMAttr": {
            title: "ISP - IMP_ISP_Tuning_GetCCMAttr",
            desc: "设置、获取CCM属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "ccmManualEn", type:"checkbox", id:"ManualEn", value: true, desc: "[手动ccm使能]"},
                 {name: "SatEn", type:"checkbox", id:"SatEn", value: true, desc: "[手动模式下饱和度使能]"},
                 {name: "ColorMatrix[9]", type: "textarea", id: "ColorMatrix",rows: 1, value: "  ",desc: "颜色矩阵,每个值的范围[-8,8]"}
                ]
            },
            "IMP_ISP_Tuning_GetISPCSCAttr": {
            title: "ISP - IMP_ISP_Tuning_GetISPCSCAttr",
            desc: "设置、获取CSC属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "ColorGamut", type: "number",id: "ColorGamut",value: 0,min: 0, max: 6,desc:"0:BT601_FULL 1:BT601_LIMITED 2:BT709_FULL 3:BT709_LIMITED 4:BT2020_FULL 5:BT2020_LIMITED 6:USER"},
                 {name: "Matrix.CscCoef[9]", type: "textarea", id: "MatrixCscCoef",rows: 1, value: "  ",desc: "USER模式下RGB2YUV 3x3矩阵"},
                 {name: "Matrix.CscOffset[2]", type: "textarea", id: "MatrixCscOffset",rows: 1, value: "  ",desc: "USER模式下RGB2YUV [0] Y偏移值 [1] UV偏移值"},
                 {name: "Matrix.CscClip[4]", type: "textarea", id: "MatrixCscClip",rows: 1, value: "  ",desc: "USER模式下RGB2YUV Y最小值,Y最大值,UV最小值,UV最大值"},
                 {name: "MatrixIn.CscCoef[9]", type: "textarea", id: "MatrixInCscCoef",rows: 1, value: "  ",desc: "USER模式下YUV2RGB 3x3矩阵"},
                 {name: "MatrixIn.CscOffset[2]", type: "textarea", id: "MatrixInCscOffset",rows: 1, value: "  ",desc: "USER模式下YUV2RGB [0] Y偏移值 [1] UV偏移值"},
                 {name: "MatrixIn.CscClip[4]", type: "textarea", id: "MatrixInCscClip",rows: 1, value: "  ",desc: "USER模式下YUV2RGB Y最小值,Y最大值,UV最小值,UV最大值"}
                ]
            },
            "IMP_ISP_Tuning_GetAeStartAttr": {
            title: "ISP - IMP_ISP_Tuning_GetAeStartAttr",
            desc: "设置、获取ae起始点属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "enable", type:"checkbox", id:"enable", value: true, desc: "[Enable the start point of AE]"},
                 {name: "value", type: "number",id: "value",value: 1,min: 1, max: 4,desc:"[EV value of AE starting point]"}
                ]
            },
            "IMP_ISP_Tuning_GetAwbAttr": {
            title: "ISP - IMP_ISP_Tuning_GetAwbAttr",
            desc: "设置、获取awb属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "mode", type: "number",id: "mode",value: 0,min: 0, max: 9,desc:"[0:自动 1:手动 2:晴天 3:阴天 4:白炽灯 5:荧光灯 6:黄昏 7:阴影 8:暖色荧光灯 9:自定义(暂不支持)]"},
                 {name: "rgain", type: "number",id: "rgain",value: 0,min: 0, max: 65535,desc:"[白平衡R通道增益]"},
                 {name: "bgain", type: "number",id: "bgain",value: 0,min: 0, max: 65535,desc:"[白平衡B通道增益]"},
                 {name: "awb_frz", type:"checkbox", id:"awb_frz", value: true, desc: "[白平衡frzzen 使能]"},
                 {name: "customEn", type:"checkbox", id:"customEn", value: true, desc: "[白平衡自定义模式使能]"},
                 {name: "gainH_rgain", type: "number",id: "gainH_rgain",value: 0,min: 0, max: 65535,desc:"[白平衡高色温R通道增益]"},
                 {name: "gainH_bgain", type: "number",id: "gainH_bgain",value: 0,min: 0, max: 65535,desc:"[白平衡高色温B通道增益]"},
                 {name: "gainM_rgain", type: "number",id: "gainM_rgain",value: 0,min: 0, max: 65535,desc:"[白平衡中色温R通道增益]"},
                 {name: "gainM_bgain", type: "number",id: "gainM_bgain",value: 0,min: 0, max: 65535,desc:"[白平衡中色温B通道增益]"},
                 {name: "gainL_rgain", type: "number",id: "gainL_rgain",value: 0,min: 0, max: 65535,desc:"[白平衡低色温R通道增益]"},
                 {name: "gainL_bgain", type: "number",id: "gainL_bgain",value: 0,min: 0, max: 65535,desc:"[白平衡低色温B通道增益]"},
                 {name: "ct_node[4]", type: "textarea", id: "ct_node",rows: 1, value: "  ",desc: "白平衡通道增益偏移的节点"}
                ]
            },
            "IMP_ISP_Tuning_GetAeLightCompensation": {
            title: "ISP - IMP_ISP_Tuning_GetAeLightCompensation",
            desc: "设置AE强光抑制或者背光补偿属性",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "mode", type: "number",id: "mode",value: 0,min: 0, max: 2,desc:"[0:disable 1:HLC 2:BLC]"},
                 {name: "strength", type: "number",id: "strength",value: 1,min: 1, max: 128,desc:"[1-128]"}
                ]
            },
            "IMP_ISP_Tuning_GetAwbGlobalStatistics": {
            title: "ISP - IMP_ISP_Tuning_GetAwbGlobalStatistics",
            desc: "获取AWB全局统计值",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "r_gain", type: "number",id: "r_gain",value: 0,min: 0, max: 4095,desc:"白平衡全局加权统计值 rgain [0 ~ 4095]"},
                 {name: "b_gain", type: "number",id: "b_gain",value: 0,min: 0, max:4095,desc:"白平衡全局加权统计值 bgain [0 ~ 4095]"},
                 {name: "gol_r_gain", type: "number",id: "gol_r_gain",value: 0,min: 0, max: 4095,desc:"白平衡全局统计值 rgain[0 ~ 4095]"},
                 {name: "gol_b_gain", type: "number",id: "gol_b_gain",value: 0,min: 0, max:4095,desc:"白平衡全局统计值 bgain [0 ~ 4095]"},
                ]
            },
            "IMP_ISP_Tuning_GetAwbStatistics": {
            title: "ISP - IMP_ISP_Tuning_GetAwbStatistics",
            desc: "获取AWB统计值",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "awb_r[32][32]", type: "textarea", id: "awb_r",rows: 5, value: "",desc: " AWB R统计值"},
                 {name: "awb_g[32][32]", type: "textarea", id: "awb_g",rows: 5, value: "",desc: " AWB G统计值"},
                 {name: "awb_b[32][32]", type: "textarea", id: "awb_b",rows: 5, value: "",desc: " AWB B统计值"}
                ]
            },
            "IMP_ISP_Tuning_GetAeWeight": {
            title: "ISP - IMP_ISP_Tuning_GetAeWeight",
            desc: "获取AE统计区域的权重",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "weight[15][15]", type: "textarea", id: "weight",rows: 5, value: "  ",desc: " AE统计区域的权重"}
                ]
            },
            "IMP_ISP_Tuning_GetAeExpList": {
            title: "ISP - IMP_ISP_Tuning_SetAeExpList",
            desc: "设置AE曝光表,这个接口设置完帧率会变，但要保持多摄帧率一致，因此不支持多摄",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "mode", type:"checkbox", id:"mode", value: 0, desc: "Ae 曝光表功能开关"},
                 {name: "elist[80]", type: "textarea", id: "elist",rows: 5, value: "  ",desc: "列顺序说明：预留 | 曝光时间(us) | again | dgain |"}
                ]
            },
            "IMP_ISP_GetSensorRegister": {
            title: "ISP - IMP_ISP_GetSensorRegister",
            desc: "获取、设置ISP寄存器",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "addr", type: "textarea",id: "addr",rows: 1, value: "  ",desc:"寄存器地址"},
                 {name: "value", type: "textarea",id: "value",rows: 1, value: "  ",desc:"寄存器值"}
                ]
            },
            "IMP_ISP_Tuning_GetSensorAttr": {
            title: "ISP - IMP_ISP_Tuning_GetSensorAttr",
            desc: "获取sensor属性 ",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "hts", type: "number",id: "hts",value: 0,min: 0, max: 4095,desc:"sensor的hts"},
                 {name: "vts", type: "number",id: "vts",value: 0,min: 0, max:4095,desc:"sensor的vts"},
                 {name: "fps", type: "number",id: "fps",value: 0,min: 0, max: 4095,desc:"sensor的fps,fps获取的值是十六进制 高16bit为fps分子 低16bit为分母"},
                 {name: "width", type: "number",id: "width",value: 0,min: 0, max:4095,desc:"sensor的width"},
                 {name: "height", type: "number",id: "height",value: 0,min: 0, max:4095,desc:"sensor的height"}
                ]
            },
            "IMP_ISP_HB_GetAttr": {
            title: "ISP - IMP_ISP_HB_GetAttr",
            desc: "设置双摄情况下主次摄之间hb大小",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "time", type: "number",id: "time",value: 0,min: 0, max: 4095,desc:"hb的time"}
                ]
            },
            "IMP_ISP_Tuning_SetScalerLv": {
            title: "ISP - IMP_ISP_Tuning_SetScalerLv",
            desc: "设置Scaler 缩放的方法及等级",
            buttons : ["SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "chx", type: "number",id: "chx",value: 0,min: 0, max: 2,desc:"通道索引[0-2] "},
                 {name: "mode", type: "number",id: "mode",value: 0,min: 0, max: 1,desc:"[0:cruve 1:weight]"},
                 {name: "level", type: "number",id: "level",value: 0,min: 0, max: 128,desc:"缩放清晰度等级[0-128]"}
                ]
            },
            "IMP_ISP_GetCsccrMode": {
            title: "ISP - IMP_ISP_GetCsccrMode",
            desc: "设置CSCR的工作模式(注意:parameters只有在自定义模式下才需要配置,其他模式不需要去设置参数)",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "mode", type: "number",id: "mode",value: 0,min: 0, max: 3,desc:"[0:default 1:STRETCH模式 2:COMPRESS模式 3:自定义模式]"},
                 {name: "input_y_min", type: "number",id: "input_y_min",value: 0,min: 0, max:65535,desc:"y最小值"},
                 {name: "input_y_max", type: "number",id: "input_y_max",value: 0,min: 0, max: 65535,desc:"y最大值"},
                 {name: "output_y_min", type: "number",id: "output_y_min",value: 0,min: 0, max:65535,desc:"输出y最小值"},
                 {name: "output_y_max", type: "number",id: "output_y_max",value: 0,min: 0, max:65535,desc:"输出y最大值"},
                 {name: "input_uv_min", type: "number",id: "input_uv_min",value: 0,min: 0, max:65535,desc:"uv最小值"},
                 {name: "input_uv_max", type: "number",id: "input_uv_max",value: 0,min: 0, max: 65535,desc:"uv最大值"},
                 {name: "output_uv_min", type: "number",id: "output_uv_min",value: 0,min: 0, max:65535,desc:"输出uv最小值"},
                 {name: "output_uv_max", type: "number",id: "output_uv_max",value: 0,min: 0, max:65535,desc:"输出uv最大值"}
                ]
            },
            "IMP_ISP_Tuning_GetAFMetricesInfo": {
            title: "ISP - IMP_ISP_Tuning_GetAFMetricesInfo",
            desc: "获取AF统计值。 ",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "af_metrics", type: "number",id: "af_metrics",value: 0,min: 0, max: 3,desc:"AF主统计值"},
                 {name: "af_metrics_alt", type: "number",id: "af_metrics_alt",value: 0,min: 0, max:4095,desc:"AF次统计值"},
                 {name: "af_frame_num", type: "number",id: "af_frame_num",value: 0,min: 0, max: 4095,desc:"AF帧数"}
                ]
            },
            "IMP_ISP_Tuning_GetAeOnlyReadAttr": {
            title: "ISP - IMP_ISP_Tuning_GetAeOnlyReadAttr",
            desc: "获取Ae只读属性 ",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "TotalGainDb", type: "number",id: "TotalGainDb",value: 0,min: 0, max: 3,desc:"AE total gain,单位为db"},
                 {name: "TotalGainDbShort", type: "number",id: "TotalGainDbShort",value: 0,min: 0, max:65535,desc:"AE 短帧 total gain, 单位为db"},
                 {name: "ExposureValue", type: "number",id: "ExposureValue",value: 0,min: 0, max: 65535,desc:"AE 曝光值,为integration time x again x dgain"},
                 {name: "EVLog2", type: "number",id: "EVLog2",value: 0,min: 0, max:65535,desc:"AE 曝光值,此值经过log运算"},
                 {name: "luma", type: "number",id: "luma",value: 0,min: 0, max:65535,desc:"AE Luma值"},
                 {name: "luma_scence", type: "number",id: "luma_scence",value: 0,min: 0, max:65535,desc:"AE 场景Luma值"},
                 {name: "stable", type: "number",id: "stable",value: 0,min: 0, max: 65535,desc:"AE 收敛状态"},
                 {name: "target", type: "number",id: "target",value: 0,min: 0, max:65535,desc:"当前的目标亮度"},
                 {name: "ae_mean", type: "number",id: "ae_mean",value: 0,min: 0, max:65535,desc:"叠加权重之后,AE的当前的统计平均值"},
                 {name: "bv", type: "number",id: "bv",value: 0,min: 0, max:65535,desc:"环境亮度"}
                ]
            },
            "IMP_ISP_Tuning_GetAeStatistics": {
            title: "ISP - IMP_ISP_Tuning_GetAeStatistics",
            desc: "获取AE统计信息",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "ae_hist_5bin[5]", type: "textarea", id: "ae_hist_5bin",rows: 1, value: "",desc: "AE统计直方图bin值 [0 ~ 65535]"},
                 {name: "ae_hist_256bin[256]", type: "textarea", id: "ae_hist_256bin",rows: 8, value: "",desc: "AE统计直方图bin值, 为每个bin的实际pixel数量"},
                 {name: "statis[15][15]", type: "textarea", id: "statis",rows: 6, value: "",desc: "AE统计信息"}
                ]
            },
            "IMP_ISP_Tuning_GetAfWeight": {
            title: "ISP - IMP_ISP_Tuning_SetAfWeight",
            desc: "获取Af统计区域的权重",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 1, max: 4,desc:"[0-4] "},
                 {name: "weight[15][15]", type: "textarea", id: "weight",rows: 5, value: "",desc: " Af统计区域的权重"}
                ]
            },
            "IMP_ISP_Tuning_GetAwbWeight": {
            title: "ISP - IMP_ISP_Tuning_GetAwbWeight",
            desc: "获取AWB统计区域的权重",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 1, max: 4,desc:"[1-4] "},
                 {name: "weight[32][32]", type: "textarea", id: "weight",rows: 15, value: "",desc: " Awb统计区域的权重"}
                ]
            },
            "IMP_ISP_Tuning_GetAwbCtTrendOffset": {
            title: "ISP - IMP_ISP_Tuning_GetAwbCtTrendOffset",
            desc: "设置AWB色温倾向调节 ",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "thres_lm", type: "number",id: "thres_lm",value: 0,min: 0, max: 3,desc:"AWB 色温倾向调节的中低CT阈值,大于该阈值为中色温,低于该阈值为低色温"},
                 {name: "thres_hm", type: "number",id: "thres_hm",value: 0,min: 0, max:65535,desc:" AWB 色温倾向调节的中高CT阈值,大于该阈值为高色温,低于该阈值为中色温"},
                 {name: "gain_h_rgain", type: "number",id: "gain_h_rgain",value: 0,min: 0, max: 65535,desc:"AWB 色温倾向调节的高色温段"},
                 {name: "gain_h_bgain", type: "number",id: "gain_h_bgain",value: 0,min: 0, max:65535,desc:"AWB 色温倾向调节的高色温段"},
                 {name: "gain_m_rgain", type: "number",id: "gain_m_rgain",value: 0,min: 0, max: 65535,desc:"AWB 色温倾向调节的中色温段"},
                 {name: "gain_m_bgain", type: "number",id: "gain_m_bgain",value: 0,min: 0, max:65535,desc:"AWB 色温倾向调节的中色温段"},
                 {name: "gain_l_rgain", type: "number",id: "gain_l_rgain",value: 0,min: 0, max: 65535,desc:"AWB 色温倾向调节的低色温段"},
                 {name: "gain_l_bgain", type: "number",id: "gain_l_bgain",value: 0,min: 0, max:65535,desc:"AWB 色温倾向调节的低色温段"}
                ]
            },
            "IMP_ISP_Tuning_GetAwbOnlyReadAttr": {
            title: "ISP - IMP_ISP_Tuning_GetAwbOnlyReadAttr",
            desc: "获取AWB只读属性 ",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "ct", type: "number",id: "ct",value: 0,min: 0, max: 65535,desc:"白平衡当前色温值"},
                ]
            },
            "IMP_ISP_Tuning_GetFaceAeLuma": {
            title: "ISP - IMP_ISP_Tuning_GetFaceAeLuma",
            desc: "获取人脸相关luma值 ",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "global", type: "number",id: "global",value: 0,min: 0, max: 65535,desc:"全局统计值"},
                 {name: "roi", type: "number",id: "roi",value: 0,min: 0, max: 65535,desc:"roi值"}
                ]
            },
            "IMP_ISP_Tuning_GetFaceAe": {
            title: "ISP - IMP_ISP_Tuning_GetFaceAe",
            desc: "获取人脸曝光功能参数. ",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "enable", type:"checkbox", id:"enable", value: true, desc: "Face 功能开关"},
                 {name: "left", type: "number",id: "left",value: 0,min: 0, max: 65535,desc:"左"},
                 {name: "top", type: "number",id: "top",value: 0,min: 0, max: 65535,desc:"上"},
                 {name: "right", type: "number",id: "right",value: 0,min: 0, max: 65535,desc:"右"},
                 {name: "bottom", type: "number",id: "bottom",value: 0,min: 0, max: 65535,desc:"下"},
                 {name: "target", type: "number",id: "target",value: 0,min: 0, max: 65535,desc:"目标亮度"}
                ]
            },
            "IMP_ISP_Tuning_GetFaceAeWeiget": {
            title: "ISP - IMP_ISP_Tuning_GetFaceAeWeiget",
            desc: "设置人脸相关AE权重. ",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "global_weight", type: "number",id: "global_weight",value: 0,min: 0, max: 65535,desc:"全局权重"},
                 {name: "roi_weight", type: "number",id: "roi_weight",value: 0,min: 0, max: 65535,desc:"roi权重"},
                 {name: "smooth", type: "number",id: "smooth",value: 1,min: 1, max: 65535,desc:"平滑权重"}
                ]
            },
            "IMP_ISP_Tuning_GetFaceAwb": {
            title: "ISP - IMP_ISP_Tuning_GetFaceAwb",
            desc: "获取人脸白平衡功能参数. ",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "enable", type:"checkbox", id:"enable", value: true, desc: "Face 功能开关"},
                 {name: "left", type: "number",id: "left",value: 0,min: 0, max: 65535,desc:"左"},
                 {name: "top", type: "number",id: "top",value: 0,min: 0, max: 65535,desc:"上"},
                 {name: "right", type: "number",id: "right",value: 0,min: 0, max: 65535,desc:"右"},
                 {name: "bottom", type: "number",id: "bottom",value: 0,min: 0, max: 65535,desc:"下"},
                 {name: "target", type: "number",id: "target",value: 0,min: 0, max: 65535,desc:"目标亮度 这个值因为复用结构体,无效字段"}
                ]
            },
            "IMP_ISP_Tuning_SetTmoFaceae": {
            title: "ISP - IMP_ISP_Tuning_SetTmoFaceae",
            desc: " 设置多块棱形区域提亮 ",
            buttons : ["SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "tmo_roinum", type:"number", id:"tmo_roinum", value: 1, desc: "可提亮区域个数(0-6) 当数量不为1时,其余区域在区域1的基础上偏移"},
                 {name: "tmo_xcent", type: "number",id: "tmo_xcent",value: 100,min: 0, max: 65535,desc:"区域中心横坐标"},
                 {name: "tmo_ycent", type: "number",id: "tmo_ycent",value: 100,min: 0, max: 65535,desc:"区域中心纵坐标"},
                 {name: "tmo_distep", type: "number",id: "tmo_distep",value: 100,min: 0, max: 65535,desc:"区域半径"},
                 {name: "tmo_uplumthr", type: "number",id: "tmo_uplumthr",value: 1023,min: 0, max: 65535,desc:"提亮的阈值"},
                 {name: "tmo_upk", type: "number",id: "tmo_upk",value: 0,min: 127, max: 65535,desc:"提亮的斜率"}
                ]
            },
            "IMP_ISP_Tuning_GetAfStatistics": {
            title: "ISP - IMP_ISP_Tuning_GetAfStatistics",
            desc: "获取AF统计值",
            buttons : ["GET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "Af_Fir0.statics[15][15]", type: "textarea", id: "Af_Fir0",rows: 5, value: "  ",desc: " Af_Fir0"},
                 {name: "Af_Fir1.statics[15][15]", type: "textarea", id: "Af_Fir1",rows: 5, value: "  ",desc: " Af_Fir1"},
                 {name: "Af_Iir0.statics[15][15]", type: "textarea", id: "Af_Iir0",rows: 5, value: "  ",desc: " Af_Iir0"},
                 {name: "Af_Iir1.statics[15][15]", type: "textarea", id: "Af_Iir1",rows: 5, value: "  ",desc: " Af_Iir1"},
                 {name: "Af_YSum.statics[15][15]", type: "textarea", id: "Af_YSum",rows: 5, value: "  ",desc: " Af_YSum"},
                 {name: "Af_HighLumaCnt.statics[15][15]", type: "textarea", id: "Af_HighLumaCnt",rows: 5, value: "  ",desc: " Af_HighLumaCnt"}
                ]
            },
            "IMP_ISP_StartNightMode": {
            title: "ISP - IMP_ISP_StartNightMode",
            desc: "启动夜视 ",
            buttons : ["SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "}
                ]
            },
            "IMP_ISP_Tuning_GetStatisConfig": {
            title: "ISP - IMP_ISP_Tuning_GetStatisConfig",
            desc: "获取统计信息参数 ",
            buttons : ["GET","SET"],
            params: [
                 {name: "sensor号", type: "number",id: "channel",value: 0,min: 0, max: 3,desc:"[0-3] "},
                 {name: "ae_sta_en", type:"checkbox", id:"ae_sta_en", value: true, desc: "ae 统计信息功能开关"},
                 {name: "start_h", type: "number",id: "start_h",value: 1,min: 1, max: 65535,desc:"横向起始点，单位为pixel AE统计值横向起始点：[1 ~ width]，且取奇数"},
                 {name: "start_v", type: "number",id: "start_v",value: 3,min: 3, max: 65535,desc:"纵向起始点，单位为pixel AE统计值垂直起始点 ：[1 ~ height]，且取奇数 "},
                 {name: "node_h", type: "number",id: "node_h",value: 12,min: 12, max: 15,desc:"横向统计区域块数 [12 ~ 15]"},
                 {name: "node_v", type: "number",id: "node_v",value: 12,min: 12, max: 15,desc:"纵向统计区域块数 [12 ~ 15]"},
                 {name: "histThresh[4]", type: "textarea", id: "histThresh",rows: 1, value: "  ",desc: "AE直方图的分段"},
                 {name: "awb_sta_en", type:"checkbox", id:"awb_sta_en", value: true, desc: "awb统计信息功能开关"},
                 {name: "start_h", type: "number",id: "start_h1",value: 1,min: 1, max: 65535,desc:"横向起始点，单位为pixel Awb统计值横向起始点：[1 ~ width]，且取奇数"},
                 {name: "start_v", type: "number",id: "start_v1",value: 3,min: 3, max: 65535,desc:"纵向起始点，单位为pixel Awb统计值垂直起始点 ：[1 ~ height]，且取奇数 "},
                 {name: "node_h", type: "number",id: "node_h1",value: 12,min: 12, max: 15,desc:"横向统计区域块数 [12 ~ 15]"},
                 {name: "node_v", type: "number",id: "node_v1",value: 12,min: 12, max: 15,desc:"纵向统计区域块数 [12 ~ 15]"},
                 {name: "mode", type: "number",id: "mode",value: 0,min: 0, max: 1,desc:"[0:origin 1:limited] 预留"},
                 {name: "af_sta_en", type:"checkbox", id:"af_sta_en", value: true, desc: "af统计信息功能开关"},
                 {name: "start_h", type: "number",id: "start_h2",value: 1,min: 1, max: 65535,desc:"横向起始点，单位为pixel AF统计值横向起始点：[1 ~ width]，且取奇数"},
                 {name: "start_v", type: "number",id: "start_v2",value: 3,min: 3, max: 65535,desc:"纵向起始点，单位为pixel AF统计值垂直起始点 ：[1 ~ height]，且取奇数 "},
                 {name: "node_h", type: "number",id: "node_h2",value: 12,min: 12, max: 15,desc:"横向统计区域块数 [12 ~ 15]"},
                 {name: "node_v", type: "number",id: "node_v2",value: 12,min: 12, max: 15,desc:"纵向统计区域块数 [12 ~ 15]"},
                 {name: "af_metrics_shift", type: "number",id: "af_metrics_shift",value: 0,min: 0, max: 1,desc:"AF统计值缩小参数 默认是0，1代表缩小2倍"},
                 {name: "af_delta", type: "number",id: "af_delta",value: 0,min: 0, max: 64,desc:"AF统计低通滤波器的权重 [0 ~ 64]"},
                 {name: "af_theta", type: "number",id: "af_theta",value: 0,min: 0, max: 64,desc:"AF统计高通滤波器的权重 [0 ~ 64]"},
                 {name: "af_hilight_th", type: "number",id: "af_hilight_th",value: 0,min: 0, max: 255,desc:"AF高亮点统计阈值 [0 ~ 255]"},
                 {name: "af_alpha_alt", type: "number",id: "af_alpha_alt",value: 0,min: 0, max: 64,desc:"AF统计低通滤波器的水平与垂直方向的权重 [0 ~ 64]"},
                 {name: "af_belta_alt", type: "number",id: "af_belta_alt",value: 0,min: 0, max: 64,desc:"AF统计低通滤波器的水平与垂直方向的权重 [0 ~ 64]"}
                ]
            }
    },
    "VIDEO_ENCODER": {
        "IMP_Encoder_GetChnAttrRcMode": {
            title: "IMP_Encoder_GetChnAttrRcMode<br>IMP_Encoder_SetChnAttrRcMode",
            desc: "配置视频编码码率控制参数。使用GET时,只有通道号数据有效;使用SET时,此API只能修改码率控制方式和参数,不能修改编码协议。若H264和H265之间模式切换先去system下切换编码协议",
            buttons : ["GET", "SET"],
            params: [
                {
                    name: "通道号",
                    type: "number",
                    id: "channel",
                    value: 0,
                    min: 0,
                    max: 12
                },
                {
                    name: "编码格式+码流控制格式",
                    type: "select",
                    id: "enctype_rcmode",
                    options: ["H264_FIXQP", "H264_CBR", "H264_VBR", "H265_SMART", "H264_CVBR", "H264_AVBR",
                    "H265_FIXQP", "H265_CBR", "H265_VBR", "H265_SMART", "H265_CVBR", "H265_AVBR",
                    "JPEG_FixQp"],
                    value: "H264_FIXQP",
                    // 新增条件分支配置
                    branches: {
                        "H264_FIXQP": [
                        {
                            name: "IQp",
                            type: "number",
                            id: "IQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "I帧量化参数 (1-51)"
                        },
                        {
                            name: "PQp",
                            type: "number",
                            id: "PQp",
                            min: 1,
                            max: 51,
                            value: 28,
                            desc: "P帧量化参数 (1-51)"
                        },
                        {
                            name: "BQp",
                            type: "number",
                            id: "BQp",
                            min: 1,
                            max: 51,
                            value: 30,
                            disabled: true,
                            desc: "B帧量化参数 (暂不支持)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP是否作用于块级qp"
                        }
                        ],
                        "H264_CBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "outBitRate",
                            type: "number",
                            id: "outBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 5,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "IPfrmQPDelta",
                            type: "number",
                            id: "IPfrmQPDelta",
                            min: 0,
                            max: 15,
                            value: 5,
                            desc: "IP帧QP变化步长 (0-15)"
                        },
                        {
                            name: "PPfrmQPDelta",
                            type: "number",
                            id: "PPfrmQPDelta",
                            min: 0,
                            max: 15,
                            value: 5,
                            desc: "PP帧QP变化步长 (0-15)"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "码率统计时间 (1-60秒)"
                        },
                        {
                            name: "flucLvl",
                            type: "number",
                            id: "flucLvl",
                            min: 0,
                            max: 8,
                            value: 1,
                            desc: "码率波动等级 (0-8)"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H264_VBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "maxBitRate (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H264_SMART": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "maxBitRate (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "minStillRate",
                            type: "number",
                            id: "minStillRate",
                            min: 1,
                            max: 100,
                            value: 1,
                            desc: "静止场景最小目标码率百分比,范围:[1,100]"
                        },
                        {
                            name: "maxStillQp",
                            type: "number",
                            id: "maxStillQp",
                            min: 1,
                            max: 51,
                            value: 35,
                            desc: "静止场景I帧QP最大值,范围:[1,51]"
                        },
                        {
                            name: "superSmartEn",
                            type: "number",
                            id: "superSmartEn",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "静止场景超低码率使能"
                        },
                        {
                            name: "supSmtStillLvl",
                            type: "number",
                            id: "supSmtStillLvl",
                            min: 1,
                            max: 10,
                            value: 4,
                            desc: "静止场景判定等级,等级越高,更倾向于判定为静止场景,仅superSmart模式有效,范围:[0,10]"
                        },
                        {
                            name: "supSmtStillRateLvl",
                            type: "number",
                            id: "supSmtStillRateLvl",
                            min: 0,
                            max: 3,
                            value: 0,
                            desc: "静止场景超低码率等级,等级越高码率越低,仅superSmart模式有效,范围:[0,3]"
                        },
                        {
                            name: "maxSupSmtStillRate",
                            type: "number",
                            id: "maxSupSmtStillRate",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "静止场景最大目标码率百分比,仅superSmart模式有效,范围:[1,100]"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H264_CVBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },
                                {
                            name: "longMaxBitRate",
                            type: "number",
                            id: "longMaxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "编码器输出的长期最大码率,以kbps为单位"
                        },
                                {
                            name: "longMinBitRate",
                            type: "number",
                            id: "longMinBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "编码器输出的长期最小码率,以kbps为单位"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "shortStatTime",
                            type: "number",
                            id: "shortStatTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "短期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "longStatTime",
                            type: "number",
                            id: "longStatTime",
                            min: 1,
                            max:1440,
                            value: 1,
                            desc: "长期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,1440]"
                        },
                        {
                            name: "extraBitRate",
                            type: "number",
                            id: "extraBitRate",
                            min: 0,
                            max: 8,
                            value: 0,
                            desc: "编码器输出码流最大可透支比特数占长期最大码率的千分比,范围:[0,1000]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H264_AVBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },

                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                          {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "minStillRate",
                            type: "number",
                            id: "minStillRate",
                            min: 1,
                            max: 100,
                            value: 1,
                            desc: "静止场景最小目标码率百分比,范围:[1,100]"
                        },
                        {
                            name: "maxStillQp",
                            type: "number",
                            id: "maxStillQp",
                            min: 1,
                            max: 51,
                            value: 35,
                            desc: "静止场景I帧QP最大值,范围:[1,51]"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H265_FIXQP": [
                        {
                            name: "IQp",
                            type: "number",
                            id: "IQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "I帧量化参数 (1-51)"
                        },
                        {
                            name: "PQp",
                            type: "number",
                            id: "PQp",
                            min: 1,
                            max: 51,
                            value: 28,
                            desc: "P帧量化参数 (1-51)"
                        },
                        {
                            name: "BQp",
                            type: "number",
                            id: "BQp",
                            min: 1,
                            max: 51,
                            value: 30,
                            disabled: true,
                            desc: "B帧量化参数 (暂不支持)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP是否作用于块级qp"
                        }
                        ],
                        "H265_CBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "outBitRate",
                            type: "number",
                            id: "outBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "IPfrmQPDelta",
                            type: "number",
                            id: "IPfrmQPDelta",
                            min: 0,
                            max: 15,
                            value: 5,
                            desc: "IP帧QP变化步长 (0-15)"
                        },
                        {
                            name: "PPfrmQPDelta",
                            type: "number",
                            id: "PPfrmQPDelta",
                            min: 0,
                            max: 15,
                            value: 5,
                            desc: "PP帧QP变化步长 (0-15)"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "码率统计时间 (1-60秒)"
                        },
                        {
                            name: "flucLvl",
                            type: "number",
                            id: "flucLvl",
                            min: 0,
                            max: 8,
                            value: 0,
                            desc: "码率波动等级 (0-8)"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H265_VBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "maxBitRate (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H265_SMART": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "maxBitRate (kbps)"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "minStillRate",
                            type: "number",
                            id: "minStillRate",
                            min: 1,
                            max: 100,
                            value: 1,
                            desc: "静止场景最小目标码率百分比,范围:[1,100]"
                        },
                        {
                            name: "maxStillQp",
                            type: "number",
                            id: "maxStillQp",
                            min: 1,
                            max: 51,
                            value: 35,
                            desc: "静止场景I帧QP最大值,范围:[1,51]"
                        },
                        {
                            name: "superSmartEn",
                            type: "number",
                            id: "superSmartEn",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "静止场景超低码率使能"
                        },
                        {
                            name: "supSmtStillLvl",
                            type: "number",
                            id: "supSmtStillLvl",
                            min: 1,
                            max: 10,
                            value: 4,
                            desc: "静止场景判定等级,等级越高,更倾向于判定为静止场景,仅superSmart模式有效,范围:[0,10]"
                        },
                        {
                            name: "supSmtStillRateLvl",
                            type: "number",
                            id: "supSmtStillRateLvl",
                            min: 0,
                            max: 3,
                            value: 0,
                            desc: "静止场景超低码率等级,等级越高码率越低,仅superSmart模式有效,范围:[0,3]"
                        },
                        {
                            name: "maxSupSmtStillRate",
                            type: "number",
                            id: "maxSupSmtStillRate",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "静止场景最大目标码率百分比,仅superSmart模式有效,范围:[1,100]"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H265_CVBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },
                                {
                            name: "longMaxBitRate",
                            type: "number",
                            id: "longMaxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "编码器输出的长期最大码率,以kbps为单位"
                        },
                                {
                            name: "longMinBitRate",
                            type: "number",
                            id: "longMinBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "编码器输出的长期最小码率,以kbps为单位"
                        },
                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                        {
                            name: "shortStatTime",
                            type: "number",
                            id: "shortStatTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "短期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "longStatTime",
                            type: "number",
                            id: "longStatTime",
                            min: 1,
                            max:1440,
                            value: 1,
                            desc: "长期统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,1440]"
                        },
                        {
                            name: "extraBitRate",
                            type: "number",
                            id: "extraBitRate",
                            min: 0,
                            max: 8,
                            value: 0,
                            desc: "编码器输出码流最大可透支比特数占长期最大码率的千分比,范围:[0,1000]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                        "H265_AVBR": [
                        {
                            name: "maxQp",
                            type: "number",
                            id: "maxQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "编码器支持图像最大QP (1-51)"
                        },
                        {
                            name: "minQp",
                            type: "number",
                            id: "minQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "编码器支持图像最小QP (1-51)"
                        },
                        {
                            name: "blkQpEn",
                            type: "checkbox",
                            id: "blkQpEn",
                            value: false,
                            desc: "QP范围是否作用于块级qp"
                        },
                        {
                            name: "initialQp",
                            type: "number",
                            id: "initialQp",
                            min: 1,
                            max: 51,
                            value: 26,
                            desc: "编码器首帧QP值 (1-51)"
                        },
                        {
                            name: "maxIQp",
                            type: "number",
                            id: "maxIQp",
                            min: 1,
                            max: 51,
                            value: 51,
                            desc: "图像最大I帧QP (1-51)"
                        },
                        {
                            name: "minIQp",
                            type: "number",
                            id: "minIQp",
                            min: 1,
                            max: 51,
                            value: 20,
                            desc: "图像最小I帧QP (1-51)"
                        },
                        {
                            name: "maxBitRate",
                            type: "number",
                            id: "maxBitRate",
                            min: 0,
                            max: 100000,
                            value: 4000,
                            desc: "输出码率 (kbps)"
                        },

                        {
                            name: "iBiasLvl",
                            type: "number",
                            id: "iBiasLvl",
                            min: -10,
                            max: 10,
                            value: 0,
                            desc: "I帧QP偏移调节 (-10~10)"
                        },
                        {
                            name: "changePos",
                            type: "number",
                            id: "changePos",
                            min: 50,
                            max: 100,
                            value: 5,
                            desc: "VBR 开始调整 Qp 时的码率相对于最大码率的比例,取值范围:[50, 100]"
                        },
                          {
                            name: "staticTime",
                            type: "number",
                            id: "staticTime",
                            min: 1,
                            max: 60,
                            value: 1,
                            desc: "统计时间,单位为秒,码率在统计时间内保持稳定,范围:[1,60]"
                        },
                        {
                            name: "qualityLvl",
                            type: "number",
                            id: "qualityLvl",
                            min: 0,
                            max: 7,
                            value: 4,
                            desc: "图像质量等级 (0-7)"
                        },
                        {
                            name: "minStillRate",
                            type: "number",
                            id: "minStillRate",
                            min: 1,
                            max: 100,
                            value: 1,
                            desc: "静止场景最小目标码率百分比,范围:[1,100]"
                        },
                        {
                            name: "maxStillQp",
                            type: "number",
                            id: "maxStillQp",
                            min: 1,
                            max: 51,
                            value: 35,
                            desc: "静止场景I帧QP最大值,范围:[1,51]"
                        },
                        {
                            name: "maxIprop",
                            type: "number",
                            id: "maxIprop",
                            min: 1,
                            max: 100,
                            value: 50,
                            desc: "最大IP帧码率比 (1-100)"
                        },
                        {
                            name: "minIprop",
                            type: "number",
                            id: "minIprop",
                            min: 1,
                            max: 100,
                            value: 30,
                            desc: "最小IP帧码率比 (1-maxIprop)"
                        },
                        {
                            name: "maxIPictureSize",
                            type: "number",
                            id: "maxIPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1800,
                            desc: "I帧最大尺寸 (Kbits)"
                        },
                        {
                            name: "maxPPictureSize",
                            type: "number",
                            id: "maxPPictureSize",
                            min: 0,
                            max: 65535,
                            value: 1080,
                            desc: "P帧最大尺寸 (Kbits)"
                        }
                        ],
                         "JPEG_FixQp": [
                        {
                            name: "Qp",
                            type: "number",
                            id: "Qp",
                            min: 0,
                            max: 98,
                            value: 51,
                            desc: "QP (0-98)"
                        }]
                    }
                },
            ]
        },
        "IMP_Encoder_GetChnFrmRate": {
            title: "ISP - IMP_Encoder_GetChnFrmRate",
            desc:"设置、获取编码帧率",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12] "},
                {name: "fps", type: "number",id: "fps",value: 15,min: 1, max: 30,desc:"[1-30] "}
                ]
        },
        "IMP_Encoder_GetGOPSize": {
            title: "ISP - IMP_Encoder_SetGOPSize",
            desc:"设置、获取编码gop, 会根据帧率自适应 是帧率的倍数关系(默认2倍) 如帧率是15 默认获取gop是30",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12] "},
                {name: "gop", type: "number",id: "gop",value: 30,min: 0, max: 60,desc:"[0-60]"}
                ]
        },
        "IMP_Encoder_GetChnQpBounds": {
            title: "ISP - IMP_Encoder_SetChnQpBounds,获取接口由IMP_Encoder_GetChnAttr实现",
            desc:"设置、获取minQp maxQp",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12] "},
                {name: "minQp", type: "number",id: "minQp",value: 15,min: 1, max: 51,desc:"[1-51] "},
                {name: "maxQp", type: "number",id: "maxQp",value: 15,min: 1, max: 51,desc:"[1-51] "}
                ]
        },
        "IMP_Encoder_GetChnQpBoundsPerFrame": {
            title: "ISP - IMP_Encoder_SetChnQpBoundsPerFrame,获取接口由IMP_Encoder_GetChnAttr实",
            desc:"动态设置码率控制属性I帧和P帧的MaxQP和MinQP P帧的MaxQP和MinQP暂时没接口获取先预留",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12] "},
                {name: "MinQP_I", type: "number",id: "MinQP_I",value: 15,min: 1, max: 51,desc:"[1-51] "},
                {name: "MaxQP_I", type: "number",id: "MaxQP_I",value: 15,min: 1, max: 51,desc:"[1-51] "},
                {name: "MinQP_P", type: "number",id: "MinQP_P",value: 15,min: 1, max: 51,desc:"[1-51] "},
                {name: "MaxQP_P", type: "number",id: "MaxQP_P",value: 15,min: 1, max: 51,desc:"[1-51] "}
                ]
        },
        "IMP_Encoder_GetChnMaxPictureSize": {
            title: "ISP - IMP_Encoder_SetChnMaxPictureSize",
            desc:"动态配置I帧和P帧的MaxPictureSize,获取接口由IMP_Encoder_GetChnAttr实现",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12] "},
                {name: "MaxPictureSize_I", type: "number",id: "MaxPictureSize_I",value: 1,min: 1, max: 65535,desc:"大于0 帧最大尺寸 (Kbits) eg: 600, 1200, 2200, 500, 1800, 900"},
                {name: "MaxPictureSize_P", type: "number",id: "MaxPictureSize_P",value: 1,min: 1, max: 65535,desc:"大于0 P帧最大尺寸 (Kbits)"}
                ]
        },
        "IMP_Encoder_GetChnBitRate": {
            title: "ISP - IMP_Encoder_SetChnBitRate",
            desc:"设置、获取编码码率 ",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12]"},
                {name: "bitrate", type: "number",id: "bitrate",value: 0,min: 0, max: 65535,desc:"输出码率 (kbps)  eg: 1024, 2048, 4096, 736, 3072, 1536"}
                ]
        },
        "IMP_Encoder_GetJpegQp": {
            title: "ISP - IMP_Encoder_GetJpegQp",
            desc:"设置、获取jpeg qp,仅当码流类型为JPEG时才有效",
            buttons : ["GET","SET"],
            params: [
                {name: "channel", type: "number",id: "channel",value: 0,min: 0, max: 31,desc:"[0-12]"},
                {name: "jpegqp", type: "number",id: "jpegqp",value: 15,min: 1, max: 98,desc:"[1-98] "}
                ]
        },
        "IMP_Encoder_RequestIDR": {
            title: "Encoder / Request IDR", desc: "立即请求指定编码通道输出一个关键帧", buttons: ["SET"],
            params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}]
        },
        "IMP_Encoder_SetChnROI": {
            title: "Encoder / ROI", desc: "配置一个 ROI 槽位，索引范围 0-15", buttons: ["GET", "SET"],
            params: [
                {name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31},
                {name: "ROI 索引", type: "number", id: "roiIndex", value: 0, min: 0, max: 15},
                {name: "启用", type: "checkbox", id: "enable", value: true},
                {name: "相对 QP", type: "checkbox", id: "relatedQp", value: false},
                {name: "QP", type: "number", id: "qp", value: 25, min: -26, max: 51},
                {name: "左上 X", type: "number", id: "x0", value: 0, min: 0}, {name: "左上 Y", type: "number", id: "y0", value: 0, min: 0},
                {name: "右下 X", type: "number", id: "x1", value: 319, min: 0}, {name: "右下 Y", type: "number", id: "y1", value: 239, min: 0}
            ]
        },
        "IMP_Encoder_SetChnMapRoi": {
            title: "Encoder / Map ROI", desc: "map 使用逗号分隔的 byte 数组；直接模式每个 byte 为打包后的 QP", buttons: ["SET"],
            params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}, {name: "映射类型", type: "number", id: "type", value: 0, min: 0, max: 1}, {name: "map", type: "textarea", id: "map", rows: 3, value: "0"}, {name: "mapdata", type: "textarea", id: "mapdata", rows: 2, value: "0"}, {name: "reserved", type: "number", id: "reserved", value: 0}]
        },
        "IMP_Encoder_SetH264Vui": {
            title: "Encoder / H.264 VUI", desc: "H.264 VUI 全部可运行时配置字段", buttons: ["GET", "SET"],
            params: [
                {name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31},
                {name: "宽高比信息", type: "number", id: "aspectRatioPresent", value: 0, min: 0, max: 1}, {name: "宽高比 ID", type: "number", id: "aspectRatioIdc", value: 1, min: 0, max: 255}, {name: "SAR 宽", type: "number", id: "sarWidth", value: 1, min: 0}, {name: "SAR 高", type: "number", id: "sarHeight", value: 1, min: 0},
                {name: "视频信号信息", type: "number", id: "videoSignalPresent", value: 0, min: 0, max: 1}, {name: "视频格式", type: "number", id: "videoFormat", value: 5, min: 0, max: 7}, {name: "Full Range", type: "number", id: "fullRange", value: 0, min: 0, max: 1}, {name: "色彩描述", type: "number", id: "colourPresent", value: 0, min: 0, max: 1}, {name: "原色", type: "number", id: "colourPrimaries", value: 1, min: 0, max: 255}, {name: "传输特性", type: "number", id: "transferCharacteristics", value: 1, min: 0, max: 255}, {name: "矩阵系数", type: "number", id: "matrixCoefficients", value: 1, min: 0, max: 255},
                {name: "时序信息", type: "number", id: "timingPresent", value: 0, min: 0, max: 1}, {name: "固定帧率", type: "number", id: "fixedFrameRate", value: 0, min: 0, max: 1}, {name: "Tick", type: "number", id: "numUnitsInTick", value: 1, min: 0}, {name: "Time Scale", type: "number", id: "timeScale", value: 25, min: 0}
            ]
        },
        "IMP_Encoder_SetH265Vui": {
            title: "Encoder / H.265 VUI", desc: "字段与 H.264 VUI 相同，时序字段按 H.265 定义", buttons: ["GET", "SET"],
            params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}, {name: "宽高比信息", type: "number", id: "aspectRatioPresent", value: 0, min: 0, max: 1}, {name: "宽高比 ID", type: "number", id: "aspectRatioIdc", value: 1, min: 0, max: 255}, {name: "SAR 宽", type: "number", id: "sarWidth", value: 1, min: 0}, {name: "SAR 高", type: "number", id: "sarHeight", value: 1, min: 0}, {name: "视频信号信息", type: "number", id: "videoSignalPresent", value: 0, min: 0, max: 1}, {name: "视频格式", type: "number", id: "videoFormat", value: 5, min: 0, max: 7}, {name: "Full Range", type: "number", id: "fullRange", value: 0, min: 0, max: 1}, {name: "色彩描述", type: "number", id: "colourPresent", value: 0, min: 0, max: 1}, {name: "原色", type: "number", id: "colourPrimaries", value: 1, min: 0, max: 255}, {name: "传输特性", type: "number", id: "transferCharacteristics", value: 1, min: 0, max: 255}, {name: "矩阵系数", type: "number", id: "matrixCoefficients", value: 1, min: 0, max: 255}, {name: "时序信息", type: "number", id: "timingPresent", value: 0, min: 0, max: 1}, {name: "Tick", type: "number", id: "numUnitsInTick", value: 1, min: 0}, {name: "Time Scale", type: "number", id: "timeScale", value: 25, min: 0}, {name: "POC Tick - 1", type: "number", id: "pocTicksMinus1", value: 0, min: 0}]
        },
        "IMP_Encoder_SetGDRCfg": {title: "Encoder / GDR", desc: "GDR 动态配置", buttons: ["GET", "SET"], params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}, {name: "启用", type: "checkbox", id: "enable", value: false}, {name: "GDR 周期", type: "number", id: "gdrCycle", value: 120, min: 3, max: 65535}, {name: "GDR 帧数", type: "number", id: "gdrFrames", value: 6, min: 2, max: 10}]},
        "IMP_Encoder_RequestGDR": {title: "Encoder / Request GDR", desc: "请求指定数量的 GDR 帧", buttons: ["SET"], params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}, {name: "GDR 帧数", type: "number", id: "gdrFrames", value: 6, min: 2, max: 10}]},
        "IMP_Encoder_SetPskipCfg": {title: "Encoder / Pskip", desc: "Pskip 动态配置", buttons: ["GET", "SET"], params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}, {name: "启用", type: "checkbox", id: "enable", value: false}, {name: "最大跳帧数", type: "number", id: "pskipMaxFrames", value: 1, min: 1}, {name: "触发阈值", type: "number", id: "pskipThr", value: 0, min: 0}]},
        "IMP_Encoder_RequestPskip": {title: "Encoder / Request Pskip", desc: "请求指定编码通道进入 Pskip", buttons: ["SET"], params: [{name: "编码通道", type: "number", id: "channel", value: 0, min: 0, max: 31}]}
    }
};
