/*
 * IMP OSD header file.
 *
 * Copyright (C) 2015 Ingenic Semiconductor Co.,Ltd
 */

#ifndef __IMP_OSD_H__
#define __IMP_OSD_H__

#include "imp_common.h"
#include "imp_isp.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* __cplusplus */
/**
 * @file
 * IMP OSD module header file
 */


/**
 * @defgroup IMP_OSD
 * @ingroup imp
 * @brief OSD module, which can overlay pictures, bitmaps, lines, and rectangular boxes on video streams.
 *
 * @section osd_summary 1 Module introduction.
 * OSD stands for on-screen display. It overlays lines, pictures, and other information on video frames.
 *
 * @section osd_concept 2 Relevant concepts
 * @subsection osd_region 2.1 Region
 *
 * A Region, abbreviated as Rgn in the API, describes one overlay object handled by the OSD module.
 * Image regions support alpha blending. See @ref osd_region_type for the available overlay types.
 *
 * @subsection osd_region_type 2.1 Region type
 * Region has the following types:\n
 * OSD_REG_LINE: Line\n
 * OSD_REG_RECT: Rectangle\n
 * OSD_REG_BITMAP: Bitmap\n
 * OSD_REG_COVER: Cover\n
 * OSD_REG_PIC: Picture\n
 *
 * Bitmaps provide monochrome pixel overlays, while images provide RGBA alpha overlays.
 *
 * @section osd_fun 3 Module function.
 * The OSD module supports line, rectangle frame, bitmap overlay, rectangle occlusion, and image overlay.
 * Lines, rectangular boxes, and bitmaps are processed by software. Rectangular cover and picture overlay are processed by hardware.
 *
 * @section osd_use 4
 * The following steps are used to use OSD:
 * 1. Create OSD group
 * 2. Bind an OSD group to the system
 * 3. Creating an OSD Region
 * 4. Register an OSD area with an OSD group
 * 5. Set the area properties and area properties of the OSD group
 * 6. Set the OSD function switch
 * @{
 */

/**
 * Error return value
 */
#define INVHANDLE		(-1)

enum
{
	IMP_OK_OSD_ALL					= 0x0 ,			/* Normal operation */
	/* OSD */
	IMP_ERR_OSD_CHNID				= 0x80020001,	/* The channel ID exceeds the legal range */
	IMP_ERR_OSD_PARAM				= 0x80020002,	/* Parameter out of legal range */
	IMP_ERR_OSD_EXIST				= 0x80020004,	/* Attempt to apply for or create an existing device, channel or resource */
	IMP_ERR_OSD_UNEXIST				= 0x80020008,	/* Attempt to use or destroy non-existent equipment, channels or resources */
	IMP_ERR_OSD_NULL_PTR			= 0x80020010,	/* Null pointer in function parameter */
	IMP_ERR_OSD_NOT_CONFIG			= 0x80020020,	/* Not configured before use */
	IMP_ERR_OSD_NOT_SUPPORT			= 0x80020040,	/* Unsupported parameters or functions */
	IMP_ERR_OSD_PERM				= 0x80020080,	/* operation not permitted */
	IMP_ERR_OSD_NOMEM				= 0x80020100,	/* Failed to allocate memory */
	IMP_ERR_OSD_NOBUF				= 0x80020200,	/* Failed to allocate buffer */
	IMP_ERR_OSD_BUF_EMPTY			= 0x80020400,	/* No data in buffer */
	IMP_ERR_OSD_BUF_FULL			= 0x80020800,	/* The buffer is full */
	IMP_ERR_OSD_BUF_SIZE			= 0x80021000,	/* Insufficient buffer space */
	IMP_ERR_OSD_SYS_NOTREADY		= 0x80022000,	/* The system is not initialized or the corresponding module is not loaded */
	IMP_ERR_OSD_OVERTIME			= 0x80024000,	/* Wait timeout */
	IMP_ERR_OSD_RESOURCE_REQUEST	= 0x80028000,	/* Resource request failed */
};

/**
 * OSD Regional handle
 */
typedef int IMPRgnHandle;

/**
 * OSD IPU color constants.
 */
