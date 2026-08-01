load(":configs/oem/canoe_sec.bzl", "canoe_sec_config")
load(":configs/oem/canoe_sec_build.bzl", "canoe_sec_build_config")
canoe_sec_oem_config = canoe_sec_config | canoe_sec_build_config | {"CONFIG_SEC_QC_SUMMARY_BUILD_ROOT": "\"/home/dpi/qb5_8815/workspace/P4_1716\"",}
