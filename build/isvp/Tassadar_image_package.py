#!/usr/bin/env python3
from asyncio.base_subprocess import WriteSubprocessPipeProto
import os
import sys
import subprocess
import shutil
import json
import time
import re
from datetime import datetime


logred = lambda s: print("\033[91m%s\033[0m" % s)
logblue = lambda s: print("\033[94m%s\033[0m" % s)
loggreen = lambda s: print("\033[92m%s\033[0m" % s)

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
SUPPORTED_PROJECTS = {"PRJ007", "PRJ008", "PRJ009"}


def resolve_board_root():
	"""Return the released SDK board directory used as the build root."""
	candidates = [
		os.getcwd(),
		os.path.abspath(os.path.join(SCRIPT_DIR, "..", "..")),
	]
	for candidate in candidates:
		if os.path.isfile(os.path.join(candidate, "build", "Tassadar_env_setup.sh")):
			return candidate
	logred("Please run Tassadar_image_package.py from the SDK board directory")
	sys.exit(1)


def normalize_config(config):
	"""Validate project-specific inputs and derive the matching output directory."""
	config = config.copy()
	project = str(config.get("project", "")).upper()
	if project not in SUPPORTED_PROJECTS:
		logred(f"Unsupported project: {project or '<empty>'}; expected PRJ007/PRJ008/PRJ009")
		sys.exit(1)
	config["project"] = project

	kernel_config = str(config.get("kernel_config", ""))
	if not kernel_config.startswith(f"{project}_"):
		logred(
			f"kernel_config '{kernel_config}' does not match project '{project}'"
		)
		sys.exit(1)

	default_output = "_release/image_PRJ009"
	if not config.get("output_dir") or config["output_dir"] == default_output:
		config["output_dir"] = f"_release/image_{project}"
	return config

def run_interactive_shell_script(script_path, interactions):
	"""执行带多次交互的shell脚本"""
	process = subprocess.Popen(
		['bash', script_path],	# 使用bash执行脚本
		stdin=subprocess.PIPE,	# 输入管道
		stdout=subprocess.PIPE, # 输出管道
		stderr=subprocess.PIPE, # 错误管道
		text=True,				# 文本模式，自动处理编码
		bufsize=1,				# 行缓冲，实时读取输出
		universal_newlines=True # 与text=True等效，兼容旧版本
	)
	output_buffer = ""
	try:
		for prompt, input_data in interactions:
			while True:
				line = process.stdout.readline()
				if not line:
					error = process.stderr.read()
					raise RuntimeError(
						f"Not found message: '{prompt}'\n"
						f"script stderr: {error}"
					)

				output_buffer += line
				print(f"output: {line.strip()}")
				if prompt in line:
					time.sleep(1)
					break

			process.stdin.write(input_data + "\n")
			process.stdin.flush()
			print(f"send stdin: {input_data}")

		remaining_output = process.stdout.read()
		if remaining_output:
			print(f"script output:\n{remaining_output}")

		return_code = process.wait()
		return return_code, remaining_output

	except Exception as e:
		print(f"stderr: {str(e)}", file=sys.stderr)
		return 1
	finally:
		process.stdin.close()
		process.stdout.close()
		process.stderr.close()


def extract_7z_files(source_dir):
	if not os.path.exists(source_dir):
		logred(f"Error: Directory {source_dir} does not exist")
		sys.exit(1)

	for file in os.listdir(source_dir):
		if file.endswith(".7z"):
			file_path = os.path.join(source_dir, file)
			extract_dir = os.path.splitext(file_path)[0]

			if os.path.exists(extract_dir) and os.path.isdir(extract_dir):
				logblue(f"SDK directory already exists, skipping extraction: {file} (Directory: {extract_dir})")
				continue

			logblue(f"Start exception: {file_path}...")
			try:
				subprocess.run(
					["7z", "x", file_path, "-o" + source_dir, "-y"],
					check=True,
					stdout=subprocess.PIPE,
					stderr=subprocess.PIPE,
					text=True
				)
				logblue(f"Exception sucess: {file}")
			except subprocess.CalledProcessError as e:
				logred(f"Exception {file} failed: {e.stderr}")
				sys.exit(1)

def env(config):
	board_root = resolve_board_root()
	sdk_7z_path = os.path.join(board_root, "Ingenic-SDK.7z")
	sdk_parent_dir = board_root
	sdk_target_dir = os.path.join(sdk_parent_dir, "Ingenic-SDK")

	if os.path.exists(sdk_7z_path):
		if os.path.exists(sdk_target_dir) and os.path.isdir(sdk_target_dir):
			logblue(f"SDK directory already exists, skipping extraction: {sdk_target_dir}")
		else:
			logblue(f"Start extracting the SDK file: {sdk_7z_path}")
			try:
				subprocess.run(
					["7z", "x", sdk_7z_path, f"-o{sdk_parent_dir}", "-y"],
					check=True,
					stdout=subprocess.PIPE,
					stderr=subprocess.PIPE,
					text=True
				)
				loggreen("Ingenic-SDK.7z extraction success")
			except subprocess.CalledProcessError as e:
				logred(f"Ingenic-SDK.7z extraction failed: {e.stderr}")
				sys.exit(1)
	else:
		logred(f"Not found Ingenic-SDK.7z: {sdk_7z_path}")
		sys.exit(1)

	if "TASSADAR_ENV_OPENSOURCE_DIR" in os.environ:
		logblue("Extracting 7z files in TASSADAR_ENV_OPENSOURCE_DIR...")
		extract_7z_files(os.environ["TASSADAR_ENV_OPENSOURCE_DIR"])
	else:
		logred("Not found TASSADAR_ENV_OPENSOURCE_DIR")
		sys.exit(1)

	if "TASSADAR_ENV_TOOLCHAIN_DIR" in os.environ:
		logblue("Extracting 7z files in TASSADAR_ENV_TOOLCHAIN_DIR...")
		extract_7z_files(os.environ["TASSADAR_ENV_TOOLCHAIN_DIR"])
	else:
		logred("Not found  TASSADAR_ENV_OPENSOURCE_DIR")
		sys.exit(1)

	interactions = [
		("SDK types", "2"),
		("Supproted Linux version", "2"),
		("Supproted U-Boot version", "1")
	]
	if config["kernel_version"] == "4.4":
		interactions[1] = ("Supproted Linux version", "1")
	elif config["kernel_version"] == "3.10":
		interactions[1] = ("Supproted Linux version", "2")
	elif config["kernel_version"] == "5.15":
		interactions[1] = ("Supproted Linux version", "3")
	else:
		logred(f" Do not support kernel version {config['kernel_version']}")
		sys.exit(1)

	if config["uboot_version"] == "2013.07":
		interactions[2] = ("Supproted U-Boot version", "1")
	elif config["uboot_version"] == "2022.10":
		interactions[2] = ("Supproted U-Boot version", "2")
	else:
		logred(f" Do not support U-Boot version {config['uboot_version']}")
		sys.exit(1)

	return_code, remaining_output = run_interactive_shell_script(
		os.path.join(board_root, "build", "Tassadar_env_setup.sh"), interactions
	)
	print(remaining_output)
	env_pattern = re.compile(r'.*((?:ISVP|TASSADAR)[A-Za-z0-9_]*)=(.*)$')
	print("parse env:")
	for line in remaining_output.splitlines():
		line = line.strip()
		match = env_pattern.match(line)
		if match:
			key, value = match.groups()
			print(f"Set: {key} = {value}")
			os.environ[key] = value