typedef enum {
	 OSD_IPU_BLACK	 = 0xff000000, /**< Black */
	 OSD_IPU_WHITE	 = 0xffffffff, /**< Write */
	 OSD_IPU_RED	 = 0xffff0000, /**< RED */
	 OSD_IPU_GREEN	 = 0xff00ff00, /**< GREEN */
	 OSD_IPU_BLUE	 = 0xff0000ff, /**< BLUE */
	/* Any color value in 0xAARRGGBB format is valid. */
}IMPIpuColour;

/**
 * OSD Area Type
 */
typedef enum {
	OSD_REG_INV					= 0, /**< undefined */
	OSD_REG_HORIZONTAL_LINE		= 1, /**< Horizontal lineHorizontal line */
	OSD_REG_VERTICAL_LINE		= 2, /**< vertical line */
	OSD_REG_RECT		= 3, /**< rectangular */
	OSD_REG_FOUR_CORNER_RECT  = 4, /**< The corners of the rectangle */
	OSD_REG_BITMAP		= 5, /**< Bitmap images */
	OSD_REG_COVER		= 6, /**< Rectangular block */
	OSD_REG_PIC			= 7, /**< Picture, suitable for logos or timestamps */
	OSD_REG_PIC_RMEM	= 8, /**< Picture, suitable for logos or timestamps, backed by the internal RMEM pool */
	OSD_REG_SLASH		= 9, /**< Slash */
	OSD_REG_ISP_PIC		  = 10, /**< ISP-only picture drawing path */
	OSD_REG_ISP_LINE_RECT = 11, /**< ISP-only line/rectangle drawing path */
	OSD_REG_ISP_COVER	  = 12, /**< ISP-only cover drawing path */
	OSD_REG_MOSAIC = 13, /**< Mosaic that directly modifies the target frame */
} IMPOsdRgnType;

/**
 * OSD area lines and rectangular data
 */
typedef struct {
	uint32_t		color;			/**< Color; supports IMPOsdColour values or any literal 0xAARRGGBB color */
	uint32_t		linewidth;		/**< Line width*/
	uint32_t		linelength;		/**< Line length*/
	uint32_t		rectlinelength; /**< The line length of the half border*/
} lineRectData;

/**
 * The OSD area blocks data
 */
typedef struct {
	uint32_t		color;			/**< Color in 0xAARRGGBB form; the API uses the BGRA/NV12 cover path */
} coverData;


/**
 * OSD area image data
 */
typedef struct {
	void				*pData;			/**< Picture data pointer; the data is copied internally when the region is created or updated */
} picData;

/**
 * OSD area attribute data
 */
typedef union {
	void				*bitmapData;		/**< Bitmap payload; copied into internal storage when created or updated */
	lineRectData			lineRectData;		/**< Line and rectangle data */
	coverData			coverData;		/**< Keep out of data */
	picData				picData;		/**< Picture payload; copied into internal storage when created or updated */
} IMPOSDRgnAttrData;

/**
 * OSD font size data
 */
typedef struct {
	unsigned int fontWidth;		/**< Width of one glyph cell, in pixels */
	unsigned int fontHeight;	/**< Height of one glyph cell, in pixels */
} IMPOSDFontSizeAttrData;

/**
 * OSD font attribute data
 */
typedef struct {
	unsigned int			invertColorSwitch;		/**< Timestamp inversion switch; only meaningful for bitmap/picture style regions */
	unsigned int			luminance;				/**< Brightness reference default 190*/
	unsigned int			length;					/**< Glyph count; it should not exceed the 20-entry colType array */
	IMPOSDFontSizeAttrData	data;					/**< Timestamp character size attribute data */
	unsigned int			istimestamp;			/**< Whether the image data is a timestamp */
	unsigned int			colType[20];			/**< Per-character inversion markers for the main-stream timestamp, up to 20 characters */
} IMPOSDFontAttrData;

/**
 * ISP OSD drawing attribute set.
 */
typedef struct {
	IMPISPDrawBlockAttr stDrawAttr;		/**< ISP line/rectangle drawing attributes */
	IMPISPOSDBlockAttr	stpicAttr;		/**< ISP picture drawing attributes */
	IMPISPMaskBlockAttr stCoverAttr;	/**< ISP cover-block drawing attributes */
}IMPOSDIspDraw;

