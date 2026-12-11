SET(CMAKE_BUILD_TYPE MinSizeRel CACHE STRING "set build type to MinSizeRel")
SET(CMAKE_SYSTEM_NAME Linux)
SET(CMAKE_C_COMPILER "mips-linux-gnu-gcc")
SET(CMAKE_CXX_COMPILER "mips-linux-gnu-g++")

PROJECT (carrier-server)
CMAKE_MINIMUM_REQUIRED(VERSION 3.0)

OPTION(ONLY_USE_GLIBC "Build glibc targets only" OFF)
OPTION(ONLY_USE_UCLIBC "Build uclibc targets only" OFF)

IF(ONLY_USE_GLIBC AND ONLY_USE_UCLIBC)
	MESSAGE(FATAL_ERROR "ONLY_USE_GLIBC and ONLY_USE_UCLIBC are mutually exclusive")
ENDIF()

IF(ONLY_USE_GLIBC)
	MESSAGE(STATUS "LibC build: glibc only")
ELSEIF(ONLY_USE_UCLIBC)
	MESSAGE(STATUS "LibC build: uclibc only")
ELSE()
	MESSAGE(STATUS "LibC build: glibc then uclibc")
ENDIF()

SET(PROG_NAME carrier-server)

# 原生区分 C/C++ 标准，无需手动加 -std=c99
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(IS_WEBSERVER "open" CACHE STRING "Enable IS_WEBSERVER mode (open/close)")
set(IVS_ALGO_LINK "shared" CACHE STRING "IVS algorithm link mode (static/shared)")
set_property(CACHE IVS_ALGO_LINK PROPERTY STRINGS static shared)

# ---------------------------------------------------------------------------
# Tassadar (released SDK) build variant.
#
# This file is meant for the carrier-server that ships inside a released
# Tassadar SDK. Use it in place of the development CMakeLists.txt, e.g.:
#     cp CMakeLists.txt.Tassadar CMakeLists.txt && cmake ..
#
# It defaults to the release layout, i.e. headers and libraries under
# <TASSADAR_ENV_SDK_DIR>/media/zh/{include,lib}. If TASSADAR_ENV_SDK_DIR is not
# exported it self-locates the enclosing SDK. The source layout is still
# selectable with -DCARRIER_SDK_LAYOUT=source.
#
# The development CMakeLists.txt keeps its own "source" default; keep this file
# self-contained so the two trees never depend on each other.
# ---------------------------------------------------------------------------
set(CARRIER_SDK_LAYOUT "release" CACHE STRING "SDK layout used for build (release/source)")
set_property(CACHE CARRIER_SDK_LAYOUT PROPERTY STRINGS release source)
set(CARRIER_SOURCE_SDK_DIR "" CACHE PATH
	"Source-generated SDK root; empty uses ISVP_ENV_RELEASE_DIR_SDK")
set(CARRIER_RELEASE_SDK_DIR "" CACHE PATH
	"Tassadar SDK root; empty uses TASSADAR_ENV_SDK_DIR")

option(CARRIER_ENABLE_CLI "Enable the interactive stdin command console" ON)
# Compile the software JPEG snapshot backend. It does not create or bind an
# encoder channel at startup; the CLI `snap` command is the explicit opt-in
# path and invokes IMP_Encoder_InputJpege for one frame.
option(CARRIER_ENABLE_JPEG "Enable the CLI JPEG snapshot backend" OFF)
option(CARRIER_ENABLE_WEB_DEBUG_TOOLS "Enable IMPDBG and LOGCAT Web tools" ON)
option(CARRIER_ENABLE_FRAME_INJECT_YUV "Re-inject one selected sensor main channel before encoding" OFF)
set(CARRIER_FRAME_INJECT_SOURCE_CHANNEL "0" CACHE STRING
	"Main FrameSource/encoder channel used by Inject (0, 3, 6, or 9)")
