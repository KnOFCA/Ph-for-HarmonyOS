"""T0: check the packaged entry HAP, including both device metadata files."""

import argparse
import json
from zipfile import ZipFile


def check_hap(path):
    with ZipFile(path) as hap:
        for name in ("libs/arm64-v8a/libentry.so", "ets/modules.abc"):
            if not hap.getinfo(name).file_size:
                raise ValueError(f"empty {name}")
        module = json.loads(hap.read("module.json"))["module"]
        pack = json.loads(hap.read("pack.info"))

    if module["name"] != "entry" or pack["summary"]["app"]["bundleName"] != "com.knofca.pfh":
        raise ValueError("expected PFH entry")
    if module["deviceTypes"] != ["tablet"]:
        raise ValueError("module.json must declare tablet only")
    for label, records in (("summary.modules", pack["summary"]["modules"]),
                           ("packages", pack["packages"])):
        if len(records) != 1 or records[0]["deviceType"] != ["tablet"]:
            raise ValueError(f"pack.info {label} must contain one tablet-only entry")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("hap")
    check_hap(parser.parse_args().hap)
    print("PFH entry: tablet only, arm64 libentry.so and modules.abc present")
