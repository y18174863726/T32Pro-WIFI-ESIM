#include <string.h>
#include <unistd.h>
#include <imp/imp_log.h>
#include <imp/imp_common.h>
#include <imp/imp_system.h>
#include <imp/imp_framesource.h>
#include <ivs/ivs_common.h>
#include <ivs/ivs_interface.h>
#include <ivs/ivs_inf_multiobjectDet.h>
#include <imp/imp_ivs.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <stdlib.h>

#include "sample-common.h"

#define TAG "SAMPLE-MULTIOBJECTDET"
// #define TEST
//#define ONE_NV12
#define SENSOR_SIZE 1  
#define LOOP_TARGET_FPS 10
#define LOOP_INTERVAL_US (1000000 / LOOP_TARGET_FPS)

// #define MODEL_BUFF   //address
#ifdef MODEL_BUFF
void * model_bin;
#endif

// #define LINE_OPEN
// #define INTRUDE_OPEN
// #define LIGENER_OPEN
// #define VIRRAIL_OPEN
// #define HOTMAP_OPEN

// #define SAVE_DATA
// #define SET_PARAM

#ifdef INTRUDE_OPEN
// 定义链表节点
typedef struct Node {
    multiobject_info data;
    struct Node* next;
} Node;

// 创建新节点
Node* createNode(multiobject_info data) {
    Node* newNode = (Node*)malloc(sizeof(Node));
    if (newNode == NULL) {
        printf("Error! Unable to allocate memory.\n");
        exit(0);//exit(EXIT_FAILURE);
    }
    newNode->data = data;
    newNode->next = NULL;
    return newNode;
}

// 插入节点到链表的头部
void insertNodeAtHead(Node** head, multiobject_info data) {
    Node* newNode = createNode(data);
    newNode->next = *head;
    *head = newNode;
}

// 遍历链表
void traverseList(Node* head, int i, bool line_flag) {
    // i i表示第几个周界
    Node* current = head;
    while (current != NULL) {
        if(!line_flag){
            printf("\033[35m ======>perm[%d] multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d] \033[0m \n",
                i, current->data.track_id, current->data.class_id, current->data.confidence, current->data.show_box.ul.x, current->data.show_box.ul.y, current->data.show_box.br.x, current->data.show_box.br.y);
        }else{
            printf("\033[33m ======>perm[%d] multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d], line_state = %d\033[0m \n",
              i, current->data.track_id, current->data.class_id, current->data.confidence, current->data.show_box.ul.x, current->data.show_box.ul.y, current->data.show_box.br.x, current->data.show_box.br.y, current->data.line_state);
        }

        current = current->next;
    }
    printf("NULL\n");
}

// 删除节点
// 释放链表内存
void freeList(Node* head) {
    Node* current = head;
    while (current != NULL) {
        Node* next = current->next;
        free(current);
        current = next;
    }
}
#endif

static uint64_t get_time_us(void) {
    struct timeval tv;

    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000ULL + (uint64_t)tv.tv_usec;
}