set_property(CACHE CARRIER_FRAME_INJECT_SOURCE_CHANNEL PROPERTY STRINGS 0 3 6 9)
set(CARRIER_FRAME_INJECT_SAVE_DIR "/tmp" CACHE STRING "Directory for injected NV12 snapshots")
option(CARRIER_ENABLE_SECOND_STREAM "Enable the secondary output of every sensor" ON)
option(CARRIER_ENABLE_THIRD_STREAM "Enable third FrameSource-only output of every sensor (nrVBs=1, no Encoder/OSD)" ON)

if(NOT DEFINED IS_IVS)
    set(IS_IVS "close" CACHE STRING "Enable IVS mode (open/close)")
endif()

if(NOT (${IS_IVS} STREQUAL "open" OR ${IS_IVS} STREQUAL "close"))
	message(FATAL_ERROR "Invalid value for IS_IVS: ${IS_IVS}. Must be 'open' or 'close'.")
endif()

if(NOT (${IVS_ALGO_LINK} STREQUAL "static" OR ${IVS_ALGO_LINK} STREQUAL "shared"))
	message(FATAL_ERROR "Invalid value for IVS_ALGO_LINK: ${IVS_ALGO_LINK}. Must be 'static' or 'shared'.")
endif()

if(${IS_IVS} STREQUAL "open")
	set(IS_IVS "open" CACHE STRING "Enable IVS functionality (open/close)")
else()
	set(IS_IVS "close" CACHE STRING "Enable IVS functionality (open/close)")
endif()

if(NOT DEFINED IS_MERT)
	set(IS_MERT "close" CACHE STRING "Enable MERT audio mode (open/close)")
endif()

if(NOT (${IS_MERT} STREQUAL "open" OR ${IS_MERT} STREQUAL "close"))
	message(FATAL_ERROR "Invalid value for IS_MERT: ${IS_MERT}. Must be 'open' or 'close'.")
endif()

if(${IS_MERT} STREQUAL "open")
	set(IS_MERT "open" CACHE STRING "Enable MERT audio mode (open/close)")
else()
	set(IS_MERT "close" CACHE STRING "Enable MERT audio mode (open/close)")
endif()

message(STATUS "IVS functionality status: ${IS_IVS}")
message(STATUS "IVS algorithm link mode: ${IVS_ALGO_LINK}")
message(STATUS "MERT functionality status: ${IS_MERT}")
message(STATUS "webserver functionality status: ${IS_WEBSERVER}")

# The chip package is only needed when an algorithm feature is enabled.
if(IS_IVS STREQUAL "open" OR IS_MERT STREQUAL "open")
	# Keep DISVP_PROJECT as a compatibility alias for older build commands.
	if(NOT DEFINED ISVP_PROJECT AND DEFINED DISVP_PROJECT)
		set(ISVP_PROJECT "${DISVP_PROJECT}")
	endif()
	if(NOT DEFINED ISVP_PROJECT OR "${ISVP_PROJECT}" STREQUAL "")
		message(FATAL_ERROR "ISVP_PROJECT is required when IS_IVS or IS_MERT is open (PRJ007, PRJ008, or PRJ009)")
	endif()
	string(TOUPPER "${ISVP_PROJECT}" ISVP_PROJECT)
	set(ISVP_PROJECT "${ISVP_PROJECT}" CACHE STRING "ISVP project/chip package" FORCE)

	if(ISVP_PROJECT STREQUAL "PRJ009")
		set(IVS_PLATFORM_ROOT "${PROJECT_SOURCE_DIR}/ivs/T32Pro")
		set(IVS_ALGORITHM_ROOT "${IVS_PLATFORM_ROOT}/multiobjectDet/5.4.0")
	elseif(ISVP_PROJECT STREQUAL "PRJ007")
		set(IVS_PLATFORM_ROOT "${PROJECT_SOURCE_DIR}/ivs/T32")
		set(IVS_ALGORITHM_ROOT "${IVS_PLATFORM_ROOT}/multiobjectDet/5.4.0")
	elseif(ISVP_PROJECT STREQUAL "PRJ008")
		set(IVS_PLATFORM_ROOT "${PROJECT_SOURCE_DIR}/ivs/T33")
		set(IVS_ALGORITHM_ROOT "${IVS_PLATFORM_ROOT}/multiobjectDet/5.4.0")
	else()
		message(FATAL_ERROR "Unsupported ISVP_PROJECT: ${ISVP_PROJECT}")
	endif()

	# Derive these paths on every configure so a reused build directory cannot
	# retain paths selected for another chip.
	set(MERT_ROOT "${IVS_PLATFORM_ROOT}/mert")
	message(STATUS "ISVP project: ${ISVP_PROJECT}")

	if(IS_IVS STREQUAL "open")
		message(STATUS "IVS algorithm root: ${IVS_ALGORITHM_ROOT}")
		if(NOT EXISTS "${IVS_ALGORITHM_ROOT}")
			message(FATAL_ERROR "IVS package not found for ${ISVP_PROJECT}: ${IVS_ALGORITHM_ROOT}")
		endif()
	endif()
	if(IS_MERT STREQUAL "open")
		message(STATUS "MERT root: ${MERT_ROOT}")
		if(NOT EXISTS "${MERT_ROOT}")
			message(FATAL_ERROR "MERT package not found for ${ISVP_PROJECT}: ${MERT_ROOT}. Please place the package there before building with IS_MERT=open.")
		endif()
	endif()