/**
 * OSD Mosaic data
 */
typedef struct mosaicPointAttr{
	int x;					/**< Mosaic start x coordinate; must be aligned to 2 */
	int y;					/**< Mosaic start y coordinate; must be aligned to 2 */
	int mosaic_width;		/**< Mosaic region width; must be aligned to 2, and x + mosaic_width must stay inside the frame */
	int mosaic_height;		/**< Mosaic region height; must be aligned to 2, and y + mosaic_height must stay inside the frame */
	int frame_width;		/**< Target frame width; must be aligned to 2 */
	int frame_height;		/**< Target frame height; must be aligned to 2 */
	int mosaic_min_size;	/**< Minimum mosaic block size; must be aligned to 2. The API only modifies the Y plane */
} IMPOSDMosaicAttr;

/**
 * 2bit Attributes
 */
typedef struct twoBitAttr{
	uint32_t twobit_mask;					/**< Mask selector for the 2-bit template */
	uint32_t twobit_bit0_fmt;				/**< Display format for bit0; the top 8 bits encode alpha and the remaining bits encode color */
	uint32_t twobit_bit1_fmt;				/**< Display format for bit1; the top 8 bits encode alpha and the remaining bits encode color */
} IMPOSD2BitAttr;

/**
 * OSD Area Attributes
 */
typedef struct {
	IMPOsdRgnType		type;			/**< OSD Area Type */
	IMPRect				rect;			/**< Rectangle data; p0/p1 are inclusive endpoints, and picture/cover/mosaic regions must keep the final draw rectangle inside the frame */
	IMPLine				line;			/**< Linear data */
	IMPPixelFormat		fmt;			/**< Pixel format; for BITMAP/PIC/PIC_RMEM it decides the internal buffer size, and NV12/NV21 uses w*h*3/2 */
	IMPOSDRgnAttrData	data;			/**< Region payload; bitmap/picture types are copied by value rather than borrowing the caller's pointer */
	IMPOSDIspDraw		osdispdraw;		/**< ISP Draws OSD attributes */
	IMPOSDFontAttrData	fontData;		/**< OSD font attribute data */
	IMPOSDMosaicAttr	mosaicAttr;		/**< Mosaic data */
	IMPOSD2BitAttr		bitAttr;		/**< 2bit data */
} IMPOSDRgnAttr;

/**
 * Specifies the validity time stamp of the OSD area
 */
typedef struct {
	uint64_t ts;						/**< Effective timestamp in microseconds; use the same time base as the input frame timestamps */
	uint64_t minus;						/**< Lower bound; not used when deciding the active window, recommended to set it to 0 */
	uint64_t plus;						/**< Upper bound; not used when deciding the active window, recommended to set it to 0 */
} IMPOSDRgnTimestamp;

/**
 * Area attributes of the OSD group
 */
typedef struct {
	int					show;			/**< Whether the region is shown */
	IMPPoint			offPos;			/**< Final overlay offset applied on top of the region coordinates */
	float				scalex;			/**< X scale factor; 0 is treated as 1 internally */
	float				scaley;			/**< Y scale factor; 0 is treated as 1 internally */
	int					gAlphaEn;		/**< Group-alpha enable flag; values greater than 0 make the group alpha path active */
	int					fgAlhpa;		/**< Foreground alpha; the API mainly uses the low 8 bits */
	int					bgAlhpa;		/**< Background alpha; the API mainly uses the low 8 bits */
	int					layer;			/**< Overlay order inside the group */
} IMPOSDGrpRgnAttr;

/**
 * Specifies the status of the OSD region.
 */
typedef struct stRgnCreateStat{
	int status;							/**< Region creation state: 0 means the slot is free, 1 means the region handle has been created */
}IMPOSDRgnCreateStat;

/**
 * OSD area registration status.
 */
typedef struct stRgnRigsterStat{
	int status;							/**< Region registration state inside the group: 0 means not registered, 1 means registered */
}IMPOSDRgnRegisterStat;

typedef int (*OSD_Frame_CALLBACK)(int group_index, IMPFrameInfo *frame);

