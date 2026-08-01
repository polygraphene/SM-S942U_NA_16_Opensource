load("//soc-repo/arch/arm64/boot/dts/vendor:oem/oem_platform_map.bzl", "oem_platform_map")

_platform_map = {
    "canoe": {
        "dtb_list": [
            # keep sorted
            {"name": "canoe.dtb"},
            {
                "name": "canoep.dtb",
                "apq": True,
            },
            {
                "name": "canoep-tp.dtb",
                "apq": True,
            },
            {
                "name": "canoep-tp-v2.dtb",
                "apq": True,
            },
            {
                "name": "canoep-v2.dtb",
                "apq": True,
            },
            {"name": "canoe-tp.dtb"},
            {"name": "canoe-tp-v2.dtb"},
            {"name": "canoe-v2.dtb"},
            {"name": "whale.dtb"},
            {
                "name": "whalep.dtb",
                "apq": True,
            },
        ],
        "dtbo_list": [],
        "NOTE: excluded dtbo_list" : [
            # keep sorted
            {"name": "canoe-atp-overlay.dtbo"},
            {"name": "canoe-cdp-kiwi-overlay.dtbo"},
            {"name": "canoe-cdp-overlay.dtbo"},
            {"name": "canoe-cdp-st54l-pandeiro-i2s-overlay.dtbo"},
            {"name": "canoe-cdp-st54l-pandeiro-overlay.dtbo"},
            {"name": "canoe-mtp-3.5mm-overlay.dtbo"},
            {"name": "canoe-mtp-kiwi-overlay.dtbo"},
            {"name": "canoe-mtp-mango-overlay.dtbo"},
            {"name": "canoe-mtp-overlay.dtbo"},
            {"name": "canoe-mtp-pdm-mic-overlay.dtbo"},
            {"name": "canoe-mtp-pictor-overlay.dtbo"},
            {"name": "canoe-mtp-qmp1000-overlay.dtbo"},
            {"name": "canoe-mtp-st54l-pandeiro-overlay.dtbo"},
            {"name": "canoe-qrd-st54l-kundu-overlay.dtbo"},
            {"name": "canoe-qrd-st54l-pandeiro-overlay.dtbo"},
            {"name": "canoe-rcm-kiwi-overlay.dtbo"},
            {"name": "canoe-rcm-overlay.dtbo"},
            {"name": "canoe-rcm-st54l-pandeiro-overlay.dtbo"},
            {"name": "canoep-hdk-overlay.dtbo"},
            {"name": "canoe-rumi-overlay.dtbo"},
        ],
    },
    "canoe-tuivm": {
        "dtb_list": [
            # keep sorted
            {"name": "alor-interposer-oemvm-mtp.dtb"},
            {"name": "alor-interposer-oemvm-qrd.dtb"},
            {"name": "alor-interposer-oemvm-rcm.dtb"},
            {"name": "alor-interposer-vm-mtp.dtb"},
            {"name": "alor-interposer-vm-qrd.dtb"},
            {"name": "alor-interposer-vm-rcm.dtb"},
            {"name": "canoe-oemvm-base.dtb"},
            {"name": "canoe-oemvm-cdp.dtb"},
            {"name": "canoe-oemvm-mtp.dtb"},
            {"name": "canoe-oemvm-qrd.dtb"},
            {"name": "canoe-oemvm-rcm.dtb"},
            {"name": "canoep-oemvm-hdk.dtb"},
            {"name": "canoe-oemvm-rumi.dtb"},
            {"name": "canoe-vm-base.dtb"},
            {"name": "canoe-vm-cdp.dtb"},
            {"name": "canoe-vm-mtp.dtb"},
            {"name": "canoe-vm-qrd.dtb"},
            {"name": "canoe-vm-rcm.dtb"},
            {"name": "canoep-vm-hdk.dtb"},
            {"name": "canoe-vm-rumi.dtb"},
        ],
        "dtbo_list": [
            # keep sorted
            {"name": "canoe-vm-mtp-overlay.dtbo"},
            {"name": "canoe-vm-qrd-overlay.dtbo"},
            {"name": "canoe-vm-rcm-overlay.dtbo"},
            {"name": "canoe-vm-cdp-overlay.dtbo"},
            {"name": "alor-interposer-vm-mtp-overlay.dtbo"},
            {"name": "alor-interposer-vm-qrd-overlay.dtbo"},
            {"name": "alor-interposer-vm-rcm-overlay.dtbo"},
        ],
    },
    "canoe-oemvm": {
        "dtb_list": [
            # keep sorted
            {"name": "alor-interposer-oemvm-mtp.dtb"},
            {"name": "alor-interposer-oemvm-qrd.dtb"},
            {"name": "alor-interposer-oemvm-rcm.dtb"},
            {"name": "alor-interposer-vm-mtp.dtb"},
            {"name": "alor-interposer-vm-qrd.dtb"},
            {"name": "alor-interposer-vm-rcm.dtb"},
            {"name": "canoe-oemvm-base.dtb"},
            {"name": "canoe-oemvm-cdp.dtb"},
            {"name": "canoe-oemvm-mtp.dtb"},
            {"name": "canoe-oemvm-qrd.dtb"},
            {"name": "canoe-oemvm-rcm.dtb"},
            {"name": "canoe-oemvm-rumi.dtb"},
            {"name": "canoep-oemvm-hdk.dtb"},
            {"name": "canoe-vm-base.dtb"},
            {"name": "canoe-vm-cdp.dtb"},
            {"name": "canoe-vm-mtp.dtb"},
            {"name": "canoe-vm-qrd.dtb"},
            {"name": "canoe-vm-rcm.dtb"},
            {"name": "canoe-vm-rumi.dtb"},
            {"name": "canoep-vm-hdk.dtb"},
        ],
        "dtbo_list": [
            # keep sorted
            {"name": "canoe-oemvm-mtp-overlay.dtbo"},
            {"name": "canoe-oemvm-qrd-overlay.dtbo"},
            {"name": "canoe-oemvm-rcm-overlay.dtbo"},
            {"name": "canoe-oemvm-cdp-overlay.dtbo"},
            {"name": "alor-interposer-oemvm-mtp-overlay.dtbo"},
            {"name": "alor-interposer-oemvm-qrd-overlay.dtbo"},
            {"name": "alor-interposer-oemvm-rcm-overlay.dtbo"},
        ],
    },
}