def set_toolchain(toolchain_path, ver):
	"""Set up gcc540 toolchain"""
	os.environ["PATH"] = toolchain_path + ":" + os.environ["PATH"]
	try:
		result = subprocess.run(["mips-linux-gnu-gcc", "-v"], capture_output=True, text=True)
		gcc_version = result.stderr.split('\n')[-2].strip()
		want_version = ver
		if gcc_version != want_version:
			logred("toolchain error")
			logred(f"want: {want_version}")
			logred(f"real: {gcc_version}")
			sys.exit(1)
	except Exception as e:
		logred("Failed to check GCC version:", e)
		sys.exit(1)

def _c_string(value):
	return json.dumps(value, ensure_ascii=False)

def update_custom_cmdline(config):
	"""Apply a full custom kernel cmdline to the Tassadar U-Boot build output."""
	custom_cmdline = config.get("custom_cmdline", "")
	if not custom_cmdline:
		logblue("custom_cmdline is empty, skip updating U-Boot cmdline")
		return

	uboot_dir = os.environ.get("TASSADAR_ENV_UBOOT_DIR", "")
	if not uboot_dir:
		logred("Error: TASSADAR_ENV_UBOOT_DIR not set")
		sys.exit(1)

	uboot_version = config.get("uboot_version", "2013.07")
	if uboot_version == "2013.07":
		prj_h_path = os.path.join(uboot_dir, "include/configs/PRJ.h")
		if not os.path.exists(prj_h_path):
			logred(f"Error: PRJ.h not found at {prj_h_path}")
			sys.exit(1)

		with open(prj_h_path, "r") as f:
			content = f.read()
		pattern = r'^#define\s+CONFIG_BOOTARGS\s+.*$'
		replacement = f"#define CONFIG_BOOTARGS {_c_string(custom_cmdline)}"
		new_content, count = re.subn(pattern, replacement, content, count=1, flags=re.MULTILINE)
		if count != 1:
			logred("Error: Could not find CONFIG_BOOTARGS in PRJ.h")
			sys.exit(1)
		with open(prj_h_path, "w") as f:
			f.write(new_content)
		loggreen("Updated CONFIG_BOOTARGS in PRJ.h from custom_cmdline")
	elif uboot_version == "2022.10":
		config_path = os.path.join(uboot_dir, ".config")
		if not os.path.exists(config_path):
			logred(f"Error: .config file not found at {config_path}")
			logred("Please run 'make defconfig' first to generate .config")
			sys.exit(1)

		with open(config_path, "r") as f:
			content = f.read()
		replacement = f"CONFIG_BOOTARGS={_c_string(custom_cmdline)}"
		if re.search(r'^CONFIG_BOOTARGS=.*$', content, re.MULTILINE):
			new_content = re.sub(r'^CONFIG_BOOTARGS=.*$', replacement, content, count=1, flags=re.MULTILINE)
		else:
			new_content = content.rstrip() + f"\n{replacement}\n"
		with open(config_path, "w") as f:
			f.write(new_content)
		loggreen("Updated CONFIG_BOOTARGS in .config from custom_cmdline")
	else:
		logred(f"Error: Unsupported U-Boot version: {uboot_version}")
		sys.exit(1)

def make_uboot(config, log):
	"""Build uboot"""
	logblue("make uboot")
	uboot_version = config.get("uboot_version", "2013.07")
	logblue(f"make uboot (version: {config.get('uboot_version', '2013.07')})")
	custom_cmdline = config.get("custom_cmdline", "")
	backup_content = None
	backup_file = None
	try:
		path = os.environ["TASSADAR_ENV_UBOOT_DIR"]
		logblue(f"Running defconfig: {path}")

		if custom_cmdline and uboot_version == "2013.07":
			backup_file = os.path.join(path, "include/configs/PRJ.h")
			try:
				with open(backup_file, "r") as f:
					backup_content = f.read()
			except Exception as e:
				logred(f"Error: Failed to backup PRJ.h: {e}")
				sys.exit(1)

		os.chdir(path)
		flash_type = str(config.get("flash_type", "nor")).lower()
		if flash_type not in ("nor", "nand"):
			logred(f"Error: unsupported flash_type '{flash_type}', expected nor/nand")
			sys.exit(1)
		boot_medium = "sfcnand" if flash_type == "nand" else "sfcnor"
		if uboot_version == "2013.07":
			# 2013.07 版本编译流程
			subprocess.run(["make", "distclean"], check=True)
			if custom_cmdline:
				update_custom_cmdline(config)
			target = f"{config['project']}_{config['chip_version']}_{boot_medium}"
			subprocess.run(["make", target, "-j8"], check=True)

		elif uboot_version == "2022.10":
			# 2022.10 版本编译流程
			project = config["project"].upper()
			chip_version = config["chip_version"]
			if flash_type == "nand":
				logred("Error: U-Boot 2022.10 does not support NAND (no sfcnand defconfig)")
				sys.exit(1)

			subprocess.run(["make", "distclean"], check=True)
			# 1. 先执行 defconfig
			defconfig_name = f"{project}_{chip_version}_goat_sfcnor_defconfig"
			logblue(f"Running defconfig: {defconfig_name}")
			subprocess.run(["make", defconfig_name], check=True)

			# 2. 更新 cmdline（Tassadar 不额外重跑 distclean，避免擦掉 .config 修改）
			if custom_cmdline:
				update_custom_cmdline(config)

			# 3. 编译
			subprocess.run(["make", "-j4"], check=True)
		else:
			logred(f"Error: Unsupported U-Boot version: {uboot_version}")
			sys.exit(1)

		# 检查生成的二进制文件
		file = os.path.join(path, "u-boot-with-spl.bin")
		if not os.path.exists(file):
			print(f"u-boot-with-spl.bin not found in {path}")
			sys.exit(1)

		return file

	except subprocess.CalledProcessError as e:
		print(f"Error making uboot: {e}")
		sys.exit(1)
	finally:
		if backup_content is not None and backup_file is not None:
			try:
				with open(backup_file, "w") as f:
					f.write(backup_content)
				logblue("Restored PRJ.h after u-boot build")
			except Exception as e:
				logred(f"Error: Failed to restore PRJ.h: {e}")