/**
 * @fn int IMP_OSD_SetPoolSize(int size);
 *
 * set OSD rmem pool size
 *
 * @param[in] size OSD rmem pool size; must be greater than 0.
 *
 *
 * @retval	0 success
 * @retval -1 failed
 *
 * @remarks size must be greater than 0.
 * @remarks The value is stored as the backing-pool size used when the OSD module initializes its internal RMEM allocator. Changing it does not resize an already-created pool.
 *
 * @attention When a non-default pool size is required, set it before the OSD
 * module is initialized for the first time; typically call it before
 * IMP_System_Init. Calling it after IMP_OSD_CreateGroup or after OSD regions
 * have been created does not rebuild the already allocated OSD memory pool.
 */
int IMP_OSD_SetPoolSize(int size);


/**
 * @fn int IMP_OSD_SetMosaic(unsigned char *frame_virAddr, IMPOSDMosaicAttr *mosaicAttr);
 *
 * OSD Mosaic
 *
 * @param[in] frame_virAddr Virtual address of the frame to be modified in place
 * @param[in] mosaicAttr Mosaic parameters; x, y, frame_width, frame_height, mosaic_width, mosaic_height, and mosaic_min_size must all be 2-byte aligned and stay inside the frame
 *
 *
 * @retval	0 success
 * @retval -1 failed
 *
 * @remarks The API edits the supplied frame buffer directly and only applies the mosaic effect to the Y plane.
 *
 * @attention frame_virAddr and mosaicAttr must be valid, and the mosaic
 * rectangle must stay inside the frame buffer.
 */
int IMP_OSD_SetMosaic(unsigned char *frame_virAddr, IMPOSDMosaicAttr *mosaicAttr);

/**
 * @fn int IMP_OSD_RgnCreate_Query(IMPRgnHandle handle,IMPOSDRgnCreateStat *pstStatus)
 *
 * Example Query the status of an OSD region
 *
 * @param[in] handle Region handle to query
 * @param[out] pstStatus Destination structure for the current creation state
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks pstStatus->status is 0 when the region slot is free and 1 when the handle has already been created.
 *
 * @attention The queried handle must be within the public OSD handle range:
 * 0 <= handle < NR_MAX_OSD_REGION.
 */
int IMP_OSD_RgnCreate_Query(IMPRgnHandle handle,IMPOSDRgnCreateStat *pstStatus);

/**
 * @fn int IMP_OSD_RgnRegister_Query(IMPRgnHandle handle,int grpNum,IMPOSDRgnRegisterStat *pstStatus)
 *
 * Query the osd region registration status
 *
 * @param[in] handle Region handle to query
 * @param[in] grpNum OSD group number,Value range: [0, @ref NR_MAX_OSD_GROUPS - 1]
 * @param[out] pstStatus Destination structure for the current registration state
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks pstStatus->status is 0 when the region is not registered in the group and 1 when the registration exists.
 *
 * @attention The handle and group must be valid public OSD indexes:
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_RgnRegister_Query(IMPRgnHandle handle,int grpNum,IMPOSDRgnRegisterStat *pstStatus);


/**
 * @fn int IMP_OSD_CreateGroup(int grpNum)
 *
 * Create OSD group
 *
 * @param[in] grpNum OSD group number,Value range: [0, @ref NR_MAX_OSD_GROUPS - 1]
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks This creates only the OSD group bookkeeping node. Rendering still requires the group to be connected into the pipeline and started explicitly.
 *
 * @attention Create the group before registering regions, installing a callback,
 * or binding the OSD group into a data path.
 * @attention Callers must enforce 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_CreateGroup(int grpNum);

/**
 * @fn int IMP_OSD_DestroyGroup(int grpNum)
 *
 * Destruction of OSD group
 *
 * @param[in] grpNum OSD group number,Value range: [0, @ref NR_MAX_OSD_GROUPS - 1]
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that the corresponding group has been created.
 *
 * @attention Stop the group, unbind it from the system path, and unregister its
 * regions first so their lifecycle stays explicit and easy to track.
 * @attention Callers must enforce 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_DestroyGroup(int grpNum);

/**
 * @fn int IMP_OSD_AttachToGroup(IMPCell *from, IMPCell *to)
 *
 * Add the OSD group to the system
 *
 * @param[in] from OSD unit
 * @param[in] to Other units in the system
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks This API delegates to the system attach path and keeps the legacy OSD-insertion workflow available for compatibility.
 * @remarks In the latest SDK version, binding the OSD node into the system data flow is preferred over the attach-style workflow.
 * See the @ref bind example for details
 *
 * @attention from should identify the OSD cell and to should identify an already created downstream cell in the same data path.
 */
