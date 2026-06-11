#!/usr/bin/env python3
"""Emit a JUnit XML from a directory of .log files written by run.sh."""
import argparse, os, sys, time
from xml.etree.ElementTree import Element, SubElement, tostring

p = argparse.ArgumentParser()
p.add_argument("--suite", required=True)
p.add_argument("--logdir", required=True)
args = p.parse_args()

testsuite = Element("testsuite", name=args.suite,
                    timestamp=time.strftime("%Y-%m-%dT%H:%M:%S"))
total = failures = skipped = 0
for log in sorted(os.listdir(args.logdir)):
    if not log.endswith(".log"):
        continue
    name = log[:-4]
    path = os.path.join(args.logdir, log)
    with open(path, "rb") as f:
        data = f.read().decode("utf-8", errors="replace")
    last = (data.splitlines() or [""])[-1]
    is_skip = last.startswith("SKIP:")
    is_fail = (not is_skip) and ("FAIL" in last or "Traceback" in data)
    total += 1
    case = SubElement(testsuite, "testcase",
                      classname=args.suite, name=name)
    if is_skip:
        skipped += 1
        s = SubElement(case, "skipped", message=last[5:].strip())
    elif is_fail:
        failures += 1
        f = SubElement(case, "failure", message="test failed")
        f.text = data[-4096:]
testsuite.set("tests", str(total))
testsuite.set("failures", str(failures))
testsuite.set("skipped", str(skipped))
sys.stdout.write('<?xml version="1.0" encoding="UTF-8"?>\n')
sys.stdout.write(tostring(testsuite, encoding="unicode"))