def make_kernel(config, log):
	"""Build kernel"""
	print("make kernel")
	try:
		path = os.environ["TASSADAR_ENV_KERNEL_DIR"]
		os.chdir(path)
		kernel_config = config["kernel_config"]
		flash_type = str(config.get("flash_type", "nor")).lower()
		if flash_type == "nand" and not kernel_config.endswith("_nand_defconfig"):
			kernel_config = kernel_config.replace("_defconfig", "_nand_defconfig")
		subprocess.run(["make", "distclean"], check=True)
		subprocess.run(["make", kernel_config], check=True)
		subprocess.run(["make", "uImage", "-j8"], check=True)
		file = os.path.join(path, "arch/mips/boot/uImage")
		if not os.path.exists(file):
			print(f"uImage not found in {path}")
			sys.exit(1)
		log["kernel_info"] = {}
		return file
	except subprocess.CalledProcessError as e:
		print("error make kernel")
		sys.exit(1)

def get_audio_mode_config(config):
	"""Return audio_mode and derived feature switches for Tassadar packaging."""
	audio_mode = str(config.get("audio_mode", "off")).lower()
	if audio_mode not in ("off", "audio", "mert"):
		logred(f"Error: invalid audio_mode '{audio_mode}', expected off/audio/mert")
		sys.exit(1)
	audio_enable = audio_mode in ("audio", "mert")
	mert_enable = audio_mode == "mert"
	return audio_mode, audio_enable, mert_enable

def get_ivs_mode_config(config):
	"""Return ivs_mode and whether the person/vehicle algorithm is enabled."""
	ivs_mode = str(config.get("ivs_mode", "close")).lower()
	if ivs_mode not in ("open", "close"):
		logred(f"Error: invalid ivs_mode '{ivs_mode}', expected open/close")
		sys.exit(1)
	return ivs_mode, ivs_mode == "open"

def update_start_sh_audio_enable(start_sh_content, audio_enable):
	"""Update AUDIO_ENABLE in start.sh from audio_mode."""
	audio_value = "1" if audio_enable else "0"
	audio_pattern = re.compile(r'^(\s*AUDIO_ENABLE=).*$', re.MULTILINE)
	if audio_pattern.search(start_sh_content):
		start_sh_content = audio_pattern.sub(rf'\g<1>{audio_value}', start_sh_content, count=1)
		print(f"Updated AUDIO_ENABLE to {audio_value} in start.sh")
	elif audio_enable:
		lines = start_sh_content.split('\n', 1)
		if len(lines) == 1:
			start_sh_content = lines[0] + '\nAUDIO_ENABLE=1'
		else:
			start_sh_content = lines[0] + '\nAUDIO_ENABLE=1\n' + lines[1]
		print("Added AUDIO_ENABLE=1 to start.sh")
	return start_sh_content

def _split_sensor_slot(sensor):
	"""Split a sensor name into its base name and optional slot suffix."""
	match = re.match(r"^(.+)s([1-3])$", sensor)
	if match:
		return match.group(1), int(match.group(2))
	return sensor, None


def _sensor_driver_targets(config):
	"""Return (sensor, slot) entries that are actually used by the board.

	A multi-sensor list with different names describes the physical camera
	order, so slot-suffixed names such as ``sc835hais1`` map to the base
	sensor ``sc835hai`` in slot 1.  A single name keeps the legacy behaviour
	of connecting the same sensor to every slot.
	"""
	try:
		multicam = int(config.get("support_multicam", 0))
	except (TypeError, ValueError):
		logred(f"error multicam config {config.get('support_multicam')}")
		sys.exit(1)

	if multicam < 1 or multicam > 4:
		logred(f"error multicam config {multicam}")
		sys.exit(1)

	sensors = config.get("support_sensors", [])
	if isinstance(sensors, str):
		sensors = [sensors]
	sensors = [str(sensor).strip() for sensor in sensors if str(sensor).strip()]
	if not sensors:
		logred("error: support_sensors is empty")
		sys.exit(1)
	parsed_sensors = [_split_sensor_slot(sensor) for sensor in sensors]

	if multicam > 1 and len(sensors) > 1 and len(set(sensors)) > 1:
		if len(sensors) != multicam:
			logred(
				f"error: mixed support_sensors count ({len(sensors)}) "
				f"does not match support_multicam ({multicam})"
			)
			sys.exit(1)
		targets = []
		for slot, (sensor, explicit_slot) in enumerate(parsed_sensors):
			if explicit_slot is not None and explicit_slot != slot:
				logred(
					f"error: support_sensors slot suffix mismatch: "
					f"{sensors[slot]} is at slot {slot}"
				)
				sys.exit(1)
			targets.append((sensor, slot))
	else:
		targets = []
		for sensor, explicit_slot in parsed_sensors:
			if explicit_slot is None:
				targets.extend((sensor, slot) for slot in range(multicam))
			else:
				targets.append((sensor, explicit_slot))

	return list(dict.fromkeys(targets))


def make_driver(config, log):
	"""Build drivers"""
	def run_make(directory, *args):
		"""Run make with PWD aligned to the directory used by Makefiles."""
		env = os.environ.copy()
		env["PWD"] = os.path.abspath(directory)
		subprocess.run(["make", *args], cwd=directory, env=env, check=True)

	logblue("make isp driver")
	drivers = []
	try:
		project = config["project"]
		isp_component = "tx-isp-PRJ007_PRJ008" if project in ("PRJ007", "PRJ008") else "tx-isp-PRJ009"
		isp_dir = os.path.join(os.environ["TASSADAR_ENV_DRIVERS_DIR"], "isp", isp_component)
		os.chdir(isp_dir)
		run_make(isp_dir, "clean")
		run_make(isp_dir)
		isp_drv = f"{isp_dir}/tx-isp-{config['project']}.ko"
		if not os.path.exists(isp_drv):
			print(f"{isp_drv} not found")
			sys.exit(1)
		drivers.append(isp_drv)
	except subprocess.CalledProcessError as e:
		print("error make isp driver")
		sys.exit(1)

	log["driver_info"] = {}

	logblue("make sensor driver")
	sensors_dir = f"{os.environ['TASSADAR_ENV_DRIVERS_DIR']}/sensors"
	if not os.path.exists(sensors_dir):
		print("error make sensor driver")
		sys.exit(1)
	os.chdir(sensors_dir)
	sensor_targets = _sensor_driver_targets(config)
	slots_by_sensor = {}
	for sensor, slot in sensor_targets:
		slots_by_sensor.setdefault(sensor, []).append(slot)

	for sensor, slots in slots_by_sensor.items():
		logblue(f"make sensor driver {sensor} slots {slots}")
		sensor_path = os.path.join(sensors_dir, sensor)
		if os.path.exists(sensor_path):
			try:
				os.chdir(sensor_path)
				run_make(sensor_path, "clean")
				run_make(sensor_path)
				built_files = set(os.listdir("."))
				for slot in slots:
					ko = (
						f"sensor_{sensor}s{slot}_{config['project']}.ko"
						if slot != 0
						else f"sensor_{sensor}_{config['project']}.ko"
					)
					if ko in built_files:
						drivers.append(os.path.join(sensor_path, ko))
					else:
						logred(f"{ko} not found!")
						sys.exit(1)
				os.chdir(sensors_dir)
			except subprocess.CalledProcessError as e:
				logred("error make sensor driver")
				sys.exit(1)
		else:
			logred(f"{sensor} not found!")
			sys.exit(1)

	logblue("make audio driver")
	try:
		audio_dir = f"{os.environ['TASSADAR_ENV_DRIVERS_DIR']}/audio/oss3"
		os.chdir(audio_dir)
		run_make(audio_dir, "clean")
		run_make(audio_dir)
		for file in os.listdir("."):
			if file.endswith(".ko"):
				drivers.append(os.path.join(f"{os.environ['TASSADAR_ENV_DRIVERS_DIR']}/audio/oss3", file))
	except subprocess.CalledProcessError as e:
		logred("error make audio driver")
		sys.exit(1)

	logblue("make sinfo driver")
	try:
		sinfo_dir = f"{os.environ['TASSADAR_ENV_DRIVERS_DIR']}/misc/sensor_info"
		os.chdir(sinfo_dir)
		run_make(sinfo_dir, "clean")
		run_make(sinfo_dir)
		for file in os.listdir("."):
			if file.endswith(".ko"):
				drivers.append(os.path.join(f"{os.environ['TASSADAR_ENV_DRIVERS_DIR']}/misc/sensor_info", file))
	except subprocess.CalledProcessError as e:
		logred("error make sinfo driver")
		sys.exit(1)

	sensor_settings_dir = f"{os.environ['TASSADAR_ENV_RESOURCE_DIR']}/sensor_settings/{config['project']}"
	os.chdir(sensor_settings_dir)

	log["sensor_settings_info"] = {}

	bins = {}
	for sensor, slot in sensor_targets:
		day = os.path.join(sensor_settings_dir, f"{sensor}-{config['project']}-day.bin")
		night = os.path.join(sensor_settings_dir, f"{sensor}-{config['project']}-night.bin")
		if os.path.exists(day) and os.path.exists(night):
			target_sensor = f"{sensor}s{slot}" if slot != 0 else sensor
			bins[target_sensor] = {}
			bins[target_sensor]["files"] = {"day": day, "night": night}
		else:
			logred(f"{sensor} sensor settings not found")
			sys.exit(1)
	return drivers, bins