int sample_ivs_multiobjectdet_start(int grp_num, int chn_num, IMPIVSInterface **interface) {
    //check ivs version
    //MULTIOBJECTDET_VERSION_NUM defined in ivs_inf_multiobjectdet.h .
    uint32_t multiobjectdet_ver = multiobjectdet_get_version_info();
    if(multiobjectdet_ver != MULTIOBJECTDET_VERSION_NUM){
         printf("The version numbers of head file and lib do not match, head file version: %08x, lib version: %08x\n", MULTIOBJECTDET_VERSION_NUM, multiobjectdet_ver);
         return -1;
    }
    printf("rrrrrrrrrrrr\n");
    //check ivs version
    int ret = 0;
    multiobjectdet_param_input_t param;

    memset(&param, 0, sizeof(multiobjectdet_param_input_t));
    param.frameInfo.width = sensor_sub_width;
    param.frameInfo.height = sensor_sub_height;
    printf("sensor_sub_width = %d, sensor_sub_height = %d\n", sensor_sub_width, sensor_sub_height);


    param.skip_num = 0;      //skip num
    param.max_multiobject_box = 100;  //Max 100

    int i;
    for (i=0; i<20; i++){   //i对应class_id，如想设置猫(class_id为7)的sense，sense[7] = 0.6;
        param.sense[i] = 3;
        // param.sense_conf[i] = 0.7;
    }
    param.sense[7] = 4;
    param.sense[8] = 4;
    param.sense[9] = 7;

    param.detdist = -1; //0:param.det_size=640 1:param.det_size=800
    param.det_size = 640; //当detdist=-1时生效，可任意设置检测输入分辨率最大边大小，注意：1.det_size赋值时要是32的倍数，若不是算法里自动改为32倍数的数；2.算法流分辨率最大值要>=det_size，不然图片会按最大边等比放大到det_size，导致图片失真影响检测效果

    param.enable_det_data = false;

    int sensor_size = SENSOR_SIZE;
    param.switch_track = 0;
    param.track_move_filter = false;
    if (param.track_move_filter){
        param.track_move_iou = 0.7;
        // param.track_move_ids_size=0;
        param.track_move_ids_size=1;
        param.track_move_ids[0]=0;
        // param.track_move_ids[1]=1;
    }
    if (param.switch_track || param.track_move_filter){
        param.track_lifecycle = 30;
        param.track_hist_count = 10;
        param.sensor_size = sensor_size;  //param.sensor_size = 2; IMPFrameInfo *frame; frame.index=0 or 1;
    }

    param.enable_move = 0;
    param.open_move_filter = 0;
    param.enable_move_grid = false;
    if (param.enable_move || param.open_move_filter || param.enable_move_grid){
        param.sensor_size = sensor_size;
        param.move_det_size = 320;
        param.move_sense=2;
        param.move_min_h=20;
        param.move_min_w=20;
        param.move_sldwin_size=4;
        param.move_ids_size=0;
        // param.move_ids_size=1;
        // param.move_ids[0]=0;
        // param.move_ids[1]=1;
        if (param.move_det_size==320){
            param.move_sense=5;
            param.move_min_h=10;
            param.move_min_w=10;
            param.move_sldwin_size=2;
        }
    }
    if (param.enable_move_grid){
        param.det_w = 100;
        param.det_h = 100;
    }

    param.observation_period = 5;
    param.active_count = 2;

    param.check_model = 0;
#ifndef MODEL_BUFF //mgk fil
    param.model_path[0] = "./model/personvehicleDet-800K.mgk";  //现有模型: readme.fpd
    param.model_type = "personvehicleDet-800K";  //对应personvehiclepetDet-2.4M.mgk模型，当personvehiclepetDet-2.4M.mgk改名字时，model_type不变
#else  //address
    const unsigned char* vdata;
    const unsigned char* pdata;
    param.model_path[0] = vdata;  //personvehicleDet-800K.mgk Virtual address
    param.model_path[1] = pdata;  //personvehicleDet-800K.mgk Physical address
    param.model_type = "personve
#endif

    param.ptime = true;
    param.switch_stop_det = 0;
    param.fast_update_params = false;

    param.hotmap = false;
    if (param.hotmap){
        param.hot_w = 60;
        param.hot_h = 34;
    }

    param.enable_perm = false;
#ifdef LIGENER_OPEN
    param.linger_switch = 1;
    if(param.linger_switch){
        param.switch_track = true;
        param.linger_time = 2;   /**<  徘徊逗留判定时间： 单位（帧），默认为1000帧(大约1分钟左右)，如果目标在画面中停留时间超过n帧，认定为徘徊人员，徘徊人数会增加*/
        param.enable_perm = true;
    }
#endif

#ifdef VIRRAIL_OPEN
    param.virrail_switch = 2;
    if(param.virrail_switch){
        param.enable_perm = true;
    }
#endif

    if(param.enable_perm){
        param.switch_track = true;
        param.permcnt = 7;

        int perm_index = 0;
        param.perms[perm_index].pcnt=4;
        param.perms[perm_index].mod=0;
        param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
        param.perms[perm_index].p[0].x= 0;
        param.perms[perm_index].p[0].y= 0;
        param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[1].y= 0;
        param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
        param.perms[perm_index].p[3].x= 0;
        param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

        perm_index = 1;
        param.perms[perm_index].pcnt=0;
        param.perms[perm_index].mod=0;
        // param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
        param.perms[perm_index].p = (IVSPoint *)malloc(4* sizeof(IVSPoint));
        param.perms[perm_index].p[0].x= 0;
        param.perms[perm_index].p[0].y= 0;
        param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[1].y= 0;
        param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
        param.perms[perm_index].p[3].x= 0;
        param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

        perm_index = 2;
        param.perms[perm_index].pcnt=4;
        param.perms[perm_index].mod=0;
        param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
        param.perms[perm_index].p[0].x= 0;
        param.perms[perm_index].p[0].y= 0;
        param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[1].y= 0;
        param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
        param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
        param.perms[perm_index].p[3].x= 0;
        param.perms[perm_index].p[3].y= param.frameInfo.height - 1;

        perm_index = 3;
        param.perms[perm_index].mod=1;
        param.perms[perm_index].r.ul.x = 0;
        param.perms[perm_index].r.ul.y = 0;
        param.perms[perm_index].r.br.x = 500;//param.frameInfo.width / 2;
        param.perms[perm_index].r.br.y = param.frameInfo.height - 1;

        perm_index = 4;
        param.perms[perm_index].mod=1;
        param.perms[perm_index].r.ul.x = 500;
        param.perms[perm_index].r.ul.y = 0;
        param.perms[perm_index].r.br.x = 620;//param.frameInfo.width / 2;
        param.perms[perm_index].r.br.y = param.frameInfo.height - 1;

        perm_index = 5;
        param.perms[perm_index].mod=2;
        param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
        param.perms[perm_index].p[0].x= 400;
        param.perms[perm_index].p[0].y= 1;
        param.perms[perm_index].p[1].x= 400;
        param.perms[perm_index].p[1].y= sensor_sub_height-1;

        perm_index = 6;
        param.perms[perm_index].mod=2;
        param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
        param.perms[perm_index].p[0].x= 400;
        param.perms[perm_index].p[0].y= 1;
        param.perms[perm_index].p[1].x= 400;
        param.perms[perm_index].p[1].y= sensor_sub_height-1;
    }


    // printf("MultiobjectDetInterfaceInit\n");
    *interface = MultiobjectDetInterfaceInit(&param);
    if (*interface == NULL) {
        printf("MultiobjectDetInterfaceInit failed\n");
        return -1;
    }
    ret = (*interface)->init(*interface);
    if(ret < 0){
        printf("interface_init error\n");
        return -1;
    }

    return 0;
}

