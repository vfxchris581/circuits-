"""Checks that a built VST3 still contains every capture format: check_vst3_captures.py <plugin binary>"""
import sys
data = open(sys.argv[1], "rb").read()
# Messages that only exist inside each format's own reader
marks = {"SlimmableContainer": b"SlimmableContainer: 'submodels' must be a non-empty array"}
missing = [n for n, m in marks.items() if m not in data]
print("missing: " + ", ".join(missing) if missing else "capture formats present")
sys.exit(bool(missing))