int IMP_OSD_AttachToGroup(IMPCell *from, IMPCell *to);

/**
 * @fn IMPRgnHandle IMP_OSD_CreateRgn(IMPOSDRgnAttr *prAttr)
 *
 * Creating an OSD Region
 *
 * @param[in] prAttr OSD Regional attribute
 *
 * @retval Greater than or equal to 0 is successful
 * @retval Less than 0 fails
 *
 * @remarks For OSD_REG_BITMAP, OSD_REG_PIC, and OSD_REG_PIC_RMEM, the API allocates its own storage and copies the image payload, so it no longer depends on the caller's original buffer after creation.
 * @remarks Region handles come from a finite internal pool; once created, the handle remains busy until IMP_OSD_DestroyRgn succeeds.
 *
 * @attention Freeing or reusing the caller's source buffer after this call is fine, but the region itself must later be destroyed to return the handle to the pool.
 */
IMPRgnHandle IMP_OSD_CreateRgn(IMPOSDRgnAttr *prAttr);

/**
 * @fn void IMP_OSD_DestroyRgn(IMPRgnHandle handle)
 *
 * Destroying an OSD Area
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 *
 * @retval none
 *
 * @remarks This releases the internal bitmap/picture copy owned by the OSD region.
 *
 * @attention Unregister the region from every OSD group first. If the region is still referenced by a group, the API keeps the handle busy and does not reclaim it yet.
 * @attention Pass only a valid, not-yet-destroyed handle returned by a successful
 * IMP_OSD_CreateRgn call.
 */
void IMP_OSD_DestroyRgn(IMPRgnHandle handle);

/**
 * @fn int IMP_OSD_RegisterRgn(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * Registering an OSD Region
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] grpNum OSD group number
 * @param[in] pgrAttr OSD group display attributes. May be NULL; when NULL, the
 * region keeps the current default group display attributes stored in this group.
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created.
 * @remarks Registering a region increments its internal reference count. The region can only be destroyed after it has been unregistered from every group that references it.
 *
 * @attention Register the region before attempting to show it or to set per-group
 * region attributes. The same handle cannot be registered twice to the same group.
 * @attention Callers must enforce
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_RegisterRgn(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_UnRegisterRgn(IMPRgnHandle handle, int grpNum)
 *
 * Deregistering an OSD Region
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] grpNum OSD group number
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created and the corresponding region has been registered.
 * @remarks Once the last group registration is removed, IMP_OSD_DestroyRgn can reclaim the region handle and its internal storage.
 *
 * @attention Use the same group/handle pairing that was passed to IMP_OSD_RegisterRgn.
 * @attention Callers must enforce
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_UnRegisterRgn(IMPRgnHandle handle, int grpNum);

/**
 * @fn int IMP_OSD_SetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr)
 *
 * Setting region Properties
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] prAttr OSD Area Attributes
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that the corresponding region has been created.
 * @remarks For OSD_REG_BITMAP, OSD_REG_PIC, and OSD_REG_PIC_RMEM, the API may reallocate or replace its internal storage. Many PIC_RMEM type switches are not supported and return an error.
 *
 * @attention For bitmap or picture regions, the caller's payload buffer is copied by value. If the size or type changes, any pointer previously returned by IMP_OSD_GetRgnAttr may become stale.
 * @attention Callers must pass a valid created handle and a valid prAttr pointer.
 */
int IMP_OSD_SetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr);

