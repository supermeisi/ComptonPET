#!/usr/bin/env python3
"""Convert a YAML geometry document to JSON."""

import argparse
import json
from pathlib import Path

import yaml


def check_json_keys(value, active=None):
    if active is None:
        active = set()
    if isinstance(value, (dict, list)):
        if id(value) in active:
            raise ValueError("recursive YAML aliases cannot be represented in JSON")
        active.add(id(value))
        if isinstance(value, dict):
            for key, item in value.items():
                if not isinstance(key, str):
                    raise ValueError("all mapping keys must be strings")
                check_json_keys(item, active)
        else:
            for item in value:
                check_json_keys(item, active)
        active.remove(id(value))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path, help="input YAML file")
    parser.add_argument("output", type=Path, help="output JSON file")
    args = parser.parse_args()

    try:
        if args.input.resolve() == args.output.resolve():
            raise ValueError("input and output must be different files")
        with args.input.open(encoding="utf-8") as source:
            geometry = yaml.safe_load(source)
        if not isinstance(geometry, dict):
            raise ValueError("geometry must be a YAML mapping")
        check_json_keys(geometry)
        result = json.dumps(geometry, indent=2, allow_nan=False) + "\n"
        args.output.write_text(result, encoding="utf-8")
    except (OSError, ValueError, TypeError, yaml.YAMLError) as error:
        parser.exit(1, f"geometry conversion failed: {error}\n")


if __name__ == "__main__":
    main()