def __get_dtb_lists(_platform_map, target, dt_overlay_supported):
    if not target in _platform_map:
        fail("{} not in device tree platform map!".format(target))

    ret = {
        "dtb_list": [],
        "dtbo_list": [],
    }

    for dtb_node in [target] + _platform_map[target].get("binary_compatible_with", []):
        ret["dtb_list"].extend(_platform_map[dtb_node].get("dtb_list", []))
        if dt_overlay_supported:
            ret["dtbo_list"].extend(_platform_map[dtb_node].get("dtbo_list", []))
        else:
            # Translate the dtbo list into dtbs we can append to main dtb_list
            for dtb in _platform_map[dtb_node].get("dtb_list", []):
                dtb_base = dtb["name"].replace(".dtb", "")
                for dtbo in _platform_map[dtb_node].get("dtbo_list", []):
                    if not dtbo.get("apq", True) and dtb.get("apq", False):
                        continue

                    dtbo_base = dtbo["name"].replace(".dtbo", "")
                    ret["dtb_list"].append({"name": "{}-{}.dtb".format(dtb_base, dtbo_base)})

    return ret

def get_dtb_list(target, dt_overlay_supported = True):
    return [dtb["name"] for dtb in _get_dtb_lists(target, dt_overlay_supported).get("dtb_list", [])]

def get_dtbo_list(target, dt_overlay_supported = True):
    return [dtb["name"] for dtb in _get_dtb_lists(target, dt_overlay_supported).get("dtbo_list", [])]

def _get_dtb_lists(target, dt_overlay_supported):
    ret = __get_dtb_lists(_platform_map, target, dt_overlay_supported)
    if target in oem_platform_map:
        oem = __get_dtb_lists(oem_platform_map, target, dt_overlay_supported)
    else:
        oem  = {
            "dtb_list": [],
            "dtbo_list": [],
        }

    ret["dtb_list"] += oem["dtb_list"]
    ret["dtbo_list"] += oem["dtbo_list"]

    return ret