/**
 * @fn int IMP_OSD_SetRgnAttrWithTimestamp(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr, IMPOSDRgnTimestamp *prTs)
 *
 * Set the region properties and validity time
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] prAttr OSD Regional attribute
 * @param[in] prTs Effect of time
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that the corresponding region has been created.
 * @remarks Only OSD_REG_RECT and OSD_REG_COVER are supported for this API, and the attribute change is triggered when the frame timestamp reaches prTs->ts.
 * @remarks prTs->ts is in microseconds. The minus and plus fields are not used when deciding the active window, so it is recommended to set them to 0.
 * @remarks The current FIFO depth is 25 attribute entries. After a successful
 * enqueue, the implementation also calls @ref IMP_OSD_SetRgnAttr immediately,
 * so the new attribute becomes the current base attribute at once.
 *
 * @attention prAttr and prTs must be valid, and the region must already be
 * created. The API queues timestamped attributes into an internal FIFO; queuing
 * too many updates in a short time can fail when the FIFO is full.
 * @attention Pass only a valid created region handle.
 */
int IMP_OSD_SetRgnAttrWithTimestamp(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr, IMPOSDRgnTimestamp *prTs);

/**
 * @fn int IMP_OSD_GetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr)
 *
 * Get region properties
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[out] prAttr OSD Regional attribute
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that the corresponding region has been created.
 * @remarks For OSD_REG_BITMAP, OSD_REG_PIC, and OSD_REG_PIC_RMEM, the returned payload pointer refers to OSD-owned internal storage rather than the caller's original buffer.
 *
 * @attention Do not free or overwrite bitmap/picture pointers returned through this API; treat them as read-only snapshots owned by OSD.
 * @attention Pass a valid created handle and a valid output pointer.
 */
int IMP_OSD_GetRgnAttr(IMPRgnHandle handle, IMPOSDRgnAttr *prAttr);

/**
 * @fn int IMP_OSD_UpdateRgnAttrData(IMPRgnHandle handle, IMPOSDRgnAttrData *prAttrData)
 *
 * Update region data attributes for OSD_REG_BITMAP, OSD_REG_PIC, and OSD_REG_PIC_RMEM region types only
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] prAttrData OSD Area data attributes
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To call this API, the corresponding region must have been created and the region type must be OSD_REG_BITMAP, OSD_REG_PIC, or OSD_REG_PIC_RMEM.
 * @remarks The payload is copied into the OSD module's internal storage.
 *
 * @attention The caller must provide a payload buffer whose size matches the region's current format and geometry.
 * @attention Pass a valid created handle and a valid prAttrData pointer.
 */
int IMP_OSD_UpdateRgnAttrData(IMPRgnHandle handle, IMPOSDRgnAttrData *prAttrData);

/**
 * @fn int IMP_OSD_SetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * Example Set the area properties of an OSD group
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] grpNum OSD group number.
 * @param[in] pgrAttr Area attributes of the OSD group
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created and the region has been created and registered.
 * @remarks Updating the layer field may immediately reorder the region among the group's active regions because the API keeps the busy list sorted by layer.
 *
 * @attention Use this to control the per-group presentation state of a region after registration.
 * @attention Callers must enforce
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_SetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_GetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr)
 *
 * Obtain the area attributes of the OSD group
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] grpNum OSD group number.
 * @param[out] pgrAttr Area attributes of the OSD group
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created and the region has been created and registered.
 * @remarks The returned value is the per-group presentation state, which can differ from the base region attributes returned by IMP_OSD_GetRgnAttr.
 *
 * @attention Query this after registration when the layer, visibility, alpha, or position values applied inside a specific group are required.
 * @attention Callers must enforce
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_GetGrpRgnAttr(IMPRgnHandle handle, int grpNum, IMPOSDGrpRgnAttr *pgrAttr);

/**
 * @fn int IMP_OSD_ShowRgn(IMPRgnHandle handle, int grpNum, int showFlag)
 *
 * Sets whether the group area is displayed
 *
 * @param[in] handle Area handle, the return value of IMP_OSD_CreateRgn
 * @param[in] grpNum OSD group number
 * @param[in] showFlag Enable or disable the OSD group area display function
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created and the region has been created and registered.
 * @remarks When showFlag is 0, any queued timestamp-based attribute updates for this region are cleared.
 *
 * @attention showFlag 0 hides the region and non-zero shows it. The region
 * must already be registered to the specified group.
 * @attention Callers must enforce
 * 0 <= handle < NR_MAX_OSD_REGION and
 * 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_ShowRgn(IMPRgnHandle handle, int grpNum, int showFlag);

/**
 * @fn int IMP_OSD_Start(int grpNum)
 *
 * The OSD group is displayed
 *
 * @param[in] grpNum OSD group number.
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created.
 * @remarks The API only turns the group's working state on; it does not create, destroy, or clear regions.
 *
 * @attention The group should already be inserted into the pipeline and have any
 * required regions registered before it is started. Typical order:
 * CreateGroup -> CreateRgn -> RegisterRgn -> Bind/Attach -> Start.
 * @attention Callers must enforce 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_Start(int grpNum);

/**
 * @fn int IMP_OSD_Stop(int grpNum)
 *
 * Disable the OSD group display function
 *
 * @param[in] grpNum OSD group number.
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks To invoke this API, ensure that the OSD group has been created.
 * @remarks The API only turns the group's working state off; it does not destroy existing regions automatically.
 *
 * @attention After stopping a group, any regions that should no longer exist still
 * need to be unregistered and destroyed explicitly. Typical release order:
 * Stop -> UnBind/Detach -> UnRegisterRgn -> DestroyRgn -> DestroyGroup.
 * @attention Callers must enforce 0 <= grpNum < NR_MAX_OSD_GROUPS.
 */