def make_tnpu_driver(config, ivs_root):
	"""Build the TNPU kernel module against the kernel tree being released."""
	tnpu_dir = os.path.join(ivs_root, "tnpu_driver")
	if not os.path.exists(os.path.join(tnpu_dir, "Makefile")):
		logred(f"error: tnpu driver source not found - {tnpu_dir}")
		sys.exit(1)

	# The TNPU Makefiles cache a stale relative kernel path, so always build
	# against the kernel selected for this firmware configuration.
	kernel_dir = os.environ.get("TASSADAR_ENV_KERNEL_DIR", "")
	if not os.path.isdir(kernel_dir):
		logred(f"error: kernel dir not found - {kernel_dir}")
		sys.exit(1)

	kernel_args = [
		f"KDIR={kernel_dir}",
		f"TASSADAR_ENV_KERNEL_DIR={kernel_dir}",
	]

	# The TNPU Makefiles use $(PWD) for M=. os.chdir() alone does not update
	# PWD inherited by subprocesses, so set it explicitly.
	env = os.environ.copy()
	env["PWD"] = os.path.abspath(tnpu_dir)
	logblue(f"make tnpu driver (KDIR={kernel_dir})")
	try:
		subprocess.run(["make", *kernel_args, "clean"], cwd=tnpu_dir, env=env, check=True)
		subprocess.run(["make", *kernel_args], cwd=tnpu_dir, env=env, check=True)
	except subprocess.CalledProcessError as e:
		logred("error make tnpu driver")
		sys.exit(1)

	tnpu_ko = os.path.join(tnpu_dir, "tnpu.ko")
	if not os.path.exists(tnpu_ko):
		logred(f"error: tnpu.ko not found after build - {tnpu_ko}")
		sys.exit(1)
	print(f" Built tnpu driver: {tnpu_ko}")
	return tnpu_ko

def make_app(config, log):
	"""Build carrier-server from source with the IVS/MERT options enabled."""
	app = []
	_, _, mert_enable = get_audio_mode_config(config)
	_, ivs_enable = get_ivs_mode_config(config)
	ivs_mode = "open" if ivs_enable else "close"
	mert_mode = "open" if mert_enable else "close"
	libc_type = config["libc"]
	if libc_type not in ("uclibc", "glibc"):
		logred("error libc type")
		sys.exit(1)

	path = f"{os.environ['TASSADAR_ENV_RESOURCE_DIR']}/application/carrier-server"
	logblue(f"make carrier-server (ivs={ivs_mode}, mert={mert_mode})")
	log["carrier_server_info"] = {}
	try:
		os.chdir(path)
		if os.path.exists("build"):
			shutil.rmtree("build")
		os.makedirs("build")
		os.chdir("build")
		subprocess.run(
			[
				"cmake",
				f"-DDISVP_PROJECT={config['project']}",
				f"-DIS_IVS={ivs_mode}",
				f"-DIS_MERT={mert_mode}",
				"..",
			],
			check=True
		)
		subprocess.run(["make", "-j8"], check=True)
	except subprocess.CalledProcessError as e:
		logred("error make carrier-server")
		sys.exit(1)

	file = os.path.join(path, f"build/bin/{libc_type}/carrier-server")
	if not os.path.exists(file):
		logred(f"error carrier-server: {file}")
		sys.exit(1)
	app.append(file)

	return app