endif()

# 拆分 C/C++ 编译标志，避免全局传递
SET(CMAKE_C_FLAGS "-O2 -Wall -march=mips32r2 -Wno-unused-variable -ffunction-sections -fdata-sections")
SET(CMAKE_CXX_FLAGS "-O2 -Wall -march=mips32r2 -Wno-unused-variable -ffunction-sections -fdata-sections")

SET(SDK_VERSION $ENV{ISVP_SDK_VERSION})

EXEC_PROGRAM(git ARGS "log --format=%h-%ad, -n 1" OUTPUT_VARIABLE CMD_OUT RETURN_VALUE CMD_RET)
IF(CMD_RET)
	SET(CARRIER_GIT_VERSION "null")
ELSE()
	SET(CARRIER_GIT_VERSION ${CMD_OUT})
ENDIF()

MESSAGE(${CARRIER_GIT_VERSION})

EXEC_PROGRAM(${CMAKE_C_COMPILER} ARGS "-v 2>&1 | sed -n '/gcc version/p'" OUTPUT_VARIABLE CMD_OUT RETURN_VALUE CMD_RET)
IF(CMD_RET)
	SET(GCC_VERSION "null")
ELSE()
	SET(GCC_VERSION ${CMD_OUT})
ENDIF()
MESSAGE(STATUS ${GCC_VERSION})

IF(${GCC_VERSION} STREQUAL "gcc version 4.7.2 (Ingenic r2.4.2 gcc add npu uclibc sub rpc sub locale 2024.11-08)")
	SET(EXT_LIB_DIR "4.7.2")
ELSEIF(${GCC_VERSION} STREQUAL "gcc version 5.4.0 (Ingenic r3.3.7.mxu2.cve2-gcc540 2025.07-04)")
	SET(EXT_LIB_DIR "5.4.0_mxu2_cve2")
ELSEIF(${GCC_VERSION} STREQUAL "gcc version 4.7.2 (Ingenic r2.4.2.mxu2.cve2 2025.07-17)")
	SET(EXT_LIB_DIR "4.7.2_mxu2_cve2")
ELSEIF(${GCC_VERSION} STREQUAL "gcc version 11.5.0 (Ingenic Linux-Release6.0.11-Default_xburst1_mxu2_uclibc_ng1.0.50 2026.05-21 03:56:36)")
	SET(EXT_LIB_DIR "11.5.0")
ELSE()
	MESSAGE(FATAL_ERROR "do not support this gcc version: " ${GCC_VERSION})
		SET(EXT_LIB_DIR "null")
ENDIF()

# Live555 is kept as a source package for upgrades, but carrier-server links
# the checked-in prebuilt archives.  Do not add the Live555 source directories
# to this target: rebuilding them on every carrier-server build is unnecessary.
SET(LIVE555_PREBUILT_ROOT "${PROJECT_SOURCE_DIR}/rtsp/live555/prebuilt/${EXT_LIB_DIR}")
SET(LIVE555_INCLUDE_ROOT "${LIVE555_PREBUILT_ROOT}/include")