int sample_ivs_multiobjectdet_stop(int chn_num, IMPIVSInterface *interface) {
    int ret = 0;
    interface->exit(interface);
    MultiobjectDetInterfaceExit(interface);

    return 0;
}

int main(int argc, char *argv[]) {
    // printf("multiobject detect\n");
    int ret = 0;
    IMPIVSInterface *interface = NULL;
    multiobjectdet_param_output_t *result = NULL;

    IVSPhyFrame nv12_frame;
    nv12_frame.width = atoi(argv[2]);
    nv12_frame.height = atoi(argv[3]);
    sensor_sub_width = nv12_frame.width;
    sensor_sub_height = nv12_frame.height;

    int j;
    for (j=0; j<1;j++){
        printf("j: %d\n", j);
    /* Step.6 Start to ivs */
    ret = sample_ivs_multiobjectdet_start(0, 2, &interface);
    if (ret < 0) {
        IMP_LOG_ERR(TAG, "sample_ivs_multiobjectdet_start(0, 2) failed\n");
        return -1;
    }

    FILE *fp = NULL;
    int nv12_size = nv12_frame.width*nv12_frame.height*sizeof(unsigned char)*1.5;
#if 0
    unsigned char* nv12_data = (unsigned char*)malloc(nv12_size);
    nv12_frame.data = nv12_data;
    fp = fopen(argv[1], "rb");
#ifdef ONE_NV12
    if(fp){
        ret = fread(nv12_data, 1, nv12_size, fp);
        fclose(fp);
    }else{
        printf("open nv12 file failed\n");
        return -1;
    }
#endif

#else
    // FILE *fp = NULL;
	int src_w, src_h, src_size;
	// void * src_base = NULL;
	// void * src_paddr = NULL;
	int rmem_fp;
	int test_fp;
	void * rmem_vaddr_test;

    nv12_frame.phydata = 0x4000000;//使用物理地址
	rmem_fp = open("/dev/rmem", O_RDWR | O_SYNC);
	if(rmem_fp < 0)
	{
		printf("open /dev/rmem failed\n");
		return -1;
	}
	// rmem_vaddr_test = mmap(NULL, nv12_size, PROT_READ | PROT_WRITE, MAP_SHARED, rmem_fp, (off_t)src_paddr);
    rmem_vaddr_test = mmap(NULL, nv12_size, PROT_READ | PROT_WRITE, MAP_SHARED, rmem_fp, (off_t)nv12_frame.phydata);
    nv12_frame.data = rmem_vaddr_test;
	printf("rmem_vaddr_test = %x\n", rmem_vaddr_test);
	if (rmem_vaddr_test == 0) {
		printf("AIP: ioaddr mmap failed\n");
		ret = -1;
	}
	close(rmem_fp);

    fp = fopen(argv[1], "r");
#ifdef ONE_NV12
	if(fp == NULL){
		printf("open nv12 file failed\n");
		return -1;
	}else {
		ret = fread(rmem_vaddr_test, 32, nv12_size/32, fp);
		fclose(fp);
	}
#endif
#endif

    int i;
    for (i=0; i<1; i++){
    // while(true){

    printf("sample_ivs_multiobjectdet_start\n");
    IMPFrameInfo nv12_frameinfo;
#ifdef INTRUDE_OPEN
    /* 设置周界入侵（举例） */
    int inturde_perm_clsid_person = 0;// 人形入侵周界(和目标类别一致)
    int inturde_perm_clsid_face = 10;// 人脸入侵周界
    /*区域入侵信息存取*/
    Node* head_perm1 = NULL;
    Node* head_perm2 = NULL;
    Node* head_perm3 = NULL;
    Node* head_perm7 = NULL;
#endif

    /*Step.7 Get resulti*/
    int frame_num = 0;

    int rrr = 0;
#ifdef TEST
    int pred_person_count = 0;
    int pred_vehicle_count = 0;
    int pred_pet_count = 0;
#endif
  while(true){
  // if(1){
 //  for (int ii=0; ii<1000; ii++){
    // for (int ii=0; ii<9*3; ii++){
#ifndef ONE_NV12
        if(fp){
            ret = fread(rmem_vaddr_test, 1, nv12_size, fp);
        }else{
            printf("open nv12 file failed\n");
            return -1;
        }

        if (ret == 0){
             break;
        }
#endif
        frame_num++;
        printf("frame_num: %d\n", frame_num);
        // printf("frame_num: %d\n", frame_num);
        nv12_frameinfo.width = nv12_frame.width;
        nv12_frameinfo.height = nv12_frame.height;
        nv12_frameinfo.virAddr = (uint32_t)nv12_frame.data;
        nv12_frameinfo.phyAddr = (uint32_t)nv12_frame.phydata;//使用物理地址
        nv12_frameinfo.pixfmt = PIX_FMT_NV12;
        nv12_frameinfo.size = nv12_size;
        nv12_frameinfo.index = rand() % SENSOR_SIZE;

#ifdef SET_PARAM
        int sn = 3;
        if(frame_num%sn == 0){
            printf("==================\n");
            int ret;
            multiobjectdet_param_input_t param;
            ret = interface->getParam(interface, &param);
            if (ret < 0){
                IMP_LOG_ERR(TAG, "interface->getParam(%d) failed\n", 0);
                return -1;
            }
#if 0
            param.fast_update_params = true;
            // param.switch_stop_det = !param.switch_stop_det;
            // param.f.w = 384;
            // printf("j: %d switch_stop_det: %d\n", j, param.switch_stop_det);
            printf("enable_move: %d param.open_move_filter: %d\n", param.enable_move, param.open_move_filter);
            printf("linger_switch: %d linger_time: %d\n", param.linger_switch, param.linger_time);
            printf("param.enable_perm: %d\n", param.enable_perm);
            printf("sense[9]: %d\n", param.sense[9]);
            printf("detdist: %d\n", param.detdist);

            param.sense[9] = 4;
            param.detdist = 0;

            param.open_move_filter = !param.open_move_filter;
            printf("detdist: %d\n", param.detdist);
            bool set_enable_move = !param.enable_move;
            printf("set_enable_move: %d\n", set_enable_move);
            if (param.open_move_filter || set_enable_move){
                printf("detdist: %d\n", param.detdist);
                if (param.enable_move==false && set_enable_move){ //false->true:reset move; true->false no reset move
                    param.switch_move_reset = true;
                    param.move_sldwin_size=2; //建议给2，第二帧出结果
                }
            }

            param.enable_move = set_enable_move;

            // param.is_feedback_motor_status = true;
            // param.is_motor_stop = true;   //true or false param.is_feedback_motor_status = true;

            // param.enable_perm = !param.enable_perm;
            param.linger_switch = !param.linger_switch;
            if(param.linger_switch){
                param.switch_track = true;
                param.linger_time = 2;   /**<  徘徊逗留判定时间： 单位（帧），默认为1000帧(大约1分钟左右)，如果目标在画面中停留时间超过n帧，认定为徘徊人员，徘徊人数会增加*/
                param.enable_perm = true;
            }

            if(param.enable_perm)
                printf("mod: %d permcnt: %d\n", param.perms[0].mod, param.permcnt);

            if(param.enable_perm){
                param.permcnt = 1;
                param.switch_track = true;
                int perm_index = 0;
                param.perms[perm_index].pcnt=4;
                param.perms[perm_index].mod=0;
                param.perms[perm_index].p = (IVSPoint *)malloc(param.perms[perm_index].pcnt* sizeof(IVSPoint));
                param.perms[perm_index].p[0].x= 0;
                param.perms[perm_index].p[0].y= 0;
                param.perms[perm_index].p[1].x= 500;//param.frameInfo.width / 2;
                param.perms[perm_index].p[1].y= 0;
                param.perms[perm_index].p[2].x= 500;//param.frameInfo.width / 2;
                param.perms[perm_index].p[2].y= param.frameInfo.height - 1;
                param.perms[perm_index].p[3].x= 0;
                param.perms[perm_index].p[3].y= param.frameInfo.height - 1;
            }
#else
            int model_num = 200;
            if(frame_num%model_num < sn * 1){
                param.model_path[0] = "./model/personvehicleDet-800K.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehicleDet-800K";
            }
            else if(frame_num%model_num < sn * 2){
                param.model_path[0] = "./model/personvehiclepetDet-800K.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehiclepetDet-800K";
            }
            else if(frame_num%model_num < sn * 3){
                param.model_path[0] = "./model/personvehicleDet-800K-block.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehicleDet-800K-block";
            }
            else if(frame_num%model_num < sn * 4){
                param.model_path[0] = "./model/personvehicleDet-2.4M.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehicleDet-2.4M";
            }
            else if(frame_num%model_num < sn * 5){
                param.model_path[0] = "./model/personvehiclepetDet-2.4M.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehiclepetDet-2.4M";
            }
            else if (frame_num%model_num < sn * 6){
                param.model_path[0] = "./model/personvehiclepetparcelDet-1.2M.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehiclepetparcelDet-1.2M";
            }
            else if (frame_num%model_num < sn * 7){
                param.model_path[0] = "./model/gestureDet-1.2M-jzt.mgk";  //现有模型: readme.fpd
                // param.model_type = "gestureDet-1.2M";
            }
            else if(frame_num%model_num < sn * 8){
                param.model_path[0] = "./model/personvehiclecycleDet-4.2M.mgk";  //现有模型: readme.fpd
                // param.model_type = "personvehiclecycleDet-4.2M";
            }
            else if(frame_num%model_num < sn * 9){
                param.model_path[0] = "./model/facepersonvehiclepetparcelDet-6.3M.mgk";  //现有模型: readme.fpd
                // param.model_type = "facepersonvehiclepetparcelDet-6.3M";
            }

            // else if(frame_num%model_num == 3){
            //     param.model_path[0] = "./model/personvehicleDet-2.4M-jzt.mgk";  //现有模型: readme.fpd
            //     // param.model_type = "personvehicleDet-2.4M-jzt";
            // }

            // else if(frame_num%model_num == 5){
            //     param.model_path[0] = "./model/personvehicleDet-800K-800.mgk";  //现有模型: readme.fpd
            //     param.model_type = "personvehicleDet-800K-800.mgk";
            // }

            // else if(frame_num%model_num == 7){
            //     param.model_path[0] = "./model/personvehicleDet-800K-jzt.mgk";  //现有模型: readme.fpd
            //     // param.model_type = "personvehicleDet-800K-jzt";
            // }
#endif
            ret = interface->setParam(interface, &param);
            if (ret < 0){
                IMP_LOG_ERR(TAG, "interface->setParam(%d) failed\n", 0);
                return -1;
            }
            printf("detdist: %d\n", param.detdist);
        }
#endif
        if(1){
        uint64_t loop_start_us = get_time_us();
        ret = interface->preProcessSync(interface, &nv12_frameinfo);
        if (ret < 0) {
            printf("preProcessSync error\n");
            return -1;
        }
        ret = interface->processAsync(interface, &nv12_frameinfo);
        if (ret < 0) {
            printf("processAsync error\n");
            return -1;
        }
        ret = interface->getResult(interface, (void**)&result);
        if (ret < 0) {
            printf("getResult error\n");
            return -1;
        }

        /* 全部的检测结果 */
        multiobjectdet_param_output_t* r = (multiobjectdet_param_output_t*)result;
        printf("r->count %d, r->count_move=%d,index:%d\n", r->count, r->count_move,r->sensor_index);
        // printf("linger_count = %d, remove_virrail_count = %d\n",r->linger_count, r->remove_virrail_count);
        int i;
        //isperson
        if (r->count > 0){
            printf("\033[1;32misperson: %d \033[0m\n", r->isperson);
        }
        //移动宫格
//printf("r->move_grid_count %d\n", r->move_grid_count);
  //      for(int i= 0; i<r->move_grid_count; i++){
    //        IVSPoint* show_rect = &r->g_res.det_rects[i];
     //       printf("%d %d ", show_rect->x, show_rect->y);
      //  }
       // printf("\n");

        for(i = 0; i < r->count_move; i++){
            printf("move box: [%d, %d, %d, %d]\n", (int)r->move_rects[i].ul.x, (int)r->move_rects[i].ul.y, (int)r->move_rects[i].br.x, (int)r->move_rects[i].br.y);
        }

        for(i = 0; i < r->count; i++) {

            rrr++;
            int track_id = r->multiobject[i].track_id;
            int class_id = r->multiobject[i].class_id;
            float confidence = r->multiobject[i].confidence;
            IVSRect* show_rect = &r->multiobject[i].show_box;
            bool is_move = r->multiobject[i].is_move;
            bool is_move_obj = r->multiobject[i].is_move_obj;

            int x0,y0,x1,y1;
            x0 = (int)show_rect->ul.x;
            y0 = (int)show_rect->ul.y;
            x1 = (int)show_rect->br.x;
            y1 = (int)show_rect->br.y;
            // printf("is_multiobject: %d\n", r->multiobject[i].is_multiobject);
            printf("multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\n", track_id, class_id, confidence, x0, y0, x1, y1);
            // if (r->multiobject[i].is_multiobject){ //switch_track:true observation_period:5 active_count:2
            //     printf("[is_multiobject] multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\n", track_id, class_id, confidence, x0, y0, x1, y1);
            //     if (class_id==0) pred_person_count++;
            // }

#ifdef LINE_OPEN
            int roi_1 = r->multiobject[i].person_info[0].perimeter;
            int roi_2 = r->multiobject[i].person_info[1].perimeter;
            int roi_3 = r->multiobject[i].person_info[2].perimeter;
            int roi_4 = r->multiobject[i].person_info[3].rectangle;
            int roi_5 = r->multiobject[i].person_info[4].rectangle;
            int line_1 = r->multiobject[i].person_info[5].line;
            int line_2 = r->multiobject[i].person_info[6].line;
            int64_t intrude = r->multiobject[i].intrude;
            int linger = r->multiobject[i].linger_info;
            int virrail = r->multiobject[i].virrail_info;
            int64_t intrude_state = r->multiobject[i].intrude_state;
            printf("multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d], intrude = %lld, intrude_state = %lld, linger: %d, virrail: %d, is_move:%d\n", track_id, class_id, confidence, x0, y0, x1, y1, intrude, intrude_state, linger, virrail, is_move);
            printf("intrude: roi_1 = %d, roi_2 = %d, roi_3 = %d, roi_4 = %d, roi_5 = %d, line_1 = %d, line_2 = %d\n", roi_1, roi_2, roi_3, roi_4, roi_5, line_1, line_2);
#endif

#ifdef INTRUDE_OPEN
            /*第一个周界，人形入侵周界1, 和客户自己设定周界有关，此例第一个周界是区域周界，因此标志位在低5位*/
            if((1<<(5-1) & r->multiobject[i].intrude) && r->multiobject[i].class_id==inturde_perm_clsid_person){
                // printf("\033[32m ======>perm1_person multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d] \033[0m \n", track_id, class_id, confidence, x0, y0, x1, y1);
                insertNodeAtHead(&head_perm1, r->multiobject[i]);
            }

            /*人脸入侵周界2, 此例第2个周界是区域周界，因此标志位在低6位*/
            if((1<<(6-1) & r->multiobject[i].intrude) && r->multiobject[i].class_id==inturde_perm_clsid_face){
                // printf("\033[32m ======>perm2_face multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d] \033[0m\n", track_id, class_id, confidence, x0, y0, x1, y1);
                insertNodeAtHead(&head_perm2, r->multiobject[i]);
            }

            /*人脸_人形入侵周界3, 此例第3个周界是区域周界，因此标志位在低7位*/
            if((1<<(7-1) & r->multiobject[i].intrude) && (r->multiobject[i].class_id==0 || r->multiobject[i].class_id==1)){
                // printf("\033[32m ======>perm2_face multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d] \033[0m\n", track_id, class_id, confidence, x0, y0, x1, y1);
                insertNodeAtHead(&head_perm3, r->multiobject[i]);
            }

            /*人形入侵周界7,和客户自己设定周界有关，此处第7个周界是线周界,且是线周界里面的第2个，因此标志位在低14位, 状态值状态值由低23和24位共同表示*/
            if((1<<(14-1) & r->multiobject[i].intrude) && r->multiobject[i].class_id==inturde_perm_clsid_person){
                if(r->multiobject[i].intrude >> (23-1) & 1){
                    r->multiobject[i].line_state = -1; // printf("顺时针越线.\n");
                }
                else{// r->multiobject[i].intrude >> (24-1) & 1
                    r->multiobject[i].line_state = 1;// printf("逆时针越线.\n");
                }
                // printf("\033[35m ======>perm7_person multiobject location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d], intrude_line_state = %d \033[30m\n", track_id, class_id, confidence, x0, y0, x1, y1, intrude_line_state);
                insertNodeAtHead(&head_perm7, r->multiobject[i]);
            }
#endif

#ifdef LIGENER_OPEN
            //第一个徘徊-person区域
            if((1<<(2-1) & r->multiobject[i].linger_info) && r->multiobject[i].class_id==1 ){
                printf("\033[31m linger******perm1-person location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\033[0m \n", track_id, class_id, confidence, x0, y0, x1, y1);
            }
            //第二个徘徊-person区域
            if((1<<(5-1) & r->multiobject[i].linger_info) && (r->multiobject[i].class_id==1) ){
                printf("\033[31m linger*****perm2-person location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\033[0m \n", track_id, class_id, confidence, x0, y0, x1, y1);
            }
#endif

#ifdef VIRRAIL_OPEN
            //第一个虚拟围栏-person区域
            if((1<<(2-1) & r->multiobject[i].virrail_info) && r->multiobject[i].class_id==1 ){
                printf("\033[32m virrail====perm1-person location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\033[0m \n", track_id, class_id, confidence, x0, y0, x1, y1);
            }
            //第二个虚拟围栏-person区域
            if((1<<(5-1) & r->multiobject[i].virrail_info) && (r->multiobject[i].class_id==1) ){
                printf("\033[32m virrail====perm2-person location: trackID[%d], classID[%d], confidence[%f], [%d, %d, %d, %d]\033[0m \n", track_id, class_id, confidence, x0, y0, x1, y1);
            }
#endif
        }
        printf("\n");
#ifdef TEST
        for(i = 0; i < r->count; i++) {
            if (r->multiobject[i].class_id==0){ //person
                pred_person_count++;
                break;
            }
        }
        for(i = 0; i < r->count; i++) {
            if (r->multiobject[i].class_id==1 || r->multiobject[i].class_id==2 || r->multiobject[i].class_id==3){ //vehicle
                pred_vehicle_count++;
                break;
            }
        }
        for(i = 0; i < r->count; i++) {
            if (r->multiobject[i].class_id==7 || r->multiobject[i].class_id==8){ //pet
                pred_pet_count++;
                break;
            }
        }
#endif
#ifdef SAVE_DATA
        FILE* fp;
        char picname[128];
        int h = r->det_data.height;
        int w = r->det_data.width;
        int det_data_size = h * w * 1.5;
        sprintf(picname, "./detdata_%dx%d.yuv", w, h);
        fp = fopen(picname, "wb");
        fwrite(r->det_data.data, sizeof(unsigned char) * det_data_size, 1, fp);
        fclose(fp);
#endif

#ifdef INTRUDE_OPEN
        /*show result detected on differen perm*/
        traverseList(head_perm1, 1, false);
        traverseList(head_perm2, 2, false);
        traverseList(head_perm3, 3, false);
        traverseList(head_perm7, 7, true);

        freeList(head_perm1);
        freeList(head_perm2);
        freeList(head_perm3);
        freeList(head_perm7);
#endif

#ifdef HOTMAP_OPEN
        bool hot_save = true;
        if(hot_save){
            printf("sample hot map sss\n");
            FILE* fp;
            char picname[128];
            struct timeval tv;
            gettimeofday(&tv, NULL);
            uint64_t time_last = tv.tv_sec*1000000 + tv.tv_usec;
            sprintf(picname, "/mnt/t41/hotmap_w%d_h%d.bin", 60, 34);
            fp = fopen(picname, "wb");
            fwrite(r->hotmap_data, sizeof(uint8_t) * r->hotmap_size, 1, fp);
            fclose(fp);
            printf("sample hot map eee, %c \n", picname);
        }
#endif
        ret = interface->releaseResult(interface, (void*)&result);
        if (ret < 0) {
            printf("releaseResult error\n");
        return -1;
        }

        uint64_t loop_elapsed_us = get_time_us() - loop_start_us;
        if (loop_elapsed_us < LOOP_INTERVAL_US) {
            usleep((useconds_t)(LOOP_INTERVAL_US - loop_elapsed_us));
        }
    }
    }
#ifdef TEST
    printf("frame_num: %d\n", frame_num);
    printf("pred_person_count: %d %f\n", pred_person_count, pred_person_count/(float)frame_num);
    printf("pred_vehicle_count: %d %f\n", pred_vehicle_count, pred_vehicle_count/(float)frame_num);
    printf("pred_pet_count: %d %f\n", pred_pet_count, pred_pet_count/(float)frame_num);
#endif
#ifndef ONE_NV12
    fclose(fp);
#endif
    // fclose(fr);
    }
    /* Step.8 stop to ivs */
    printf("sample_ivs_multiobjectdet_stop\n");
    ret = sample_ivs_multiobjectdet_stop(2, interface);
    if (ret < 0) {
        IMP_LOG_ERR(TAG, "sample_ivs_multiobjectdet_stop(0) failed\n");
        return -1;
    }
    // free(nv12_data);
    }


#ifdef MODEL_BUFF
    free(model_bin);
#endif

    return 0;
}