def make_system(config, pwd, img_dir, drvs, bins, app, version):
	"""Create system image"""
	out_dir = img_dir
	system_dir = f"{img_dir}/system"
	os.makedirs(system_dir, exist_ok=True)
	os.chdir(system_dir)
	os.makedirs("bin", exist_ok=True)
	os.makedirs("init", exist_ok=True)
	os.makedirs("etc/sensor", exist_ok=True)
	os.makedirs("lib/firmware", exist_ok=True)
	os.makedirs("lib/modules", exist_ok=True)

	libc_type = config["libc"]
	_audio_mode, audio_enable, mert_enable = get_audio_mode_config(config)
	_, ivs_enable = get_ivs_mode_config(config)
	lib_dst_dir = os.path.join(system_dir, "lib")

	# -------------------- IVS / MERT assets --------------------
	if ivs_enable or mert_enable:
		project = str(config.get("project", "")).upper()
		platform = {"PRJ007": "T32", "PRJ008": "T33", "PRJ009": "T32Pro"}.get(project)
		if platform is None:
			logred(f"error: unsupported project for algorithm assets: {config.get('project')}")
			sys.exit(1)
		carrier_root = f"{os.environ['TASSADAR_ENV_RESOURCE_DIR']}/application/carrier-server"
		ivs_root = os.path.join(carrier_root, "ivs", platform)
		algorithm_root = os.path.join(ivs_root, "multiobjectDet", "5.4.0")

		lib_src_paths = []
		if ivs_enable:
			lib_src_paths.extend([
				os.path.join(algorithm_root, "IVS", "lib", libc_type),
				os.path.join(algorithm_root, "MXU", "lib", libc_type),
			])
		if mert_enable:
			lib_src_paths.append(os.path.join(ivs_root, "mert", "lib", libc_type))
		for lib_src in lib_src_paths:
			if not os.path.isdir(lib_src):
				logred(f"Warning: algorithm library dir not found, skip - {lib_src}")
				continue
			for file_name in os.listdir(lib_src):
				if file_name.endswith((".so", ".so.")):
					src_file = os.path.join(lib_src, file_name)
					dst_file = os.path.join(lib_dst_dir, file_name)
					shutil.copy(src_file, dst_file)
					os.chmod(dst_file, 0o755)
					print(f" Copied shared library: {src_file} -> {dst_file}")

		if ivs_enable:
			model_root = os.path.join(
				algorithm_root, "IVS", "samples", "libivs_inf-samples",
				"model", "multiobjectDet",
			)
			if platform != "T32Pro":
				model_root = os.path.join(model_root, project)
			model_dst_dir = os.path.join("bin", "model")
			os.makedirs(model_dst_dir, exist_ok=True)
			model_src = os.path.join(model_root, libc_type, "personvehicleDet-800K.mgk")
			if not os.path.exists(model_src):
				logred(f"error: IVS model not found - {model_src}")
				sys.exit(1)
			model_dst = os.path.join(model_dst_dir, "personvehicleDet-800K.mgk")
			shutil.copy(model_src, model_dst)
			os.chmod(model_dst, 0o644)
			print(f" Copied model file: {model_src} -> {model_dst}")

			tnpu_ko = make_tnpu_driver(config, ivs_root)
			tnpu_dst = os.path.join("lib", "modules", "tnpu.ko")
			shutil.copy(tnpu_ko, tnpu_dst)
			os.chmod(tnpu_dst, 0o644)
			print(f" Copied tnpu driver: {tnpu_ko} -> {tnpu_dst}")

		if mert_enable:
			mert_root = os.path.join(ivs_root, "mert")
			model_dst_dir = os.path.join("bin", "model")
			os.makedirs(model_dst_dir, exist_ok=True)
			# 新版 mert 包把模型移到 model_zoo/<PRJ>/<libc>/，文件名随版本变
			# （model_16k_640.mgk -> model_16k_1280.mgk）；板端仍统一叫 model.mgk。
			mert_model_src = os.path.join(
				mert_root, "model_zoo", project, libc_type, "model_16k_1280.mgk"
			)
			mert_model_dst = os.path.join(model_dst_dir, "model.mgk")
			# 新版 mert 包已不再提供 pcm，沿用仓库内保留的 test_for_play.pcm
			mert_pcm_src = os.path.join(mert_root, "pcm_file", "test_for_play.pcm")
			mert_pcm_dst = os.path.join("bin", "test_for_play.pcm")
			for src_file, dst_file, mode in (
				(mert_model_src, mert_model_dst, 0o644),
				(mert_pcm_src, mert_pcm_dst, 0o644),
			):
				if not os.path.exists(src_file):
					logred(f"error: MERT dependency file not found - {src_file}")
					sys.exit(1)
				shutil.copy(src_file, dst_file)
				os.chmod(dst_file, mode)
				print(f" Copied MERT dependency file: {src_file} -> {dst_file}")


	# ntpclient get
	libc_type = config["libc"]
	ntpclient_src = os.path.join(
		os.environ["TASSADAR_ENV_RESOURCE_DIR"],
		f"tools",
		"prebuild_bin",
		libc_type,
		"ntpclient",
		"ntpclient"
	)
	ntpclient_dst = os.path.join("bin", "ntpclient")

	if not os.path.exists(ntpclient_src):
		logred(f"Error：ntpclient not fount - {ntpclient_src}")
		sys.exit(1)

	shutil.copy(ntpclient_src, ntpclient_dst)
	os.chmod(ntpclient_dst, 0o755)
	print(f"copy {ntpclient_src} to {ntpclient_dst}")

	# Write config
	with open("etc/config", "w") as f:
		json.dump(config, f, indent=4, ensure_ascii=False)

	init_path = f"{pwd}/Ingenic-SDK/resource/tools/script/init"

	# process sensors variables in start.sh
	support_sensors = config["support_sensors"]
	support_sensor_names = {
		_split_sensor_slot(str(sensor).strip())[0]
		for sensor in support_sensors
		if str(sensor).strip()
	}
	sensor_specials = config.get("sensor_special_config", [])
	update_sensors = [s for s in sensor_specials if s["sensor_name"] in support_sensor_names]
	soc_name = config["project"]  # 获取 project 作为 SOC_NAME 值
	# Copy init files
	if update_sensors:
		start_sh_src = os.path.join(init_path, "start.sh")
		if not os.path.exists(start_sh_src):
			logred(f"Error: not found start.sh in {init_path}")
			sys.exit(1)

		with open(start_sh_src, "r") as f:
			start_sh_content = f.read()

		soc_pattern = re.compile(r'(SOC_NAME=).*', re.IGNORECASE)
		if soc_pattern.search(start_sh_content):
			# 若存在则修改值
			start_sh_content = soc_pattern.sub(f'SOC_NAME="{soc_name}"', start_sh_content)
			print(f"Updated SOC_NAME to {soc_name} in start.sh")
		else:
			# 若不存在则添加（插入到文件开头）
			start_sh_content = f'SOC_NAME="{soc_name}"\n' + start_sh_content
			print(f"Added SOC_NAME={soc_name} to start.sh")

		sensor_num_pattern = re.compile(r'(SENSOR_NUM=)\d+', re.IGNORECASE)
		if sensor_num_pattern.search(start_sh_content):
			start_sh_content = sensor_num_pattern.sub(f'SENSOR_NUM={config["support_multicam"]}', start_sh_content)
		else:
			lines = start_sh_content.split('\n', 1)
			if len(lines) == 1:
				start_sh_content = lines[0] + f'\nSENSOR_NUM={config["support_multicam"]}'
			else:
				start_sh_content = lines[0] + f'\nSENSOR_NUM={config["support_multicam"]}\n' + lines[1]
		print(f"Set SENSOR_NUM={config['support_multicam']} in start.sh")
		start_sh_content = update_start_sh_audio_enable(start_sh_content, audio_enable)

		for sensor_cfg in update_sensors:
			sensor_name = sensor_cfg["sensor_name"].upper()
			fps_pattern = re.compile(rf'({sensor_name}_FPS=)\d+', re.IGNORECASE)
			if fps_pattern.search(start_sh_content):
				start_sh_content = fps_pattern.sub(rf'\g<1>{sensor_cfg["fps"]}', start_sh_content)
				print(f"Updated {sensor_name}_FPS to {sensor_cfg['fps']} in start.sh")
			else:
				insert_pos = start_sh_content.find(f'SENSOR_NUM={config["support_multicam"]}') + len(f'SENSOR_NUM={config["support_multicam"]}')
				start_sh_content = (
					start_sh_content[:insert_pos] + f'\n{sensor_name}_FPS={sensor_cfg["fps"]}' +
					start_sh_content[insert_pos:]
				)

			width_pattern = re.compile(rf'({sensor_name}_WIDTH=)\d+', re.IGNORECASE)
			if width_pattern.search(start_sh_content):
				start_sh_content = width_pattern.sub(rf'\g<1>{sensor_cfg["width"]}', start_sh_content)
			else:
				insert_pos = start_sh_content.find(f'{sensor_name}_FPS={sensor_cfg["fps"]}') + len(f'{sensor_name}_FPS={sensor_cfg["fps"]}')
				start_sh_content = (
					start_sh_content[:insert_pos] + f'\n{sensor_name}_WIDTH={sensor_cfg["width"]}' +
					start_sh_content[insert_pos:]
				)

			height_pattern = re.compile(rf'({sensor_name}_HEIGHT=)\d+', re.IGNORECASE)
			if height_pattern.search(start_sh_content):
				start_sh_content = height_pattern.sub(rf'\g<1>{sensor_cfg["height"]}', start_sh_content)
			else:
				insert_pos = start_sh_content.find(f'{sensor_name}_WIDTH={sensor_cfg["width"]}') + len(f'{sensor_name}_WIDTH={sensor_cfg["width"]}')
				start_sh_content = (
					start_sh_content[:insert_pos] + f'\n{sensor_name}_HEIGHT={sensor_cfg["height"]}' +
					start_sh_content[insert_pos:]
				)

			# 新增：处理DEFAULT_BOOT变量
			boot_pattern = re.compile(rf'({sensor_name}_BOOT=)\d+', re.IGNORECASE)
			if boot_pattern.search(start_sh_content):
				start_sh_content = boot_pattern.sub(rf'\g<1>{sensor_cfg["default_boot"]}', start_sh_content)
				print(f"Updated {sensor_name}_BOOT to {sensor_cfg['default_boot']} in start.sh")
			else:
				# 若不存在则添加
				insert_pos = start_sh_content.find(f'{sensor_name}_HEIGHT={sensor_cfg["height"]}') + len(f'{sensor_name}_HEIGHT={sensor_cfg["height"]}')
				start_sh_content = (
					start_sh_content[:insert_pos] + f'\n{sensor_name}_BOOT={sensor_cfg["default_boot"]}' +
					start_sh_content[insert_pos:]
				)

			# 处理IVDC_MEM_LINE变量（重命名旧变量并覆盖值）
			mem_line_rename_pattern = re.compile(rf'({sensor_name}_MEM_LINE=)', re.IGNORECASE)
			if mem_line_rename_pattern.search(start_sh_content):
				start_sh_content = mem_line_rename_pattern.sub(f'{sensor_name}_IVDC_MEM_LINE=', start_sh_content)
				print(f"Renamed {sensor_name}_MEM_LINE to {sensor_name}_IVDC_MEM_LINE in start.sh")

			ivdc_mem_pattern = re.compile(rf'({sensor_name}_IVDC_MEM_LINE=)\d+', re.IGNORECASE)
			if ivdc_mem_pattern.search(start_sh_content):
				start_sh_content = ivdc_mem_pattern.sub(rf'\g<1>{sensor_cfg["ivdc_mem_line"]}', start_sh_content)
				print(f"Updated {sensor_name}_IVDC_MEM_LINE to {sensor_cfg['ivdc_mem_line']} in start.sh")
			else:
				# 若不存在则添加
				insert_pos = start_sh_content.find(f'{sensor_name}_BOOT={sensor_cfg["default_boot"]}') + len(f'{sensor_name}_BOOT={sensor_cfg["default_boot"]}')
				start_sh_content = (
					start_sh_content[:insert_pos] + f'\n{sensor_name}_IVDC_MEM_LINE={sensor_cfg["ivdc_mem_line"]}' +
					start_sh_content[insert_pos:]
				)

		# 写入修改后的start.sh
		start_sh_dst = os.path.join(system_dir, "init/start.sh")
		with open(start_sh_dst, "w") as f:
			f.write(start_sh_content)
		os.chmod(start_sh_dst, 0o755)
		print(f"Updated start.sh written to {start_sh_dst}")

		# 复制其他init文件
		for file in os.listdir(init_path):
			if file == "start.sh":
				continue
			src = os.path.join(init_path, file)
			dst = os.path.join("init", file)
			print(f"copy {src} to {dst}")
			shutil.copy(src, dst)
			os.chmod(dst, 0o755)
	else:
		# not need update start.sh, copy init directory
		init_files = os.listdir(init_path)
		for file in init_files:
			src = os.path.join(init_path, file)
			dst = os.path.join("init", file)
			print(f"copy {src} to {dst}")
			shutil.copy(src, dst)
			os.chmod(dst, 0o755)
			if file == "start.sh":
				with open(dst, "r") as f:
					start_sh_content = f.read()
				sensor_num_pattern = re.compile(r'(SENSOR_NUM=)\d+', re.IGNORECASE)
				if sensor_num_pattern.search(start_sh_content):
					start_sh_content = sensor_num_pattern.sub(f'SENSOR_NUM={config["support_multicam"]}', start_sh_content)
				else:
					lines = start_sh_content.split('\n', 1)
					if len(lines) == 1:
						start_sh_content = lines[0] + f'\nSENSOR_NUM={config["support_multicam"]}'
					else:
						start_sh_content = lines[0] + f'\nSENSOR_NUM={config["support_multicam"]}\n' + lines[1]
				start_sh_content = update_start_sh_audio_enable(start_sh_content, audio_enable)
				with open(dst, "w") as f:
					f.write(start_sh_content)
				print(f"Set SENSOR_NUM={config['support_multicam']} in start.sh")

	# Create .system file
	with open(".system", "w") as f:
		pass
	# Copy driver files
	dst = "lib/modules/"
	for file in drvs:
		print("Copying %s to %s" % (file, dst))
		shutil.copy(file, dst)
	# Copy app
	dst = "bin/"
	for file in app:
		print("Copying %s to %s" % (file, dst))
		if os.path.isdir(file):
			dst_path = os.path.join(dst, os.path.basename(file))
			if os.path.exists(dst_path):
				shutil.rmtree(dst_path)
			shutil.copytree(file, dst_path)
		else:
		# If source is a file, use copy
			shutil.copy(file, dst)

	with open("bin/version", "w") as f:
		f.write(version)
	# Copy sensor bins
	dst = "etc/sensor/"
	multicam = config.get("support_multicam", False)
	if multicam == False or multicam > 4 or multicam < 1:
		logred("error: multicam is not valid!")
		sys.exit(1)
	for sensor in bins:
		day = bins[sensor]["files"]["day"]
		night = bins[sensor]["files"]["night"]
		day_dst = os.path.join(dst, f"{sensor}-{config['project']}-day.bin")
		night_dst = os.path.join(dst, f"{sensor}-{config['project']}-night.bin")
		print("Copying %s to %s" % (day, day_dst))
		shutil.copy(day, day_dst)
		print("Copying %s to %s" % (night, night_dst))
		shutil.copy(night, night_dst)
	os.chdir(f"{out_dir}")
	flash_type = str(config.get("flash_type", "nor")).lower()
	if flash_type == "nand":
		part_size = config["partition_table"]["system"]
	else:
		part_size = config["flash_size"] - config["partition_table"]["uboot"] - config["partition_table"]["kernel"] - config["partition_table"]["rootfs"]
	if part_size < 0:
		logred("error: partition table is too large!")
		sys.exit(1)
	if flash_type == "nand":
		return make_system_ubifs(system_dir, part_size)
	try:
		cmd = [
			"mkfs.jffs2",
			"-o", "system.jffs2",
			"-r", f"{system_dir}",
			"-e", "0x8000",
			"-s", "0x1000",
			"-n", "-l", "-X", "zlib",
			f"--pad={part_size}"
		]
		subprocess.run(cmd, check=True)
		# Check file size
		stat = os.stat("system.jffs2")
		if stat.st_size > part_size:
			logred(f"error: file system is too large! system.jffs2:{stat.st_size} > left:{part_size}")
			sys.exit(1)
		return os.path.abspath("system.jffs2")
	except subprocess.CalledProcessError as e:
		logred("error make_system")
		sys.exit(1)