int IMP_OSD_Stop(int grpNum);

/**
 * @fn int IMP_OSD_SetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int bosdshow);
 *
 * Set the interface for an ISP to draw OSD attributes
 *
 * @param[in] sensornum Sensor index in the range [0, 4]
 * @param[in] prAttr ISP-drawn OSD attributes
 * @param[in] bosdshow OSD switch flag; 0 means draw only ISP OSD, 1 means ISP OSD may coexist with IPU/DBox/software OSD
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that IMP_ISP_EnableTuning has been invoked.
 * @remarks The API works for OSD_REG_ISP_LINE_RECT and OSD_REG_ISP_COVER. Although the parameter check accepts OSD_REG_ISP_PIC, the API returns not supported for that type.
 * @remarks For ISP picture OSD, create the ISP region with IMP_OSD_CreateRgn_ISP and use picture-specific ISP OSD APIs such as IMP_OSD_SetRgnAttr_PicISP.
 *
 * @attention prAttr must be valid. Enable ISP tuning before calling this API.
 */
int IMP_OSD_SetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int bosdshow);

/**
 * @fn int IMP_OSD_GetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int *pbosdshow);
 *
 * Obtain the interface used by the ISP to draw OSD attributes
 *
 * @param[in] sensornum Sensor index in the range [0, 4]
 * @param[out] prAttr ISP-drawn OSD attributes for line/draw, picture, and cover data
 * @param[out] pbosdshow ISP OSD show flag
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remarks Calling this API requires that IMP_ISP_EnableTuning has been invoked.
 * @remarks This API reads and fills the ISP draw, picture, and mask attributes together with the pbosdshow state.
 *
 * @attention prAttr and pbosdshow must be valid output pointers. Enable
 * ISP tuning before calling this API.
 */
int IMP_OSD_GetRgnAttr_ISP(int sensornum,IMPOSDRgnAttr *prAttr,int *pbosdshow);

/**
 * @fn int IMP_OSD_SetGroupCallback(int grpNum, OSD_Frame_CALLBACK callback)
 *
 * Set OSD CallBack,Can be used to get OSD Frame
 *
 * @param[in] grpNum 	OSDGroup
 * @param[in] callback 	CallBack
 *
 * @retval 0 success
 * @retval non-0 failure
 *
 * @remark The callback receives an internal IMPFrameInfo copy owned by OSD, and its width/height/size may already be adjusted to the module's alignment requirements.
 *
 * @attention Call this after IMP_OSD_CreateGroup and before IMP_FrameSource_EnableChn, and do not retain or free the frame pointer after the callback returns.
 * @attention The callback runs synchronously in the OSD data-processing path.
 * Do not block for a long time or call SDK APIs that wait for the same video
 * pipeline to advance. Passing NULL clears the registered callback.
 */
int IMP_OSD_SetGroupCallback(int grpNum, OSD_Frame_CALLBACK callback);



/**
 * @}
 */

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __IMP_OSD_H__ */