ADD_DEFINITIONS(-DCONFIG_SDK_VERSION="${SDK_VERSION}")
ADD_DEFINITIONS(-DCONFIG_CARRIER_GIT_VERSION="${CARRIER_GIT_VERSION}")
ADD_DEFINITIONS(-DISVP_SOC_TYPE="$ENV{ISVP_SOC_TYPE}")
# Define one algorithm frame grab mode.
ADD_DEFINITIONS(-DPERSONVEH_GETFRAME_SNAP)
#ADD_DEFINITIONS(-DPERSONVEH_GETFRAME_COPY)
#ADD_DEFINITIONS(-DPERSONVEH_GETFRAME_NOCOPY)

# 定义源文件列表
SET(BASE_SRCS
	video/src/RTSPServer.cpp
	video/src/EncoderFdDispatcher.cpp
	video/src/H264VideoServerMediaSubsession.cpp
	video/src/H264VideoStreamSource.cpp
	video/src/H265VideoServerMediaSubsession.cpp
	video/src/H265VideoStreamSource.cpp
	video/src/VideoInput.cpp
	video/src/OSDStringShow.cpp
	conf/src/Options.cpp
	audio/src/AudioInput.cpp
	audio/src/AudioRTPCommon.cpp
	audio/src/AudioServerMediaSubsession.cpp
	audio/src/AudioStreamSource.cpp
)

if(CARRIER_ENABLE_CLI)
	ADD_DEFINITIONS(-DCARRIER_ENABLE_CLI)
endif()

if(CARRIER_ENABLE_JPEG)
	ADD_DEFINITIONS(-DCARRIER_ENABLE_JPEG)
endif()

if(CARRIER_ENABLE_WEB_DEBUG_TOOLS)
	ADD_DEFINITIONS(-DCARRIER_ENABLE_WEB_DEBUG_TOOLS)
endif()

if(CARRIER_ENABLE_FRAME_INJECT_YUV)
	if(NOT CARRIER_FRAME_INJECT_SOURCE_CHANNEL MATCHES "^(0|3|6|9)$")
		message(FATAL_ERROR
			"CARRIER_FRAME_INJECT_SOURCE_CHANNEL must be one of 0, 3, 6, or 9")
	endif()
	ADD_DEFINITIONS(-DCARRIER_ENABLE_FRAME_INJECT_YUV)
	ADD_DEFINITIONS(-DCARRIER_FRAME_INJECT_SOURCE_CHANNEL=${CARRIER_FRAME_INJECT_SOURCE_CHANNEL})
	ADD_DEFINITIONS(-DCARRIER_FRAME_INJECT_SAVE_DIR="${CARRIER_FRAME_INJECT_SAVE_DIR}")
	message(STATUS "Frame Inject source/encoder channel: ${CARRIER_FRAME_INJECT_SOURCE_CHANNEL}")
endif()

if(CARRIER_ENABLE_SECOND_STREAM)
	ADD_DEFINITIONS(-DSEC_STREAM)
endif()

if(CARRIER_ENABLE_THIRD_STREAM)
	ADD_DEFINITIONS(-DTHR_STREAM)
endif()

IF(${IS_WEBSERVER} STREQUAL open)
	ADD_DEFINITIONS(-DWEB_SERVER)
	# 追加 webserver 相关 C 文件
	LIST(APPEND BASE_SRCS
		webserver/server.c
		webserver/mongoose.c
	)
	# 关键：强制 mongoose.c/server.c 用 C 编译器编译
	set_source_files_properties(
		webserver/mongoose.c
		webserver/server.c
		PROPERTIES LANGUAGE C
	)
ELSE()
	SET(SRCS ${BASE_SRCS})
ENDIF()

string(TOLOWER "${CARRIER_SDK_LAYOUT}" CARRIER_SDK_LAYOUT)
set(CARRIER_SDK_LAYOUT "${CARRIER_SDK_LAYOUT}" CACHE STRING
	"SDK layout used for build (release/source)" FORCE)