def make_system_ubifs(system_dir, part_size):
	"""Create a NAND UBI image containing the generated system directory."""
	peb_size = 128 * 1024
	max_leb = part_size // peb_size
	if max_leb <= 0:
		logred("error: system partition too small for ubifs")
		sys.exit(1)

	ubifs_img = "system.ubifs"
	ubi_img = "system.bin"
	cfg_path = "system_ubinize.cfg"
	for stale in (ubifs_img, ubi_img, cfg_path):
		if os.path.exists(stale):
			os.remove(stale)

	try:
		subprocess.run(
			["mkfs.ubifs", "-e", "0x1f000", "-c", str(max_leb), "-m", "2048",
			 "-d", system_dir, "-o", ubifs_img, "-F", "-v"],
			check=True,
		)
		with open(cfg_path, "w") as f:
			f.write(
				"[ubifs]\n"
				"mode=ubi\n"
				f"image={ubifs_img}\n"
				"vol_id=0\n"
				"vol_type=dynamic\n"
				"vol_name=system\n"
				"vol_flags=autoresize\n"
				"vol_alignment=1\n"
			)
		subprocess.run(
			["ubinize", "-o", ubi_img, "-m", "2048", "-p", "128KiB", "-s", "2048",
			 cfg_path, "-v"],
			check=True,
		)
	except subprocess.CalledProcessError:
		logred("error make_system ubifs")
		sys.exit(1)
	finally:
		for tmp in (ubifs_img, cfg_path):
			if os.path.exists(tmp):
				os.remove(tmp)

	stat = os.stat(ubi_img)
	if stat.st_size > part_size:
		logred(f"error: file system is too large! {ubi_img}:{stat.st_size} > left:{part_size}")
		sys.exit(1)
	return os.path.abspath(ubi_img)

