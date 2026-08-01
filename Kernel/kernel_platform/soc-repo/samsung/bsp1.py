# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

import glob
import os
import os.path
import re
import stat


class BSP1:
    def __init__(self, workspace, target_list, skip_list):
        self._workspace = workspace
        self._target_list = target_list
        self._skip_list = skip_list

        self.__import_env_variables()
        self.__create_sec_env_files()
        self.__generate_oem_platform_map()
        self.__generate_oem_config()

    def __import_env_variables(self):
        self._cl_sync = os.environ.get("CL_SYNC")
        self._target_build_variant = os.environ.get("TARGET_BUILD_VARIANT")
        self._build_number = os.environ.get("BUILD_NUMBER")

    def prepare_build(self):
        self.__change_file_permisison()

    def __change_file_permisison(self):
        perm_map = {
            "common": {
                "Kconfig.ext": stat.S_IREAD | stat.S_IWRITE,
                os.path.join("gki", "aarch64", "protected_exports"): stat.S_IREAD | stat.S_IWRITE,
            },
            "soc-repo": {
                os.path.join("modules-lists", "*"): stat.S_IREAD | stat.S_IWRITE,
            },
            "external": {
                os.path.join("rust", "crates", "smoltcp", "src", "lib.rs"): stat.S_IREAD | stat.S_IWRITE,
            },
        }

        for path, file_permission in perm_map.items():
            dir_name = os.path.join(self._workspace, path)

            if not os.path.isdir(dir_name):
                continue

            for name, permission in file_permission.items():
                for file_name in glob.glob(os.path.join(dir_name, name)):
                    os.chmod(file_name, permission)

    def __create_sec_env_files(self):
        self.sec_env_keys = {
            "TARGET_BUILD_VARIANT": 1,
            "BUILD_NUMBER": 1,
            "CL_SYNC": 1,
            "SEC_FACTORY_BUILD": 1,
            "SEC_BUILD_OPTION_DEBUG_LEVEL": 1,
            "SEC_PRODUCT_SHIP": 1,
            "SEC_BUILD_OPTION_KNOX_CSB": 1,
            "SEC_BUILD_CONF_MODEL_SIGNING_NAME": 1,
            "SEC_BUILD_OPTION_CARRIER_ID": 1,
            "SEC_BUILD_OPTION_EXTRA_BUILD_CONFIG": 1,
            "PROJECT_REGION": 1,
            "SEC_QUICKBUILD_ID": 1,
            "SEC_BUILD_CONF_SIGNER_VERSION": 1,
        }

        # NOTE: common/scripts/sec_env.mk is maybe not used.
        self.__create_sec_env_sh(
            os.path.join(self._workspace, "common", "scripts", "sec_env.mk")
        )

        if "abl" not in self._skip_list:
            self.__create_sec_env_mk(
                os.path.join(
                    self._workspace, "bootable", "bootloader", "edk2", "sec_env.mk"
                )
            )

    def __create_sec_env_sh(self, file_name):
        f = open(file_name, "w")
        for key, value in os.environ.items():
            if key in self.sec_env_keys:
                data = "{}={}\n".format(key, value)
                f.write(data)
        f.close()

    def __create_sec_env_mk(self, file_name):
        f = open(file_name, "w")
        for key, value in os.environ.items():
            if key in self.sec_env_keys:
                data = "{}:={}\n".format(key, value)
                f.write(data)
        f.close()

    def __generate_oem_platform_map(self):
        oem_dir_name = os.path.join(
            self._workspace, "soc-repo", "arch", "arm64", "boot", "dts", "vendor", "oem"
        )
        oem_dir_name = os.path.realpath(oem_dir_name)
        bzl_file_name = os.path.join(oem_dir_name, "oem_platform_map.bzl")

        if not os.path.isdir(oem_dir_name):
            return

        # NOTE: for the open-source release, do not overwrite
        if os.path.isfile(bzl_file_name):
            return

        target = self.__get_target()
        platform_map = {
            target: {
                "dtb_list": [],
                "dtbo_list": [],
            }
        }

        for path, dir, files in os.walk(oem_dir_name):
            for file_name in files:
                bin_name = re.sub(".dts", ".dtb", file_name)
                ext = os.path.splitext(bin_name)[-1]
                item = { "name": bin_name }
                if ext == ".dtb":
                    platform_map[target]["dtb_list"].append(item)
                elif ext == ".dtbo":
                    platform_map[target]["dtbo_list"].append(item)

        f = open(bzl_file_name, "w")
        f.write(r"oem_platform_map = ")
        print(platform_map, file=f)
        f.close()

    def __generate_oem_config(self):
        vm_target = self.__get_target()
        target = re.sub(r"-(vms|tuivm|oemvm)$", "", vm_target)
        oem_dir_name = os.path.join(
            self._workspace, "soc-repo", "configs", "oem"
        )
        oem_dir_name = os.path.realpath(oem_dir_name)
        bzl_file_name = os.path.join(oem_dir_name, "{}_sec_oem.bzl".format(target))

        # NOTE: whatever else, remove bazel file.
        if os.path.isfile(bzl_file_name):
            os.remove(bzl_file_name)

        variants = []
        build_variant = os.environ["TARGET_BUILD_VARIANT"]
        if build_variant != "" and build_variant != "user":
            variants.append(build_variant)
        variants.append("build")

        f = open(bzl_file_name, "w")
        # NOTE: create a dummy config if not for android
        if target != vm_target:
            print("{}_sec_oem_config = {}{}".format(target, '{', '}'), file=f)
            f.close()
            return

        print("load(\":configs/oem/{}_sec.bzl\", \"{}_sec_config\")".format(target, target), file=f)
        config = [ "{}_sec_config".format(target) ]
        for v in variants:
            cfg_name = "{}_sec_{}".format(target, v)
            bzl_file_name = os.path.join(oem_dir_name, "{}.bzl".format(cfg_name))
            if os.path.isfile(bzl_file_name):
                print("load(\":configs/oem/{}.bzl\", \"{}_config\")".format(cfg_name, cfg_name), file=f)
                config.append("{}_config".format(cfg_name))
        build_root = re.sub('/android/kernel_platform/.+$', "", __file__)
        config.append("{}\"CONFIG_SEC_QC_SUMMARY_BUILD_ROOT\": \"\\\"{}\\\"\",{}".format('{', build_root, '}'))

        print("{}_sec_oem_config = {}".format(target, " | ".join(config)), file=f)
        f.close()

    def __get_target(self):
        # NOTE: single target is assumed
        target = self._target_list[0][0]

        return target