if(CARRIER_SDK_LAYOUT STREQUAL "source")
	if(NOT "${CARRIER_SOURCE_SDK_DIR}" STREQUAL "")
		set(SDK_ROOT_DIR "${CARRIER_SOURCE_SDK_DIR}")
	else()
		set(SDK_ROOT_DIR "$ENV{ISVP_ENV_RELEASE_DIR_SDK}")
	endif()
	if("${SDK_ROOT_DIR}" STREQUAL "")
		message(FATAL_ERROR
			"Source SDK root is empty; set ISVP_ENV_RELEASE_DIR_SDK or CARRIER_SOURCE_SDK_DIR")
	endif()
	get_filename_component(SDK_ROOT_DIR "${SDK_ROOT_DIR}" ABSOLUTE)
	set(SDK_INC_DIR "${SDK_ROOT_DIR}/include")
	ADD_DEFINITIONS(-DCARRIER_SDK_FROM_SOURCE)
elseif(CARRIER_SDK_LAYOUT STREQUAL "release")
	set(TASSADAR_SDK_ROOT "")
	if(NOT "${CARRIER_RELEASE_SDK_DIR}" STREQUAL "")
		set(TASSADAR_SDK_ROOT "${CARRIER_RELEASE_SDK_DIR}")
	elseif(NOT "$ENV{TASSADAR_ENV_SDK_DIR}" STREQUAL "")
		set(TASSADAR_SDK_ROOT "$ENV{TASSADAR_ENV_SDK_DIR}")
	else()
		# self-locating: <SDK>/resource/application/carrier-server/carrier-server
		get_filename_component(_carrier_self_sdk
			"${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
		if(EXISTS "${_carrier_self_sdk}/media/zh/include/imp/imp_system.h")
			set(TASSADAR_SDK_ROOT "${_carrier_self_sdk}")
		endif()
	endif()
	if("${TASSADAR_SDK_ROOT}" STREQUAL "")
		message(FATAL_ERROR
			"Tassadar SDK root is empty; set TASSADAR_ENV_SDK_DIR or CARRIER_RELEASE_SDK_DIR")
	endif()
	get_filename_component(TASSADAR_SDK_ROOT "${TASSADAR_SDK_ROOT}" ABSOLUTE)
	set(SDK_ROOT_DIR "${TASSADAR_SDK_ROOT}/media/zh")
	set(SDK_INC_DIR "${SDK_ROOT_DIR}/include")
	ADD_DEFINITIONS(-DCARRIER_SDK_FROM_RELEASE)
else()
	message(FATAL_ERROR
		"Invalid CARRIER_SDK_LAYOUT: ${CARRIER_SDK_LAYOUT}. Must be 'source' or 'release'.")
endif()

if(NOT EXISTS "${SDK_INC_DIR}/imp/imp_system.h")
	message(FATAL_ERROR
		"SDK headers not found for ${CARRIER_SDK_LAYOUT} layout: ${SDK_INC_DIR}")
endif()
message(STATUS "SDK layout: ${CARRIER_SDK_LAYOUT}")
message(STATUS "SDK root: ${SDK_ROOT_DIR}")
message(STATUS "SDK include: ${SDK_INC_DIR}")

IF(NOT EXISTS "${LIVE555_PREBUILT_ROOT}")
	MESSAGE(FATAL_ERROR "Prebuilt Live555 package not found: ${LIVE555_PREBUILT_ROOT}")
ENDIF()
INCLUDE_DIRECTORIES(${LIVE555_INCLUDE_ROOT}/BasicUsageEnvironment)
INCLUDE_DIRECTORIES(${LIVE555_INCLUDE_ROOT}/UsageEnvironment)
INCLUDE_DIRECTORIES(${LIVE555_INCLUDE_ROOT}/groupsock)
INCLUDE_DIRECTORIES(${LIVE555_INCLUDE_ROOT}/liveMedia)
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/conf/inc/)
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/video/inc/)
INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR}/audio/inc/)
INCLUDE_DIRECTORIES(${SDK_INC_DIR})
IF(${IS_IVS} STREQUAL open)
	ADD_DEFINITIONS(-DPERSONVEH)
	INCLUDE_DIRECTORIES(${IVS_ALGORITHM_ROOT}/MXU/include)
	INCLUDE_DIRECTORIES(${IVS_ALGORITHM_ROOT}/IVS/include)