def make_img(config, pwd, img_dir, img_name, uboot, kernel, rootfile, system):
	"""Create final image"""
	os.chdir(img_dir)
	flash_type = str(config.get("flash_type", "nor")).lower()
	# Create image file
	if flash_type == "nand":
		with open(img_name, "wb") as f:
			f.write(b"\xff" * config["flash_size"])
	else:
		open(img_name, 'w').close()
	# Copy u-boot
	size_uboot = config["partition_table"]["uboot"]
	size_kernel = config["partition_table"]["kernel"]
	size_rootfs = config["partition_table"]["rootfs"]
	size_system = config["flash_size"] - size_uboot - size_kernel - size_rootfs
	if size_system < 0:
		logred("error: flash size is too small!")
		sys.exit(1)
	stat = os.stat(uboot)
	if stat.st_size > size_uboot:
		logred("error: uboot {uboot} is too large!")
		sys.exit(1)
	with open(uboot, "rb") as src, open(img_name, "r+b") as dst:
		dst.seek(0)
		dst.write(src.read())
	# Copy kernel
	stat = os.stat(kernel)
	if stat.st_size > size_kernel:
		logred("error: kernel {kernel} is too large!")
		sys.exit(1)
	with open(kernel, "rb") as src, open(img_name, "r+b") as dst:
		dst.seek(size_uboot)
		dst.write(src.read())
	# Copy rootfs
	stat = os.stat(rootfile)
	if stat.st_size > size_rootfs:
		logred("error: rootfs {rootfile} is too large!")
		sys.exit(1)
	with open(rootfile, "rb") as src, open(img_name, "r+b") as dst:
		dst.seek(size_uboot + size_kernel)
		dst.write(src.read())
	# Copy system
	stat = os.stat(system)
	if stat.st_size > size_system:
		logred("error: system {system} is too large!")
		sys.exit(1)
	with open(system, "rb") as src, open(img_name, "r+b") as dst:
		dst.seek(size_uboot + size_kernel + size_rootfs)
		dst.write(src.read())
	fsize = os.stat(img_name).st_size
	if fsize != config["flash_size"]:
		logred(f"error: image size {fsize} != {config['flash_size']}")
		sys.exit(1)
	logblue(f"{os.path.abspath(img_name)} is ready!")

def make_log(config, img_dir, img_name, log):
	"""Create text file with build information"""
	os.chdir(img_dir)
	log_name = f"{os.path.splitext(img_name)[0]}.txt"
	with open(log_name, "w") as f:
		json.dump(config, f, indent=4, ensure_ascii=False)
		json.dump(log, f, indent=4, ensure_ascii=False)

def package(config):
	config = normalize_config(config)
	flash_type = str(config.get("flash_type", "nor")).lower()
	if flash_type not in ("nor", "nand"):
		logred(f"error: unsupported flash_type '{flash_type}', expected nor/nand")
		sys.exit(1)
	if flash_type == "nand":
		config["partition_table"] = {
			"uboot": 1 * 1024 * 1024,
			"kernel": 3 * 1024 * 1024,
			"rootfs": 16 * 1024 * 1024,
			"system": 16 * 1024 * 1024,
		}
		config["flash_size"] = 36 * 1024 * 1024
		if sum(config["partition_table"].values()) != config["flash_size"]:
			logred("error: nand partition_table sum != flash_size")
			sys.exit(1)
		if config.get("uboot_version", "2013.07") == "2022.10":
			logred("Error: U-Boot 2022.10 does not support NAND (no sfcnand defconfig)")
			sys.exit(1)
	board_root = resolve_board_root()
	os.chdir(board_root)
	# Set env
	env(config)
	# Set paths
	log = {}
	pwd = board_root
	# Create release directories
	out = config["output_dir"]
	out_dir = os.path.abspath(out) if os.path.isabs(out) else os.path.join(pwd, out)
	os.makedirs(out_dir, exist_ok=True)

	# Make image name
	timestamp = datetime.now().strftime("%Y%m%d%H%M")
	if config["flash_size"] == 16*1024*1024:
		flash_size = "16M"
	elif config["flash_size"] == 8*1024*1024:
		flash_size = "8M"
	elif config["flash_size"] % (1024 * 1024) == 0:
		flash_size = f"{config['flash_size'] // (1024 * 1024)}M"
	else:
		logred("error: flash size not supported")
		sys.exit(1)
	if config.get("image_name"):
		dir = f"{config['image_name']}"
	else:
		dir = f"{config['project']}{config['chip_version']}_{config['toolchain']}_{config['libc']}_{config['kernel_version']}_S{config['support_multicam']}_{flash_size}_{timestamp}"
		sensors = config.get("support_sensors", [])
		if isinstance(sensors, str):
			sensors = [sensors]
		sensors = [str(sensor).strip() for sensor in sensors if str(sensor).strip()]
		sensor_names = [_split_sensor_slot(sensor)[0] for sensor in sensors]
		mixed_multicam = config.get("support_multicam", 0) > 1 and len(set(sensor_names)) > 1
		if mixed_multicam:
			sensor_label = "_".join(sensors)
			dir = f"{config['project']}{config['chip_version']}_{config['toolchain']}_{config['libc']}_{config['kernel_version']}_S{config['support_multicam']}_{sensor_label}_{flash_size}_{timestamp}"
	img_name = f"{dir}.img"

	# Create temp directory
	os.chdir(out_dir)
	if os.path.exists(dir):
		shutil.rmtree(dir)
	os.makedirs(dir)
	img_dir = os.path.abspath(dir)

	# Process toolchain
	ver = ""
	if config["toolchain"] == "gcc540":
		toolchain_path = os.path.join(
			os.environ["TASSADAR_ENV_TOOLCHAIN_DIR"],
			"mips-gcc540-glibc222-r3.3.7.mxu2.cve2/bin",
		)
		ver = "gcc version 5.4.0 (Ingenic r3.3.7.mxu2.cve2-gcc540 2025.07-04)"
	else:
		logred("unsupport the toolchain!")
		sys.exit(1)
	set_toolchain(toolchain_path, ver)
	# Process version
	supported_versions = {"lq","nq","xq","zl","zn","zx","l","n","dl","vl","vn","vx","a"}
	if config["chip_version"] not in supported_versions:
		logred("unsupport the version!")
		sys.exit(1)

	uboot = make_uboot(config, log)
	kernel = make_kernel(config, log)
	drvs,bins = make_driver(config, log)
	app = make_app(config, log)
	# Process rootfs libc
	squashfs_files = {
		"gcc540": {
			"uclibc": "root-uclibc-toolchain540-r337-mxu2-cve2.squashfs",
			"glibc": "root-glibc-toolchain540-r337-mxu2-cve2.squashfs"
		}
	}
	rootfs_path = f"{pwd}/Ingenic-SDK/resource/rootfs/isvp/"
	rootfs_file = squashfs_files[config['toolchain']][config['libc']]
	if flash_type == "nand":
		rootfs_file = rootfs_file.rsplit(".", 1)[0] + ".ubifs"
	rootfile = f"{rootfs_path}/{rootfs_file}"
	if not os.path.exists(rootfile):
		logred("Error: %s does not exist" % rootfile)
		sys.exit(1)

	logblue("Building system...")
	version = dir
	system = make_system(config, pwd, img_dir, drvs, bins, app, version)
	logblue(f"System: {system}")
	make_img(config, pwd, img_dir, img_name, uboot, kernel, rootfile, system)
	make_log(config, img_dir, img_name, log)

def main():

# Configuration
	config = {
		"image_name": "", # 自定义完整固件名称
		"project": "PRJ009", #PRJ007 / PRJ008 / PRJ009; T32 需要填写PRJ007，T33需要填写PRJ008，T32Pro需要填写PRJ009
		"toolchain": "gcc540", # 工具链版本
		"chip_version": "zn",   #芯片型号：T33L; T33N写n;T33ZN写zn;T32NQ写nq, T32ProZL填写zl.
		"libc": "uclibc",	   #使用C库类型，uclibc / glibc
		"uboot_version": "2013.07", # 2013.07 / 2022.10
		"flash_type": "nor", # nor / nand；NAND 使用固定 36M 分区布局
		"custom_cmdline": "", # 自定义完整 bootargs；为空则使用 U-Boot 默认 CONFIG_BOOTARGS
		"kernel_version": "3.10", # 3.10 / 4.4 / 5.15
		"audio_mode": "off",  # 音频模式："off"=关闭音频，"audio"=只开音频，"mert"=按音频打开；SDK不重新编译MERT应用
		"ivs_mode": "open",  # 算法模式："open"=编译carrier-server时打开人车检测算法，"close"=关闭
		#多摄请使用vela板级，使用vela板级，不能使用SFC 4线
		"kernel_config": "PRJ009_goat_defconfig", # 需与 project 一致，例如 PRJ007_goat_defconfig / PRJ008_goat_defconfig / PRJ009_goat_defconfig
		"support_multicam" : 1, # 摄像头个数，支持单摄(1)、双摄(2)、三摄(3)、四摄(4)
		"support_sensors": ["gc8613a"],  # 支持的传感器列表，若是有特殊的sensor配置，需要在下述列表添加。
		"sensor_special_config": [	# 传感器详细配置
			{
				"sensor_name": "gc8613a",
				"width": 3840,
				"height": 2160,
				"default_boot": 0,
				"fps": 20,
				"ivdc_mem_line":1080,
			},
			{
				"sensor_name": "gc5613",
				"width": 2880,
				"height": 1620,
				"default_boot": 0,
				"fps": 25,
				"ivdc_mem_line":810,
			},
			{
				"sensor_name": "sc3336p",
				"width": 2304,
				"height": 1296,
				"default_boot": 0,
				"fps": 15,
				"ivdc_mem_line":1296,
			},
			{
				"sensor_name": "sc200ai",
				"width": 1920,
				"height": 1080,
				"default_boot": 0,
				"fps": 15,
				"ivdc_mem_line":1080,
			},
			{
				"sensor_name": "gc2063",
				"width": 1920,
				"height": 1080,
				"default_boot": 0,
				"fps": 15,
				"ivdc_mem_line":1080,
			},
			{
				"sensor_name": "gc2083",
				"width": 1920,
				"height": 1080,
				"default_boot": 0,
				"fps": 30,
				"ivdc_mem_line":2160,
			},
		],
		"flash_size": 16*1024*1024,  #总的flash大小
		"partition_table": {	#各个分区的细分
			"uboot": 256*1024,  #uboot-2022.10的uboot大小需要按照实际大小及cmdline配置的大小，默认cmdline设置512K
			"kernel": 2560*1024,
			"rootfs": 2048*1024,
			"system": 0
		},
		"output_dir": "",  # 为空时自动输出到 _release/image_<project>
	}
	package(config)

if __name__ == "__main__":
	main()