ELSE()
	message(STATUS "Not Including IVS modules...")
ENDIF()

IF(${IS_MERT} STREQUAL open)
	ADD_DEFINITIONS(-DENABLE_MERT_AEC)
	INCLUDE_DIRECTORIES(${MERT_ROOT}/include)
ELSE()
	message(STATUS "Not Including MERT audio modules...")
ENDIF()

MACRO(DEFPROG LIBTYPE)
	MESSAGE(STATUS "Build: ${LIBTYPE}")

	SET(SDK_LIB_DIR "${SDK_ROOT_DIR}/lib/${LIBTYPE}")
	FOREACH(SDK_LIB imp sysutils alog)
		IF(NOT EXISTS "${SDK_LIB_DIR}/lib${SDK_LIB}.a")
			MESSAGE(FATAL_ERROR
				"SDK archive not found for ${CARRIER_SDK_LAYOUT}/${LIBTYPE}: ${SDK_LIB_DIR}/lib${SDK_LIB}.a")
		ENDIF()
	ENDFOREACH()
	MESSAGE(STATUS "SDK ${LIBTYPE} libraries: ${SDK_LIB_DIR}")
	ADD_EXECUTABLE(${PROG_NAME}-${LIBTYPE}-static ${BASE_SRCS})

	# 按语言区分编译标志（核心修复：C 加 -std=c99，C++ 不加）
	if(${LIBTYPE} STREQUAL glibc)
		target_compile_options(${PROG_NAME}-${LIBTYPE}-static
			PRIVATE
			$<$<COMPILE_LANGUAGE:C>:-std=c99>  # 仅 C 文件加 C99
			$<$<COMPILE_LANGUAGE:CXX>:-std=c++11> # C++ 文件加 C++11
		)
	else()
		target_compile_options(${PROG_NAME}-${LIBTYPE}-static
			PRIVATE
			$<$<COMPILE_LANGUAGE:C>:-muclibc -std=c99>	# 仅 C 文件加 muclibc + C99
			$<$<COMPILE_LANGUAGE:CXX>:-muclibc -std=c++11> # C++ 文件加 muclibc + C++11
		)
	endif()

	ADD_CUSTOM_COMMAND(TARGET ${PROG_NAME}-${LIBTYPE}-static POST_BUILD
			COMMAND ${CMAKE_STRIP} ${PROJECT_BINARY_DIR}/bin/${LIBTYPE}/${PROG_NAME}
	)

	set(MERT_AUDIO_LIBS "")
	set(MERT_URANUS_LIBS "")
	SET(LIVE555_LIB_ROOT "${LIVE555_PREBUILT_ROOT}/lib/${LIBTYPE}")
	FOREACH(LIVE555_LIB BasicUsageEnvironment UsageEnvironment groupsock liveMedia)
		IF(NOT EXISTS "${LIVE555_LIB_ROOT}/lib${LIVE555_LIB}.a")
			MESSAGE(FATAL_ERROR "Prebuilt Live555 archive not found: ${LIVE555_LIB_ROOT}/lib${LIVE555_LIB}.a")
		ENDIF()
	ENDFOREACH()
	IF(${IS_MERT} STREQUAL open)
		set(MERT_AUDIO_LIBS ${MERT_ROOT}/lib/${LIBTYPE}/libmert.so)
		# libmert.so intentionally leaves Uranus symbols unresolved.  When IVS is
		# disabled, link the matching runtime bundled with the MERT package.
		IF(${IS_IVS} STREQUAL close)
			set(MERT_URANUS_LIBS
				${MERT_ROOT}/lib/${LIBTYPE}/liburanus_core.so
				${MERT_ROOT}/lib/${LIBTYPE}/liburanus_extend.so
				${MERT_ROOT}/lib/${LIBTYPE}/liburanus_tensor.so
				${MERT_ROOT}/lib/${LIBTYPE}/libaie.so
			)
		ENDIF()
	ENDIF()

	IF(${IS_IVS} STREQUAL open)
		SET(IVS_LIB_DIR ${IVS_ALGORITHM_ROOT}/IVS/lib/${LIBTYPE})
		SET(MXU_LIB_DIR ${IVS_ALGORITHM_ROOT}/MXU/lib/${LIBTYPE})
		IF(${IVS_ALGO_LINK} STREQUAL static)
			SET(IVS_ALGO_LIBS
				${IVS_LIB_DIR}/libmultiobjectDet_inf.a
				-Wl,-whole-archive
				${IVS_LIB_DIR}/liburanus_tensor.a
				${IVS_LIB_DIR}/liburanus_core.a
				-Wl,-no-whole-archive
				-Wl,-export-dynamic
				${IVS_LIB_DIR}/liburanus_extend.a
				${IVS_LIB_DIR}/libaie.a
				${MXU_LIB_DIR}/libmxu_merge.a
				${MXU_LIB_DIR}/libmxu_video.a
				${MXU_LIB_DIR}/libmxu_imgproc.a
				${MXU_LIB_DIR}/libmxu_core.a
			)
		ELSE()
			SET(IVS_ALGO_LIBS
				${IVS_LIB_DIR}/libaie.so
				${IVS_LIB_DIR}/libmultiobjectDet_inf.so
				${IVS_LIB_DIR}/liburanus_core.so
				${IVS_LIB_DIR}/liburanus_extend.so
				${IVS_LIB_DIR}/liburanus_tensor.so
				${MXU_LIB_DIR}/libmxu_core.so
				${MXU_LIB_DIR}/libmxu_imgproc.so
				${MXU_LIB_DIR}/libmxu_merge.so
				${MXU_LIB_DIR}/libmxu_video.so
			)
		ENDIF()

		TARGET_LINK_LIBRARIES(${PROG_NAME}-${LIBTYPE}-static
			-Wl,--start-group
			${SDK_LIB_DIR}/libimp.a
			${SDK_LIB_DIR}/libsysutils.a
			${SDK_LIB_DIR}/libalog.a
			${MERT_AUDIO_LIBS}
			${MERT_URANUS_LIBS}
			${LIVE555_LIB_ROOT}/libliveMedia.a
			${LIVE555_LIB_ROOT}/libBasicUsageEnvironment.a
			${LIVE555_LIB_ROOT}/libUsageEnvironment.a
			${LIVE555_LIB_ROOT}/libgroupsock.a
			${IVS_ALGO_LIBS}
			-Wl,--end-group
			pthread rt dl
		)
	ELSE()
		TARGET_LINK_LIBRARIES(${PROG_NAME}-${LIBTYPE}-static
				${SDK_LIB_DIR}/libimp.a
				${SDK_LIB_DIR}/libsysutils.a
				${SDK_LIB_DIR}/libalog.a
				${MERT_AUDIO_LIBS}
				${MERT_URANUS_LIBS}
				${LIVE555_LIB_ROOT}/libliveMedia.a
				${LIVE555_LIB_ROOT}/libBasicUsageEnvironment.a
				${LIVE555_LIB_ROOT}/libUsageEnvironment.a
				${LIVE555_LIB_ROOT}/libgroupsock.a
				pthread rt dl
		)
	ENDIF()

	# 修改：移除 COMPILE_FLAGS，改用 target_compile_options 区分语言
	IF(${LIBTYPE} STREQUAL glibc)
		SET_TARGET_PROPERTIES(${PROG_NAME}-${LIBTYPE}-static PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin/${LIBTYPE}
			OUTPUT_NAME "${PROG_NAME}"
			LINK_FLAGS "-Wl,-gc-sections"
		)
	ELSE()
		SET_TARGET_PROPERTIES(${PROG_NAME}-${LIBTYPE}-static PROPERTIES
			RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin/${LIBTYPE}
				OUTPUT_NAME "${PROG_NAME}"
				LINK_FLAGS "-muclibc -Wl,-gc-sections"
		)
	ENDIF()
ENDMACRO()

IF(NOT ONLY_USE_UCLIBC)
	DEFPROG(glibc)
ENDIF()

IF(NOT ONLY_USE_GLIBC)
	DEFPROG(uclibc)
ENDIF()
